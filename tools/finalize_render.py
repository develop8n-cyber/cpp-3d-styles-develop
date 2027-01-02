#!/usr/bin/env python3
"""Create a validated social-ready MP4 from a catalogue style render."""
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
        check=True,
        capture_output=True,
        text=True,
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
    parser.add_argument("--aspect-ratio", choices=("landscape", "portrait"), default="portrait")
    parser.add_argument("--audio-path", default="", help="Audio file path relative to repository root")
    parser.add_argument("--test-tone", action="store_true", help="Generate a temporary test tone instead of using a real audio file")
    parser.add_argument("--audio-gain", type=float, default=1.0)
    parser.add_argument("--width", type=int, default=1080)
    parser.add_argument("--height", type=int, default=1920)
    args = parser.parse_args()

    source = args.video.resolve()
    if not source.is_file():
        raise FileNotFoundError(f"Source video not found: {source}")
    if args.audio_path and args.test_tone:
        raise ValueError("Choose either --audio-path or --test-tone, not both.")
    if not 0.0 <= args.audio_gain <= 2.0:
        raise ValueError("Audio gain must be between 0.0 and 2.0.")
    if args.width < 2 or args.height < 2 or args.width % 2 or args.height % 2:
        raise ValueError("Output dimensions must be positive even numbers.")

    source_info = probe(source)
    video_streams = [s for s in source_info.get("streams", []) if s.get("codec_type") == "video"]
    if not video_streams:
        raise ValueError("Source file contains no video stream.")
    duration = seconds(source_info.get("format", {}).get("duration") or video_streams[0].get("duration"))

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
        video_only = temp / "video-only.mp4"

        if args.aspect_ratio == "portrait":
            # Keep the entire original landscape frame visible in the middle.
            # A softened, darkened crop of the same moving footage fills the canvas.
            filter_graph = (
                f"[0:v]split=2[bgsrc][fgsrc];"
                f"[bgsrc]scale={args.width}:{args.height}:force_original_aspect_ratio=increase:flags=lanczos,"
                f"crop={args.width}:{args.height},boxblur=24:2,eq=brightness=-0.18:saturation=0.85[bg];"
                f"[fgsrc]scale={args.width}:-2:flags=lanczos[fg];"
                f"[bg][fg]overlay=(W-w)/2:(H-h)/2:shortest=1,setsar=1,format=yuv420p[v]"
            )
            run([
                "ffmpeg", "-hide_banner", "-y", "-i", str(source),
                "-filter_complex", filter_graph, "-map", "[v]", "-an",
                "-c:v", "libx264", "-preset", "medium", "-crf", "18", "-r", "24",
                "-pix_fmt", "yuv420p", "-movflags", "+faststart", str(video_only),
            ])
        else:
            shutil.copy2(source, video_only)

        if args.test_tone:
            audio_file = temp / "render-smoke-tone.wav"
            run([
                "ffmpeg", "-hide_banner", "-y", "-f", "lavfi", "-i",
                f"sine=frequency=660:duration={duration:.6f}:sample_rate=48000",
                "-af", "volume=0.20", "-c:a", "pcm_s16le", str(audio_file),
            ])

        if audio_file is not None:
            run([
                "ffmpeg", "-hide_banner", "-y", "-i", str(video_only), "-i", str(audio_file),
                "-filter_complex", f"[1:a:0]aresample=48000,volume={args.audio_gain:.4f},apad,atrim=duration={duration:.6f}[a]",
                "-map", "0:v:0", "-map", "[a]", "-c:v", "copy", "-c:a", "aac",
                "-b:a", "192k", "-ar", "48000", "-t", f"{duration:.6f}",
                "-movflags", "+faststart", str(args.output),
            ])
        else:
            shutil.copy2(video_only, args.output)

    result = probe(args.output)
    streams = result.get("streams", [])
    video = next((s for s in streams if s.get("codec_type") == "video"), None)
    audio = next((s for s in streams if s.get("codec_type") == "audio"), None)
    if video is None:
        raise ValueError("Final MP4 contains no video stream.")
    expected_dimensions = (args.width, args.height) if args.aspect_ratio == "portrait" else (video_streams[0].get("width"), video_streams[0].get("height"))
    actual_dimensions = (video.get("width"), video.get("height"))
    if actual_dimensions != expected_dimensions:
        raise ValueError(f"Unexpected final dimensions: {actual_dimensions}; expected {expected_dimensions}.")
    if video.get("codec_name") != "h264":
        raise ValueError(f"Expected H.264 video, got {video.get('codec_name')}.")
    if bool(audio) != bool(audio_file):
        raise ValueError("Final audio-stream presence does not match the selected audio input.")
    final_duration = seconds(result.get("format", {}).get("duration") or video.get("duration"))
    if abs(final_duration - duration) > 0.10:
        raise ValueError(f"Final duration changed unexpectedly: {final_duration:.3f}s vs {duration:.3f}s.")

    print("FINAL_RENDER_OK")
    print(json.dumps({
        "output": str(args.output),
        "width": video["width"],
        "height": video["height"],
        "video_codec": video["codec_name"],
        "frame_rate": video.get("r_frame_rate"),
        "duration_seconds": round(final_duration, 3),
        "audio_codec": audio.get("codec_name") if audio else None,
        "audio_source": "test-tone" if args.test_tone else (args.audio_path or None),
        "size_bytes": args.output.stat().st_size,
    }, indent=2))
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, ValueError, subprocess.CalledProcessError) as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        raise SystemExit(1)
