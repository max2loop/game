#!/bin/bash
set -eo pipefail
g++ -DCLIP -std=c++17 -O2 -Wno-narrowing -fno-math-errno -Ibuild src/test.cpp -o build/clip -l:libEGL.so.1 -l:libGL.so.1
build/clip | ffmpeg -loglevel error -y -f rawvideo -pix_fmt rgb24 -s 960x540 -r 25 -i - -c:v libx264 -threads 3 -crf 18 -preset fast -pix_fmt yuv420p build/footage.mp4
ffmpeg -loglevel error -y -i build/footage.mp4 -f s16le -ar 44100 -ac 1 -i build/game.pcm -c:v copy -c:a aac -b:a 96k -movflags +faststart out/Raznos-Gameplay.mp4
ffmpeg -loglevel error -y -i out/Raznos-Gameplay.mp4 -vf "fps=1,scale=480:-1,tile=2x4" build/frames.jpg
