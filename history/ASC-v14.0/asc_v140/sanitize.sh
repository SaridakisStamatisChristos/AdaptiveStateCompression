#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
build=$(mktemp -d); trap 'rm -rf "$build"' EXIT
for portable in native portable; do
  opts=(); if [[ $portable == portable ]]; then opts=(-U__SIZEOF_INT128__); fi
  "${CLANGXX:-clang++}" -std=c++20 -O1 -g -pthread -fsanitize=address,undefined -fno-omit-frame-pointer "${opts[@]}" v14-test.cpp -o "$build/$portable"
  "$build/$portable" quick
done
"${CXX:-g++}" -std=c++20 -O1 -g -pthread -fsanitize=thread -fno-omit-frame-pointer -no-pie v14-test.cpp -o "$build/tsan"
"$build/tsan" quick
