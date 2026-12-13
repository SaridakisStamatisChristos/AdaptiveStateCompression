#!/usr/bin/env bash
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/../../.." && pwd)
P=research/asc-x-r10/r104-layout
OUT=$(realpath -m "${1:?output directory}")
mkdir -p "$OUT"
B=$(mktemp -d); trap 'rm -rf "$B"' EXIT
cd "$ROOT"
INC=(-I. -Iresearch/asc-x-r10/r103 -Iresearch/asc-x-r10/r104 -Iresearch/asc-x-r10/inplace -Iresearch/asc-x-r10/refine -Iresearch/asc-x-r10/src -Iresearch/asc-x-r9/src -Iresearch/asc-x-r9/refine -Iresearch/asc-x-r8/src -Iresearch/asc-x/src)
PIN=(); if [[ -n ${2:-} ]]; then PIN=(taskset -c "$2"); fi
{ uname -a; lscpu; g++ --version; clang++ --version; python3 --version; } > "$OUT/environment.txt"
for CXX in g++ clang++; do
 C=${CXX//+/p}
 for f in "$P"/test_*.cpp; do
  n=$(basename "$f" .cpp)
  "$CXX" -std=c++20 -O2 -pthread "${INC[@]}" "$f" -o "$B/$n"
  "$B/$n" > "$OUT/$n-$C.log"
 done
 for n in bench bench_direct bench_token bench_sparse bench_hot measure_memory bench_sparse_index bench_hot_token bench_sparse_token; do
  "$CXX" -std=c++20 -O3 -DNDEBUG "${INC[@]}" "$P/$n.cpp" -o "$B/$n"
 done
 "${PIN[@]}" python3 "$P/run.py" "$OUT/algebra-$C.csv" "$B/bench"
 "${PIN[@]}" python3 "$P/run_direct.py" "$OUT/direct-$C.csv" "$B/bench_direct"
 "${PIN[@]}" python3 "$P/run_token.py" "$OUT/token-$C.csv" "$B/bench_token"
 for n in bench_sparse bench_hot measure_memory bench_sparse_index bench_hot_token bench_sparse_token; do
  "${PIN[@]}" "$B/$n" > "$OUT/$n-$C.csv.partial"
  mv "$OUT/$n-$C.csv.partial" "$OUT/$n-$C.csv"
 done
 done
python3 "$P/analyze.py" "$OUT" "$OUT/analysis.json"
