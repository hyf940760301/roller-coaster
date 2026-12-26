#!/bin/bash
set -e
clang++ -fobjc-arc -O3 -ffast-math -std=c++17 main.mm -o render -framework Metal -framework Foundation
