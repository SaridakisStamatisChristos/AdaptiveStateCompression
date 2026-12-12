#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
build=$(mktemp -d); trap 'rm -rf "$build"' EXIT
case "${1:-all}" in
  all) cases=(managed inherited);;
  managed|inherited) cases=("$1");;
  *) echo 'usage: bench.sh [managed|inherited]' >&2; exit 2;;
esac
for f in "${cases[@]}"; do
  if [[ ${#cases[@]} -gt 1 ]]; then echo "=== $f ==="; fi
  "${CXX:-g++}" -std=c++20 -O3 -march=native -pthread "$f-benchmark.cpp" -o "$build/$f"
  "$build/$f"
done
