#!/usr/bin/env bash
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/../../.." && pwd)
P=research/asc-x-r10/r104-word
OUT=$(realpath -m "$1")
mkdir -p "$OUT"
B=$(mktemp -d); trap 'rm -rf "$B"' EXIT
cd "$ROOT"
INC=(-I. -Iresearch/asc-x-r10/r103 -Iresearch/asc-x-r10/r104 -Iresearch/asc-x-r10/inplace -Iresearch/asc-x-r10/refine -Iresearch/asc-x-r10/src -Iresearch/asc-x-r9/src -Iresearch/asc-x-r9/refine -Iresearch/asc-x-r8/src -Iresearch/asc-x/src)
for CXX in g++ clang++; do
 C=${CXX//+/p}
 "$CXX" --version > "$OUT/compiler-$C.txt"
 for T in test_grid test_engine; do
  "$CXX" -std=c++20 -O2 "${INC[@]}" "$P/$T.cpp" -o "$B/$T"
  "$B/$T" > "$OUT/$T-$C.log"
 done
 "$CXX" -std=c++20 -O3 -DNDEBUG "${INC[@]}" "$P/bench.cpp" -o "$B/bench"
 "$B/bench" > "$OUT/bench-$C.csv"
 "$CXX" -std=c++20 -O1 -fsanitize=address,undefined -fno-sanitize-recover=all "${INC[@]}" "$P/test_grid.cpp" -o "$B/grid-san"
 "$B/grid-san" > "$OUT/grid-san-$C.log"
done
