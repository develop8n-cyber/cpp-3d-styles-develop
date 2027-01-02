#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$ROOT"
mkdir -p build
WIDTH=1080
HEIGHT=1920
FPS=24
FRAMES=1080
SOURCE="custom-stories/the-rope-that-stopped-the-bridge.cpp"
BINARY="build/rope-bridge-render"

clang++ -std=c++20 -O3 -fno-math-errno -ffp-contract=fast -Wall -Wextra \
  -Itemplate-216 "$SOURCE" -o "$BINARY"

"$BINARY" "$WIDTH" "$HEIGHT" 0 "$FRAMES" "$FRAMES" | \
  ffmpeg -hide_banner -nostdin -y -loglevel error \
    -filter_threads 1 -threads 1 \
    -f rawvideo -pix_fmt rgb24 -s "${WIDTH}x${HEIGHT}" -framerate "$FPS" -i pipe:0 \
    -frames:v "$FRAMES" -an -vf format=yuv420p \
    -c:v libx264 -preset fast -crf 17 -g "$FPS" \
    -colorspace bt709 -color_trc bt709 -color_primaries bt709 \
    -movflags +faststart build/story-picture.mp4

ffmpeg -hide_banner -nostdin -y -loglevel error \
  -i build/story-picture.mp4 \
  -vf "subtitles=custom-stories/the-rope-that-stopped-the-bridge.ass:fontsdir=/usr/share/fonts/truetype/dejavu" \
  -an -c:v libx264 -preset fast -crf 17 -pix_fmt yuv420p \
  -r "$FPS" -movflags +faststart \
  -metadata title="The Rope That Stopped the Bridge — Split bamboo thunder (#216)" \
  build/the-rope-that-stopped-the-bridge.mp4

ffprobe -v error -show_entries stream=codec_name,codec_type,width,height,r_frame_rate,nb_frames,pix_fmt \
  -show_entries format=duration -of json build/the-rope-that-stopped-the-bridge.mp4
ffmpeg -hide_banner -v error -i build/the-rope-that-stopped-the-bridge.mp4 -f null -
echo "PASS: full 45-second silent film rendered and decoded."
