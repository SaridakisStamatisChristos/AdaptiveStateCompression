#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
build=$(mktemp -d)
trap 'rm -rf "$build"' EXIT
for f in test.cpp v7-test.cpp index-test.cpp; do
  "${CXX:-clang++}" -std=c++20 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -U__SIZEOF_INT128__ "$f" -o "$build/${f%.cpp}"
  "$build/${f%.cpp}" quick
done
