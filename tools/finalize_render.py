#!/usr/bin/env python3
"""Mux optional audio onto a native-aspect C++ render and validate without reframing."""
from __future__ import annotations
import argparse
import json
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

def run(command: list[str]) -> None:
    print("$ " + " ".join(command), flush=True)
    subprocess.run(command, check=True)

def probe(path: Path) -> dict:
    result = subprocess.run(
        ["ffprobe", "-v", "error", "-show_streams", "-show_format", "-of", "json", str(path)],
        check=True, capture_output=True, text=True
    )
    return json.loads(result.stdout)

def seconds(value: str | None) -> float:
    try:
        duration = float(value or 0)
    except (TypeError, ValueError):
        duration = 0.0
    if duration <= 0:
        raise ValueError("Could not determine a positive source video duration.")
    return duration

def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--video", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--width", required=True, type=int)
    parser.add_argument("--height", required=True, type=int)
    parser.add_argument("--audio-path", default="", help="Audio file path relative to repository root")
    parser.add_argument("--test-tone", action="store_true", help="Generate a temporary test tone instead of using a real audio file")
    parser.add_argument("--audio-gain", type=float, default=1.0)
    args = parser.parse_args()

    source = args.video.resolve()
    if not source.is_file():
        raise FileNotFoundError(f"Source video not found: {source}")
    if args.audio_path and args.test_tone:
        raise ValueError("Choose either --audio-path or --test-tone, not both.")
    if not 0.0 <= args.audio_gain <= 2.0:
        raise ValueError("Audio gain must be between 0.0 and 2.0.")
    if args.width < 64 or args.height < 64 or args.width % 2 or args.height % 2:
        raise ValueError("Output dimensions must be even and at least 64 pixels.")
    if args.width * 16 == args.height * 9:
        aspect = "native portrait 9:16"
    elif args.width * 9 == args.height * 16:
        aspect = "native landscape 16:9"
    else:
        raise ValueError("Only exact native 9:16 portrait or 16:9 landscape dimensions are supported.")

    source_info = probe(source)
    source_videos = [s for s in source_info.get("streams", []) if s.get("codec_type") == "video"]
    if len(source_videos) != 1:
        raise ValueError(f"Expected exactly one source video stream, found {len(source_videos)}.")
    source_video = source_videos[0]
    actual_dimensions = (source_video.get("width"), source_video.get("height"))
    expected_dimensions = (args.width, args.height)
    if actual_dimensions != expected_dimensions:
        raise ValueError(
            f"Source renderer produced {actual_dimensions}; expected {expected_dimensions}. "
            "Post-render cropping, stretching and blurred padding are disabled."
        )
    if source_video.get("codec_name") != "h264":
        raise ValueError(f"Expected native H.264 source video, got {source_video.get('codec_name')}.")
    duration = seconds(source_info.get("format", {}).get("duration") or source_video.get("duration"))

    repo_root = Path.cwd().resolve()
    audio_file: Path | None = None
    if args.audio_path:
        candidate = (repo_root / args.audio_path).resolve()
        if not candidate.is_relative_to(repo_root) or not candidate.is_file():
            raise ValueError("Audio path must identify an existing file inside the checked-out repository.")
        audio_info = probe(candidate)
        if not any(s.get("codec_type") == "audio" for s in audio_info.get("streams", [])):
            raise ValueError(f"Audio input has no audio stream: {args.audio_path}")
        audio_file = candidate

    args.output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="finalize-style-") as temp_name:
        temp = Path(temp_name)
        if args.test_tone:
            audio_file = temp / "render-smoke-tone.wav"
            run([
                "ffmpeg", "-hide_banner", "-y", "-f", "lavfi", "-i",
                f"sine=frequency=660:duration={duration:.6f}:sample_rate=48000",
                "-af", "volume=0.20", "-c:a", "pcm_s16le", str(audio_file)
            ])

        if audio_file is not None:
            run([
                "ffmpeg", "-hide_banner", "-y", "-i", str(source), "-i", str(audio_file),
                "-filter_complex",
                f"[1:a:0]aresample=48000,volume={args.audio_gain:.4f},apad,atrim=duration={duration:.6f}[a]",
                "-map", "0:v:0", "-map", "[a]", "-c:v", "copy", "-c:a", "aac",
                "-b:a", "192k", "-ar", "48000", "-t", f"{duration:.6f}",
                "-movflags", "+faststart", str(args.output)
            ])
        else:
            shutil.copy2(source, args.output)

    result = probe(args.output)
    streams = result.get("streams", [])
    videos = [s for s in streams if s.get("codec_type") == "video"]
    audios = [s for s in streams if s.get("codec_type") == "audio"]
    if len(videos) != 1:
        raise ValueError(f"Expected exactly one final video stream, found {len(videos)}.")
    video = videos[0]
    audio = audios[0] if audios else None
    if (video.get("width"), video.get("height")) != expected_dimensions:
        raise ValueError("Final dimensions changed during audio mux.")
    if video.get("codec_name") != "h264":
        raise ValueError(f"Expected H.264 final video, got {video.get('codec_name')}.")
    if bool(audio) != bool(audio_file):
        raise ValueError("Final audio-stream presence does not match the selected audio input.")
    final_duration = seconds(result.get("format", {}).get("duration") or video.get("duration"))
    if abs(final_duration - duration) > 0.10:
        raise ValueError(f"Final duration changed unexpectedly: {final_duration:.3f}s vs {duration:.3f}s.")

    print("FINAL_RENDER_OK")
    print(json.dumps({
        "output": str(args.output),
        "aspect": aspect,
        "width": video["width"],
        "height": video["height"],
        "video_codec": video["codec_name"],
        "frame_rate": video.get("r_frame_rate"),
        "duration_seconds": round(final_duration, 3),
        "audio_codec": audio.get("codec_name") if audio else None,
        "audio_source": "test-tone" if args.test_tone else (args.audio_path or None),
        "size_bytes": args.output.stat().st_size
    }, indent=2))
    return 0

if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, ValueError, subprocess.CalledProcessError) as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        raise SystemExit(1)
