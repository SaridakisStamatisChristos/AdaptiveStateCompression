#!/usr/bin/env bash
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/../../.." && pwd)
P=research/asc-x-r10/r104-fast
OUT=$(realpath -m "$1")
mkdir -p "$OUT"
B=$(mktemp -d); trap 'rm -rf "$B"' EXIT
cd "$ROOT"
INC=(-I. -Iresearch/asc-x-r10/r103 -Iresearch/asc-x-r10/r104 -Iresearch/asc-x-r10/inplace -Iresearch/asc-x-r10/refine -Iresearch/asc-x-r10/src -Iresearch/asc-x-r9/src -Iresearch/asc-x-r9/refine -Iresearch/asc-x-r8/src -Iresearch/asc-x/src)
for CXX in g++ clang++; do
 C=${CXX//+/p}
 for T in uniform chain engine symbolic; do
  "$CXX" -std=c++20 -O2 "${INC[@]}" "$P/test_$T.cpp" -o "$B/test"
  "$B/test" > "$OUT/$T-test-$C.log"
 done
 "$CXX" -std=c++20 -O3 -DNDEBUG "${INC[@]}" "$P/bench.cpp" -o "$B/bench"
 "$B/bench" > "$OUT/fast-$C.csv"
 "$CXX" -std=c++20 -O1 -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer "${INC[@]}" "$P/test_uniform.cpp" -o "$B/test-san"
 "$B/test-san" > "$OUT/uniform-san-$C.log"
done
