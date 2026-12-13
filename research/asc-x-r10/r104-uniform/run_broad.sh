#!/usr/bin/env bash
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/../../.." && pwd)
P=research/asc-x-r10/r104-uniform
OUT=$(realpath -m "$1")
mkdir -p "$OUT"
B=$(mktemp -d); trap 'rm -rf "$B"' EXIT
cd "$ROOT"
INC=(-I. -Iresearch/asc-x-r10/r103 -Iresearch/asc-x-r10/r104 -Iresearch/asc-x-r10/inplace -Iresearch/asc-x-r10/refine -Iresearch/asc-x-r10/src -Iresearch/asc-x-r9/src -Iresearch/asc-x-r9/refine -Iresearch/asc-x-r8/src -Iresearch/asc-x/src)
for CXX in g++ clang++; do
 C=${CXX//+/p}
 "$CXX" -std=c++20 -O3 -DNDEBUG "${INC[@]}" "$P/bench_broad.cpp" -o "$B/bench"
 "$CXX" -std=c++20 -O3 -DNDEBUG -DR103_R7 -Iresearch/asc-x/src "$P/bench_broad.cpp" -o "$B/r7"
 python3 "$P/run_broad.py" "$OUT/broad-$C.csv" "$B/bench" "$B/r7"
done
