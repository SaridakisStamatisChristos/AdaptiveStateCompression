#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
build=$(mktemp -d)
trap 'rm -rf "$build"' EXIT
cxx=${CXX:-g++}
for f in test.cpp *-test.cpp v6-holdout.cpp; do
  "$cxx" -std=c++20 -O3 -march=native "$f" -o "$build/${f%.cpp}"
  "$build/${f%.cpp}" "$@"
done
for f in benchmark.cpp ntt-benchmark.cpp; do
  "$cxx" -std=c++20 -O3 -march=native "$f" -o "$build/${f%.cpp}"
  "$build/${f%.cpp}"
done
