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
 "$CXX" -std=c++20 -O2 "${INC[@]}" "$P/test_stride.cpp" -o "$B/test"
 "$B/test" > "$OUT/test_stride-$C.log"
 "$CXX" -std=c++20 -O3 -DNDEBUG "${INC[@]}" "$P/bench_stride.cpp" -o "$B/bench"
 "$B/bench" > "$OUT/stride-$C.csv"
done
