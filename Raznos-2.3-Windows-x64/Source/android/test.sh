set -eu
g++ -std=c++17 -Isrc -Ibuild -O2 -Wno-narrowing -fno-math-errno android/test.cpp -o build/mobile-test -l:libEGL.so.1 -l:libGLESv2.so.2
build/mobile-test
