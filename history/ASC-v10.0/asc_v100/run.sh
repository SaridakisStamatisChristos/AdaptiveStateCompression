#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
build=$(mktemp -d)
trap 'rm -rf "$build"' EXIT
for f in test structural-test new-structural-test decomposition-test planner-test v6-test v7-test index-test v8-test v9-test v10-test hybrid-test holdout-test v6-holdout benchmark symbolic-benchmark hybrid-benchmark restore-benchmark; do
  echo "=== $f ==="
  "${CXX:-g++}" -std=c++20 -O3 -march=native "$f.cpp" -o "$build/$f"
  "$build/$f"
done
