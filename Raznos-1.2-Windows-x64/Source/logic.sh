#!/bin/bash
set -e
g++ -std=c++17 -O1 -g -Wno-narrowing -fno-math-errno -Ibuild src/logic.cpp -o build/logic -l:libGL.so.1 "$@"
build/logic
