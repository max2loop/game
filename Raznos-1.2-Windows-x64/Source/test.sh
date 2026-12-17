#!/bin/bash
set -e
g++ -std=c++17 -O2 -Wno-narrowing -fno-math-errno -Ibuild src/test.cpp -o build/test -l:libEGL.so.1 -l:libGL.so.1 "$@"
build/test
for f in build/*.ppm; do convert "$f" "${f%.ppm}.jpg"; done
