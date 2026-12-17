set -e
g++ -DTESTARENA -std=c++17 -O2 -Wno-narrowing -fno-math-errno -Ibuild src/test.cpp -o build/testrender -l:libEGL.so.1 -l:libGL.so.1
build/testrender
for i in quick quicksolo arena shop knife lobby10 tab plant armed round spec dm duo duooff; do convert build/$i.ppm -resize 860x build/${i}Sm.jpg; done
