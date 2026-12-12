#!/usr/bin/env bash
# Use a fresh extracted working copy; full verification rewrites evidence.
set -euo pipefail
cd "$(dirname "$0")/.."
sha256sum -c SHA256SUMS >/dev/null
python3 tools/consolidate.py --check
for preset in linux-gcc linux-portable; do
 cmake --preset "$preset"
 cmake --build --preset "$preset" --parallel 2
 ctest --preset "$preset" --parallel 2
done
if [[ ${1:-} != --full ]]; then exit 0; fi
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
python3 tools/qualify.py --scope history --full-history --workers 2 --timeout 180
python3 tools/qualify.py --scope current --workers 2 --timeout 180
python3 - <<'PY'
import csv
for p,n in [('evidence/history-all-full.csv',99),('evidence/current-full.csv',19)]:
 rows=list(csv.DictReader(open(p)));assert len(rows)==n and all(r['status']=='PASS' for r in rows),p
PY
tools/sanitize.sh
"${CXX:-g++}" -std=c++20 -O1 -g -pthread -Iinclude -fsanitize=thread tests/ported/v14-test.cpp -o "$work/tsan"
"$work/tsan" quick
"${CXX:-g++}" -std=c++20 -O2 -pthread -Iinclude tests/checkpoint-demo.cpp -o "$work/checkpoint-demo"
python3 tools/checkpoint-store-test.py "$work/checkpoint-demo"
python3 tools/smt_check.py
sha256sum -c evidence/frozen-benchmark-source.sha256
for name in frozen symbolic inherited rss; do
 "${CXX:-g++}" -std=c++20 -O3 -march=native -pthread -I. "benchmarks/$name.cpp" -o "$work/$name"
done
"$work/frozen" dump > "$work/inputs.csv"
cmp "$work/inputs.csv" benchmarks/frozen-inputs.csv
"$work/frozen" > evidence/frozen-raw.csv
"$work/symbolic" > evidence/symbolic-raw.csv
"$work/inherited" > evidence/inherited-44.csv
python3 tools/benchmark_summary.py
python3 tools/z3_benchmark.py
python3 - "$work/rss" <<'PY'
import csv, subprocess, sys, tempfile
names=['v2.0','v2.1','v13','v14','rc1','dense','boost','mitm']
with open('benchmarks/frozen-inputs.csv') as source, open('evidence/process-rss.csv','w',newline='') as dest, tempfile.NamedTemporaryFile() as temp:
 w=csv.writer(dest);w.writerow(['case','algorithm','answer','tracked_payload_bytes','max_rss_kib'])
 for i,row in enumerate(csv.reader(source)):
  for j,name in enumerate(names):
   text=subprocess.check_output(['/usr/bin/time','-f','%M','-o',temp.name,sys.argv[1],'benchmarks/frozen-inputs.csv',str(j),str(i)],text=True).strip().split(',')
   w.writerow([row[0],name,*text,open(temp.name).read().strip()])
PY
