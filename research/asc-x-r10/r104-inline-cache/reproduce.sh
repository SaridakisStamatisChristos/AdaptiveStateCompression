#!/usr/bin/env bash
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/../../.." && pwd)
OUT=$(realpath -m "$1")
CPU=${2:-}
mkdir -p "$OUT"
B=$(mktemp -d); trap 'rm -rf "$B"' EXIT
cd "$ROOT"
INC=(-I. -Iresearch/asc-x-r10/r103 -Iresearch/asc-x-r10/r104 -Iresearch/asc-x-r10/inplace -Iresearch/asc-x-r10/refine -Iresearch/asc-x-r10/src -Iresearch/asc-x-r9/src -Iresearch/asc-x-r9/refine -Iresearch/asc-x-r8/src -Iresearch/asc-x/src)
PIN=(); if [[ -n "$CPU" ]]; then PIN=(taskset -c "$CPU"); fi
for stage in r104-publication r104-inline r104-direct-publication r104-inline-cache; do
  P=research/asc-x-r10/$stage
  mkdir -p "$OUT/$stage"
  for CXX in g++ clang++; do
    C=${CXX//+/p}
    for test in "$P"/test_*.cpp; do
      NAME=$(basename "$test" .cpp)
      "$CXX" -std=c++20 -O2 "${INC[@]}" "$test" -o "$B/test"
      "$B/test" > "$B/$NAME-$C.log"
      mv "$B/$NAME-$C.log" "$OUT/$stage/"
    done
    "$CXX" -std=c++20 -O3 -DNDEBUG -fstack-usage "${INC[@]}" "$P/bench_broad.cpp" -o "$B/bench-$C"
    if [[ "$stage" == r104-publication ]]; then
      "$CXX" -std=c++20 -O3 -DNDEBUG -fstack-usage "${INC[@]}" "$P/diagnostic.cpp" -o "$B/diag-$C"
      "${PIN[@]}" "$B/diag-$C" > "$B/diag-$C.csv"
      "${PIN[@]}" python3 "$P/run_process.py" "$B/process-$C.csv" "$B/bench-$C" "$B/diag-$C"
      mv "$B/diag-$C.csv" "$B/process-$C.csv.diag" "$OUT/$stage/"
      if [[ "$CXX" == g++ ]]; then
        "$CXX" -std=c++20 -O3 -DNDEBUG "${INC[@]}" "$P/bench_fault.cpp" -o "$B/fault"
        "${PIN[@]}" python3 "$P/run_fault.py" "$B/fault-$C.csv" "$B/fault"
        mv "$B/fault-$C.csv" "$OUT/$stage/"
      fi
    else
      "${PIN[@]}" python3 "$P/run_process.py" "$B/process-$C.csv" "$B/bench-$C"
    fi
    mv "$B/process-$C.csv" "$OUT/$stage/"
    find "$B" -maxdepth 1 -name '*.su' -exec mv {} "$OUT/$stage/" \;
  done
done
