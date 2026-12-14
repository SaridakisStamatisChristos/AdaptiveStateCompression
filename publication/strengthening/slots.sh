set -eu
out=${OUT:-/tmp/s1}
eval "$(sed '/^build(){/,$d' build.sh)"
eval "$(grep '^ "\$@"' build.sh|sed 's/"\$@"/g++/;s/-DR9_CUDD -DR9_SYLVAN//;s/ -c .*$/ "slots.cpp" -o "$out\/slots"/')"
"$out/slots" > slots.txt
