#!/bin/bash
# Compiles and runs the simulation: tools/sim.sh [runs] [out]
cd "$(dirname "$0")/.." && O=${2:-$(mktemp)} && gcc -O2 -g -fsanitize=address,undefined -Wall -Isrc/c tools/sim.c src/c/lock.c src/c/run.c src/c/drive.c -lm -o "$O" && "$O" "${1:-300}"
