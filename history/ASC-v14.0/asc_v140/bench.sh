#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
build=$(mktemp -d); trap 'rm -rf "$build"' EXIT
for f in adaptive-benchmark inherited-benchmark; do
  echo "=== $f ==="
  "${CXX:-g++}" -std=c++20 -O3 -march=native -pthread "$f.cpp" -o "$build/$f"
  "$build/$f"
done
