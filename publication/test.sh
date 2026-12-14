set -eu
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
g++ --version | head -1
for t in aa_stride aa_contract aa_chain v15_diagram; do
 g++ -I.. -I../include -std=c++20 -O2 ../tests/$t.cpp -pthread -o "$d/$t"
 "$d/$t"
done
g++ -std=c++20 -O2 -I../include oracle.cpp -o "$d/oracle"
"$d/oracle" > oracle.csv 2> routes.csv
wc -l oracle.csv
