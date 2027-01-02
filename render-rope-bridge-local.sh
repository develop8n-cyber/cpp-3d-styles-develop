#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")" && pwd)"
cd "$ROOT"

for tool in clang++ ffmpeg ffprobe python3; do
  command -v "$tool" >/dev/null || {
    echo "Missing required tool: $tool" >&2
    exit 1
  }
done

mkdir -p style-output/final

python3 tools/render_story_cpp.py \
  --source custom-stories/the-rope-that-stopped-the-bridge.cpp \
  --style-root template-216 \
  --style-code 40d \
  --width 1080 --height 1920 \
  --first-frame 0 --frames 1080 --total-frames 1080 --fps 24 \
  --output style-output/final/story-picture.mp4

ffmpeg -hide_banner -nostdin -y \
  -i style-output/final/story-picture.mp4 \
  -vf "subtitles=custom-stories/the-rope-that-stopped-the-bridge.ass:fontsdir=/usr/share/fonts/truetype/dejavu" \
  -an -c:v libx264 -preset fast -crf 17 -pix_fmt yuv420p \
  -r 24 -movflags +faststart \
  style-output/final/the-rope-that-stopped-the-bridge.mp4

ffmpeg -hide_banner -v error \
  -i style-output/final/the-rope-that-stopped-the-bridge.mp4 -f null -

ffprobe -v error -show_streams -show_format -of json \
  style-output/final/the-rope-that-stopped-the-bridge.mp4
