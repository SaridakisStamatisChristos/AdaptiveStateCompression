set -eu
top=${TOP:-$(realpath ../../..)}
ref=$top/ref
p=$ref/research/asc-x-r10
out=${OUT:-/tmp/s1}
mkdir -p "$out"
python generate.py "$ref" "$out/study.cpp"
sb=${SB:-/tmp/sbuild}/_deps
zig=${ZIG:-/tmp/zig/ziglang}
build(){
 name=$1; shift
 "$@" -std=gnu++20 -O3 -DNDEBUG -march=x86-64 -mtune=generic -DR9_CUDD -DR9_SYLVAN -I"$p/r104-word" -I"$ref" -I"$p/r103" -I"$p/r104" -I"$p/inplace" -I"$p/refine" -I"$p/src" -I"$ref/research/asc-x-r9/src" -I"$ref/research/asc-x-r9/refine" -I"$ref/research/asc-x-r8/src" -I"$ref/research/asc-x/src" -I"$top/cudd/cudd" -I"$top/sylvan/src" -I"$sb/sylvan-build/src" -I"$top/lace/src" -I"$sb/lace-build" -c "$out/study.cpp" -o "$out/$name.o"
 g++ "$out/$name.o" "$top/cudd/cudd/.libs/libcudd.a" "$sb/sylvan-build/src/libsylvan.a" "$sb/lace-build/liblace.a" -lm -pthread -o "$out/$name"
}
build gcc g++ >"$out/gcc.log" 2>&1 & g=$!
build clang "$zig/zig" clang --target=x86_64-linux-gnu -isystem "$zig/lib/include" -xc++ >"$out/clang.log" 2>&1 & c=$!
wait "$g"; wait "$c"
