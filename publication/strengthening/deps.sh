# Run from publication/strengthening in a clean clone, two parents below study.
set -eu
top=${TOP:-$(realpath ../../..)}
git -C ../.. worktree add --detach "$top/ref" 73e8e3cd9ab8d37a6450cac7069b5b38e382293e
cd "$top"
checkout_dep(){
 git clone "https://github.com/$1.git" "$2"
 git -C "$2" checkout --detach "$3"
}
checkout_dep cuddorg/cudd cudd f54f533303640afd5dbe47a05ebeabb3066f2a25
checkout_dep trolando/sylvan sylvan fe8f9463a5f64ea8542534d82dd74a6766de127b
checkout_dep trolando/lace lace d6ff29179d9a5035dd91a8f6b58f635964460e34
(cd cudd; touch aclocal.m4 configure Makefile.in config.h.in; bash configure --prefix=/tmp/cud --enable-static --disable-shared CFLAGS="-O3 -DNDEBUG -std=gnu11"; make SHELL=/bin/bash -j3 cudd/libcudd.la)
python -m pip install --target=/tmp/zig ziglang==0.14.1
python -m pip install --target=/tmp/cm cmake==3.31.6
cm=/tmp/cm/cmake/data/bin/cmake
"$cm" -S ref/research/asc-x-r10/r104-word-native -B /tmp/sbuild -DR104_SYLVAN=ON -DCMAKE_BUILD_TYPE=Release -DFETCHCONTENT_SOURCE_DIR_LACE="$PWD/lace" -DFETCHCONTENT_SOURCE_DIR_SYLVAN="$PWD/sylvan"
"$cm" --build /tmp/sbuild --target sylvan -j3
