#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
build=$(mktemp -d); trap 'rm -rf "$build"' EXIT
for mode in native portable; do
  flags=(); [[ "$mode" == portable ]] && flags+=(-U__SIZEOF_INT128__)
  echo "=== ASan/UBSan $mode ==="
  "${SAN_CXX:-clang++}" -std=c++20 -O1 -g -pthread -fsanitize=address,undefined -fno-omit-frame-pointer "${flags[@]}" v13-test.cpp -o "$build/$mode"
  "$build/$mode" quick
done
echo '=== ThreadSanitizer ==='
"${TSAN_CXX:-g++}" -std=c++20 -O1 -g -pthread -fsanitize=thread v13-test.cpp -o "$build/tsan"
"$build/tsan" quick
