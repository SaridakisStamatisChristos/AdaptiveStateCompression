#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
build=$(mktemp -d)
trap 'rm -rf "$build"' EXIT
for f in test structural-test new-structural-test decomposition-test planner-test v6-test v7-test index-test v8-test v9-test; do
  "${CXX:-g++}" -std=c++20 -O3 -march=native "$f.cpp" -o "$build/$f"
  "$build/$f"
done
for f in holdout-test v6-holdout; do
  "${CXX:-g++}" -std=c++20 -O3 -march=native "$f.cpp" -o "$build/$f"
  if [[ ${ASC_FULL_HOLDOUT:-0} == 1 ]]; then "$build/$f"; else "$build/$f" quick; fi
done
for f in benchmark diagram-benchmark; do
  "${CXX:-g++}" -std=c++20 -O3 -march=native "$f.cpp" -o "$build/$f"
  "$build/$f"
done
