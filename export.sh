#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
dest="${1:-.}"
mkdir -p "$dest"
base="$dest/洄光-潮生-20s"
bash compile.sh
./render 3840 1920 60 0 1200 1 2 1 2 1 2>render.log | ffmpeg -nostdin -v error -n -f rawvideo -pix_fmt rgba -video_size 3840x1920 -framerate 60 -i pipe:0 -i sound/ride20.wav -map 0:v -map 1:a -vf 'scale=in_range=full:out_range=tv:out_color_matrix=bt709,format=yuv420p' -c:v libx264 -preset veryfast -threads 8 -crf 16 -maxrate 212M -bufsize 295M -profile:v high -level:v 5.2 -colorspace bt709 -color_primaries bt709 -color_trc bt709 -c:a aac -b:a 256k -movflags +faststart -t 20 -metadata title="洄光 · 潮生" "$base-4K60.mp4"
tail -3 render.log
ffmpeg -v error -nostdin -n -i "$base-4K60.mp4" -vf 'scale=1920:960:flags=lanczos' -c:v libx264 -preset fast -crf 17 -maxrate 29M -bufsize 48M -profile:v high -level:v 4.2 -colorspace bt709 -color_primaries bt709 -color_trc bt709 -c:a copy -movflags +faststart "$base-60fps.mp4"
ls -lh "$base"*.mp4
