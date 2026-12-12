#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
build=$(mktemp -d)
trap 'rm -rf "$build"' EXIT
for f in test.cpp structural-test.cpp new-structural-test.cpp decomposition-test.cpp planner-test.cpp holdout-test.cpp v6-test.cpp v6-holdout.cpp v7-test.cpp index-test.cpp; do
  "${CXX:-g++}" -std=c++20 -O3 -march=native "$f" -o "$build/${f%.cpp}"
  "$build/${f%.cpp}" "$@"
done
for f in benchmark.cpp index-benchmark.cpp ntt-benchmark.cpp; do
  "${CXX:-g++}" -std=c++20 -O3 -march=native "$f" -o "$build/${f%.cpp}"
  "$build/${f%.cpp}"
done
