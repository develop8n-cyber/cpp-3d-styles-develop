#!/usr/bin/env python3
"""Compile an adapted C++ story scene and render an exact native-aspect MP4."""
from __future__ import annotations
import argparse
import json
import subprocess
import sys
import tempfile
from pathlib import Path

def probe(path: Path) -> dict:
    result = subprocess.run(
        ["ffprobe", "-v", "error", "-show_streams", "-show_format", "-of", "json", str(path)],
        check=True, capture_output=True, text=True
    )
    return json.loads(result.stdout)

def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", required=True, help="C++ story renderer under custom-stories/")
    parser.add_argument("--style-root", required=True, type=Path)
    parser.add_argument("--style-code", required=True)
    parser.add_argument("--width", type=int, required=True)
    parser.add_argument("--height", type=int, required=True)
    parser.add_argument("--first-frame", type=int, default=0, help="Absolute first frame in the story timeline")
    parser.add_argument("--frames", type=int, required=True, help="Number of consecutive frames to render")
    parser.add_argument("--total-frames", type=int, required=True, help="Full story timeline length, including frames outside an excerpt")
    parser.add_argument("--fps", type=int, default=24)
    parser.add_argument("--output", required=True, type=Path)
    args = parser.parse_args()

    repo = Path.cwd().resolve()
    source = (repo / args.source).resolve()
    if not source.is_relative_to(repo / "custom-stories") or not source.is_file() or source.suffix.lower() not in {".cpp", ".cc", ".cxx"}:
        raise ValueError("Story source must be an existing C++ file inside custom-stories/.")
    style_root = args.style_root.resolve()
    if not style_root.is_relative_to(repo) or not style_root.is_dir():
        raise ValueError("Extracted style source directory is missing.")
    if args.width < 64 or args.height < 64 or args.width % 2 or args.height % 2:
        raise ValueError("Native render dimensions must be even and at least 64 pixels.")
    if args.first_frame < 0:
        raise ValueError("First frame cannot be negative.")
    if args.total_frames < 1 or args.total_frames > args.fps * 180:
        raise ValueError("Full story timeline must contain 1 to 180 seconds of frames.")
    if args.frames < 1 or args.first_frame + args.frames > args.total_frames:
        raise ValueError("Requested excerpt must stay within the full story timeline.")
    if args.fps != 24:
        raise ValueError("The production pipeline currently uses a locked 24 fps timeline.")
    # Native vertical or landscape frame only: no letterboxing, background fill or post-crop.
    if args.width * 16 == args.height * 9:
        aspect = "portrait-9:16"
    elif args.width * 9 == args.height * 16:
        aspect = "landscape-16:9"
    else:
        raise ValueError("Choose an exact 9:16 portrait or 16:9 landscape canvas.")

    code = args.style_code
    unit = code[:-1] if len(code) >= 2 and code[-1] in "abcd" and code[:-1].isdigit() else code
    include_dirs = []
    for candidate in (style_root / "src" / unit, style_root / "src" / code, style_root):
        if candidate.is_dir() and candidate not in include_dirs:
            include_dirs.append(candidate)
    if not include_dirs:
        raise ValueError("Could not locate selected style headers to compile the adapted story.")

    args.output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="cpp-story-render-") as temp_dir:
        temp = Path(temp_dir)
        exe = temp / "story-render"
        compile_cmd = [
            "clang++", "-std=c++20", "-O3", "-fno-math-errno", "-ffp-contract=fast",
            "-Wall", "-Wextra",
        ]
        for include_dir in include_dirs:
            compile_cmd += ["-I", str(include_dir)]
        compile_cmd += [str(source), "-o", str(exe)]
        print("$ " + " ".join(compile_cmd), flush=True)
        subprocess.run(compile_cmd, cwd=repo, check=True)

        raw = subprocess.Popen(
            [str(exe), str(args.width), str(args.height), str(args.first_frame), str(args.frames), str(args.total_frames)],
            cwd=source.parent, stdout=subprocess.PIPE, stderr=None
        )
        assert raw.stdout is not None
        ffmpeg_cmd = [
            "ffmpeg", "-hide_banner", "-nostdin", "-y", "-loglevel", "error",
            "-filter_threads", "1", "-threads", "1",
            "-f", "rawvideo", "-pix_fmt", "rgb24",
            "-s", f"{args.width}x{args.height}", "-framerate", str(args.fps),
            "-i", "pipe:0", "-frames:v", str(args.frames),
            "-an", "-vf", "format=yuv420p", "-c:v", "libx264",
            "-preset", "fast", "-crf", "17", "-g", str(args.fps),
            "-colorspace", "bt709", "-color_trc", "bt709",
            "-color_primaries", "bt709", "-movflags", "+faststart",
            "-metadata", f"title=Adapted C++ story using style {args.style_code}",
            str(args.output)
        ]
        try:
            print("$ " + " ".join(ffmpeg_cmd), flush=True)
            subprocess.run(ffmpeg_cmd, stdin=raw.stdout, cwd=repo, check=True)
        except BaseException:
            raw.kill()
            raise
        finally:
            raw.stdout.close()
        return_code = raw.wait()
        if return_code:
            raise RuntimeError(f"C++ story renderer exited with status {return_code}.")

    data = probe(args.output)
    streams = data.get("streams", [])
    videos = [s for s in streams if s.get("codec_type") == "video"]
    if len(videos) != 1:
        raise ValueError(f"Expected one video stream; found {len(videos)}.")
    video = videos[0]
    expected = {
        "codec_name": "h264",
        "width": args.width,
        "height": args.height,
        "r_frame_rate": f"{args.fps}/1",
        "nb_frames": str(args.frames),
        "pix_fmt": "yuv420p",
    }
    for key, value in expected.items():
        if video.get(key) != value:
            raise ValueError(f"{key} mismatch: expected {value!r}, got {video.get(key)!r}.")
    duration = float(data["format"]["duration"])
    expected_duration = args.frames / args.fps
    if abs(duration - expected_duration) > 0.05:
        raise ValueError(f"Duration mismatch: expected {expected_duration}, got {duration}.")
    print(json.dumps({
        "status": "NATIVE_STORY_RENDER_OK",
        "aspect": aspect,
        "width": args.width,
        "height": args.height,
        "fps": args.fps,
        "first_frame": args.first_frame,
        "frames": args.frames,
        "total_frames": args.total_frames,
        "full_timeline_duration_seconds": round(args.total_frames / args.fps, 3),
        "timeline_start_seconds": round(args.first_frame / args.fps, 3),
        "duration_seconds": round(duration, 3),
        "size_bytes": args.output.stat().st_size,
        "source": str(source.relative_to(repo)),
        "style_code": args.style_code,
    }, indent=2))
    return 0

if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, ValueError, RuntimeError, subprocess.CalledProcessError) as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        raise SystemExit(1)
