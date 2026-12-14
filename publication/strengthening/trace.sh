set -eu
out=${OUT:-/tmp/s1}
python trace.py "$out"
eval "$(sed '/^build(){/,$d' build.sh)"
eval "$(grep '^ "\$@"' build.sh|sed 's/"\$@"/g++/;s/-DR9_CUDD -DR9_SYLVAN//;s/ -c .*$/ "$out\/trace.cpp" -o "$out\/trace"/')"
echo family,seed,op,left,right,other,first,changed,stride,power,tinyBuild,tinyEmit,concat,viewOperands,stack > trace.csv
"$out/trace" >> trace.csv
