#!/bin/bash
set -e
g++ -std=c++17 -O2 -Wno-narrowing -fno-math-errno -Ibuild src/match_test.cpp -o build/matches -l:libGL.so.1 "$@"
build/matches
