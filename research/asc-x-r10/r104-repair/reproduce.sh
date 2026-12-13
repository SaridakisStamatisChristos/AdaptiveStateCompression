#!/usr/bin/env bash
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/../../.." && pwd)
P=research/asc-x-r10/r104-repair
OUT=$(realpath -m "${1:-$ROOT/r104-repair-reproduced}")
mkdir -p "$OUT"
B=$(mktemp -d); trap 'rm -rf "$B"' EXIT
cd "$ROOT"
INC=(-I. -Iresearch/asc-x-r10/r103 -Iresearch/asc-x-r10/r104 -Iresearch/asc-x-r10/inplace -Iresearch/asc-x-r10/refine -Iresearch/asc-x-r10/src -Iresearch/asc-x-r9/src -Iresearch/asc-x-r9/refine -Iresearch/asc-x-r8/src -Iresearch/asc-x/src)
for CXX in g++ clang++; do
 C=${CXX//+/p}
 for T in test test_t test_u test_v test_w; do
  "$CXX" -std=c++20 -O2 "${INC[@]}" "$P/$T.cpp" -o "$B/$T"
  "$B/$T" > "$OUT/$T-$C.log"
 done
 for T in test_adversarial test_publish; do
  "$CXX" -std=c++20 -O1 -fsanitize=address,undefined -fno-sanitize-recover=all "${INC[@]}" "$P/$T.cpp" -o "$B/$T"
  "$B/$T" > "$OUT/$T-$C-san.log"
 done
 for T in bench bench_t bench_uv bench_w; do
  "$CXX" -std=c++20 -O3 -DNDEBUG "${INC[@]}" "$P/$T.cpp" -o "$B/$T"
 done
 python3 "$P/run.py" "$OUT/bench-$C.csv" "$B/bench"
 python3 "$P/run_t.py" "$OUT/bench-t-$C.csv" "$B/bench_t"
 "$B/bench_uv" > "$OUT/bench-uv-$C.csv"
 "$B/bench_w" > "$OUT/bench-w-$C.csv"
done
g++ -std=c++20 -O2 "${INC[@]}" "$P/measure_memory.cpp" -o "$B/memory"
"$B/memory" > "$OUT/memory.csv"
python3 "$P/analyze.py" "$OUT/bench-gpp.csv" "$OUT/bench-clangpp.csv" "$OUT/bench-t-gpp.csv" "$OUT/bench-t-clangpp.csv" > "$OUT/broad-analysis.json"
python3 "$P/analyze_uv.py" "$OUT/bench-uv-gpp.csv" "$OUT/bench-uv-clangpp.csv" "$OUT/bench-w-gpp.csv" "$OUT/bench-w-clangpp.csv" > "$OUT/targeted-analysis.json"
echo COMPLETE
