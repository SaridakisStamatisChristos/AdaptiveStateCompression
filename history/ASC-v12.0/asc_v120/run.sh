#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
build=$(mktemp -d); trap 'rm -rf "$build"' EXIT
for f in v12-test inherited-test inherited-v11-test inherited-compiler-modes-test; do
  echo "=== $f ==="
  "${CXX:-g++}" -std=c++20 -O3 "$f.cpp" -o "$build/$f"
  "$build/$f"
done
