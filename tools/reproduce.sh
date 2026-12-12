#!/usr/bin/env bash
# v15 qualification; run in an extracted working copy.
set -euo pipefail
cd "$(dirname "$0")/.."
sha256sum -c SHA256SUMS >/dev/null
python3 tools/consolidate.py --check
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
for compiler in g++ clang++; do
  dir="$work/$compiler"; flags=()
  [[ $compiler != clang++ ]] || flags+=(-DASC_PORTABLE_ARITHMETIC=ON)
  cmake -S . -B "$dir" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER="$compiler" "${flags[@]}"
  cmake --build "$dir" --parallel 2
  ctest --test-dir "$dir" --parallel 2 --output-on-failure
 done
[[ ${1:-} == --full ]] || exit 0
g++ -std=c++20 -O2 -I. -DBASELINE tests/rc2_minkowski.cpp -o "$work/baseline"
"$work/baseline" 300
"$work/baseline" 300 mixed
for test in rc2_contract rc2_minkowski rc2_large_graph v15_diagram v15_large_graph v15_diagnostics; do
  clang++ -std=c++20 -O1 -g -pthread -Iinclude -fsanitize=address,undefined -fno-omit-frame-pointer "tests/$test.cpp" -o "$work/$test"
  if [[ $test == rc2_minkowski ]]; then "$work/$test" 30; "$work/$test" 30 mixed; else "$work/$test"; fi
 done
printf '#include <asc/asc.hpp>\n' > "$work/warnings.cpp"
for flags in '' '-DASC_NO_INT128=1'; do
  # Intentional empty or single compiler flag; no shell evaluation.
  g++ -std=c++20 $flags -Iinclude -Wall -Wextra -Wconversion -Wmisleading-indentation -Werror -fsyntax-only "$work/warnings.cpp"
 done
if [[ $(uname -s) == Linux ]]; then
  g++ -std=c++20 -O2 -pthread -Iinclude tests/rc2_small_stack.cpp -o "$work/stack"
  "$work/stack"
fi
g++ -std=c++20 -O3 -march=native -pthread -I. benchmarks/v15_inherited.cpp -o "$work/benchmark"
"$work/benchmark"

g++ -std=c++20 -O3 -march=native -I. benchmarks/v15_symbolic.cpp -o "$work/symbolic-benchmark"
"$work/symbolic-benchmark"
