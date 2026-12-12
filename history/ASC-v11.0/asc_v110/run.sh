#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
build=$(mktemp -d); trap 'rm -rf "$build"' EXIT
for f in test structural-test new-structural-test decomposition-test planner-test v6-test compiler-modes-test v11-test; do
  echo "=== $f ==="; "${CXX:-g++}" -std=c++20 -O3 "$f.cpp" -o "$build/$f"; "$build/$f"
done
for f in v7-test index-test v8-test v9-test v10-test hybrid-test holdout-test v6-holdout; do
  echo "=== $f ==="; "${CXX:-g++}" -std=c++20 -O2 "$f.cpp" -o "$build/$f"
  if [[ ${1:-} == full ]]; then "$build/$f"; else "$build/$f" quick; fi
done
