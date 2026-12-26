#!/bin/bash
set -e
mkdir -p inspection
clang++ -O3 -std=c++17 checkfish.cpp -o checkfish
clang++ -O3 -std=c++17 checkgiants.cpp -o checkgiants
clang++ -O3 -std=c++17 checkenvelope.cpp -o checkenvelope
./checkenvelope |tee inspection/limit.log
./checkgiants > inspection/giants.log
awk '$1>11' inspection/giants.log|sort -nk2|head -3
awk '$1>11' inspection/giants.log|sort -nk3|head -3
awk '$1<11' inspection/giants.log|sort -nk2|head -3
./checkfish 120|tee inspection/fish.log
