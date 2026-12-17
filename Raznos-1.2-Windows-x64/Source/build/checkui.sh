set -e
g++ -DTESTROOM -std=c++17 -O2 -Wno-narrowing -fno-math-errno -Ibuild src/test.cpp -o build/testroom -l:libEGL.so.1 -l:libGL.so.1
build/testroom
for i in online-menu create through room code friends coop pause12; do convert build/$i.ppm -resize 860x build/${i}Sm.jpg; done
