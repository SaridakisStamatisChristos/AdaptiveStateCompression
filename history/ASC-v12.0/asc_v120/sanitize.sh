#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
build=$(mktemp -d); trap 'rm -rf "$build"' EXIT
for flags in '' '-U__SIZEOF_INT128__'; do
  "${CXX:-clang++}" -std=c++20 -O1 -g $flags -fsanitize=address,undefined -fno-omit-frame-pointer v12-test.cpp -o "$build/test"
  "$build/test" quick
done
