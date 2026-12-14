set -eu
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
p=research/asc-x-r10/r104-word
out=publication/stride
{ g++ --version; uname -sm; grep -m1 'model name' /proc/cpuinfo; sha256sum "$p"/{bench_stride.cpp,word_engine.hpp,stride_engine.hpp}; } > "$out/host.txt"
g++ -std=c++20 -O2 "$p/test_grid.cpp" -o "$d/grid"
"$d/grid" > "$out/grid.txt"
g++ -std=c++20 -O3 -DNDEBUG -I. -Iresearch/asc-x-r10/r103 -Iresearch/asc-x-r10/r104 -Iresearch/asc-x-r10/inplace -Iresearch/asc-x-r10/refine -Iresearch/asc-x-r10/src -Iresearch/asc-x-r9/src -Iresearch/asc-x-r9/refine -Iresearch/asc-x-r8/src -Iresearch/asc-x/src "$p/bench_stride.cpp" -o "$d/pilot"
"$d/pilot" > "$out/pilot.csv"
