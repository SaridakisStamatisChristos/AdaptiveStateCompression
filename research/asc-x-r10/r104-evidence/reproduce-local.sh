#!/usr/bin/env bash
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/../../.." && pwd)
P=research/asc-x-r10/r104
E=research/asc-x-r10/r104-evidence
OUT=$(realpath -m "${1:-$ROOT/r104-reproduced}")
mkdir -p "$OUT"
B=$(mktemp -d); trap 'rm -rf "$B"' EXIT
cd "$ROOT"
INC=(-I. -Iresearch/asc-x-r10/r103 -Iresearch/asc-x-r10/r104 -Iresearch/asc-x-r10/inplace -Iresearch/asc-x-r10/refine -Iresearch/asc-x-r10/src -Iresearch/asc-x-r9/src -Iresearch/asc-x-r9/refine -Iresearch/asc-x-r8/src -Iresearch/asc-x/src)
for CXX in g++ clang++; do
 C=${CXX//+/p}
 for T in test_cache test_boundaries test_deep test_unified; do
  "$CXX" -std=c++20 -O2 "${INC[@]}" "$P/$T.cpp" -o "$B/$T"; "$B/$T" > "$OUT/$T-$C.log"
 done
 "$CXX" -std=c++20 -O2 -DR104_L "${INC[@]}" "$P/test_boundaries.cpp" -o "$B/test_l"; "$B/test_l" > "$OUT/test_l-$C.log"
 for T in bench_cache bench_hot bench_sparse bench_lifecycle; do
  "$CXX" -std=c++20 -O3 -DNDEBUG "${INC[@]}" "$P/$T.cpp" -o "$B/$T"
 done
 "$B/bench_cache" > "$OUT/cache-$C.csv"; "$B/bench_hot" > "$OUT/hot-$C.csv"; "$B/bench_sparse" > "$OUT/sparse-$C.csv"
 for F in {0..6}; do python3 "$P/run_lifecycle.py" "$OUT/life-$C-$F.csv" "$B/bench_lifecycle" local "$F" full; done
 "$CXX" -std=c++20 -O2 "${INC[@]}" "$E/test_q.cpp" -o "$B/test_q"; "$B/test_q" > "$OUT/test_q-$C.log"
 "$CXX" -std=c++20 -O2 -pthread "${INC[@]}" "$E/test_tsan.cpp" -o "$B/test_thread"; "$B/test_thread" > "$OUT/test_thread-$C.log"
 "$CXX" -std=c++20 -O3 -DNDEBUG "${INC[@]}" "$E/bench_q.cpp" -o "$B/bench_q"
 for F in {0..6}; do python3 "$E/run_q.py" "$OUT/q-$C-$F.csv" "$B/bench_q" local "$F" full; done
 "$CXX" -std=c++20 -O2 "${INC[@]}" "$E/measure_memory.cpp" -o "$B/memory"; "$B/memory" > "$OUT/memory-$C.csv"
 "$CXX" -std=c++20 -O1 -g0 -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer "${INC[@]}" "$P/test_unified.cpp" -o "$B/san"; "$B/san" > "$OUT/san-$C.log"
done
printf 'COMPLETE\n'
