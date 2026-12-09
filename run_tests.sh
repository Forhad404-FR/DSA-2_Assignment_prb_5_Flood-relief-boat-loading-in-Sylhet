#!/bin/sh
g++ -O2 -std=c++17 -o relief main.cpp || exit 1
for f in tests/*.txt; do
    echo "== $f"
    ./relief < "$f"
done
