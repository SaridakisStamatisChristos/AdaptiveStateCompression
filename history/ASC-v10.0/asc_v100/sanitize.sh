#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
build=$(mktemp -d)
trap 'rm -rf "$build"' EXIT
for f in test v9-test v10-test hybrid-test; do
  echo "=== $f ==="
  "${SAN_CXX:-clang++}" -std=c++20 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -U__SIZEOF_INT128__ "$f.cpp" -o "$build/$f"
  "$build/$f" quick
done
