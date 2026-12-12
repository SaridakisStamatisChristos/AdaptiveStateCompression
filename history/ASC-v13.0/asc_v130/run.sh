#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
build=$(mktemp -d); trap 'rm -rf "$build"' EXIT
for f in v13-test v12-test inherited-test inherited-v11-test inherited-compiler-modes-test; do
  echo "=== $f ==="
  "${CXX:-g++}" -std=c++20 -O3 -pthread "$f.cpp" -o "$build/$f"
  "$build/$f"
done
"${CXX:-g++}" -std=c++20 -O2 -pthread checkpoint-demo.cpp -o "$build/checkpoint-demo"
PYTHONDONTWRITEBYTECODE=1 "${PYTHON:-python3}" checkpoint-store-test.py "$build/checkpoint-demo"
