#!/bin/sh
g++ -O2 -std=c++17 -o relief main.cpp || exit 1
g++ -O2 -std=c++17 -o gen gen.cpp || exit 1
for cfg in "2 20 5 8 1 0" "3 50 5 10 1 0" "6 200 10 20 2 0" "10 500 20 30 3 0" "10 500 20 30 4 1"; do
    ./gen $cfg > bench_input.txt
    echo "K I D U seed light = $cfg"
    for r in 1 2 3 4 5; do
        ./relief < bench_input.txt 2>&1 >/dev/null | tail -1
    done
done
rm -f bench_input.txt
