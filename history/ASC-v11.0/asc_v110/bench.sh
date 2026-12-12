#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
build=$(mktemp -d); trap 'rm -rf "$build"' EXIT
for f in algebra-benchmark benchmark; do
  "${CXX:-g++}" -std=c++20 -O3 -march=native "$f.cpp" -o "$build/$f"; "$build/$f"
done
