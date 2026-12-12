#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
for name in v14-test v13-test v12-test v11-test; do
  echo "=== ASAN/UBSAN $name ==="
  "${CLANGXX:-clang++}" -std=c++20 -O1 -g -pthread -Iinclude -fsanitize=address,undefined -fno-omit-frame-pointer "tests/ported/$name.cpp" -o "$work/$name"
  "$work/$name" quick
 done
 echo '=== PORTABLE ASAN/UBSAN v14 ==='
 "${CLANGXX:-clang++}" -std=c++20 -O1 -g -pthread -Iinclude -DASC_NO_INT128=1 -fsanitize=address,undefined -fno-omit-frame-pointer tests/ported/v14-test.cpp -o "$work/portable"
 "$work/portable" quick
