#!/usr/bin/env python3
import csv, math, statistics as st, collections, random
from pathlib import Path
R=Path(__file__).resolve().parents[1];e=R/'evidence';rng=random.Random(140014)
rows=list(csv.DictReader((e/'frozen-raw.csv').open()));groups=collections.defaultdict(list)
for r in rows:groups[r['case'],r['algorithm']].append(r)
with (e/'frozen-summary.csv').open('w',newline='') as f:
 w=csv.writer(f);w.writerow(['case','algorithm','answer','median_ns','min_ns','max_ns','payload_bytes','speedup_to_rc_if_both_exact','paired_ratio_bootstrap_low','paired_ratio_bootstrap_high'])
 for (case,alg),g in groups.items():
  g=sorted(g,key=lambda r:int(r['batch']));rc=sorted(groups[case,'rc1'],key=lambda r:int(r['batch']));v=[float(r['ns_per_call']) for r in g];c=[float(r['ns_per_call']) for r in rc];ans=g[0]['answer'];ratio=lo=hi=''
  if ans!='2' and rc[0]['answer']!='2':
   ratio=st.median(v)/st.median(c);boot=[]
   for _ in range(2000):
    ix=[rng.randrange(len(v)) for j in v];boot.append(st.median(v[i] for i in ix)/st.median(c[i] for i in ix))
   boot.sort();lo=boot[49];hi=boot[1949]
  w.writerow([case,alg,ans,st.median(v),min(v),max(v),g[0]['peak_payload'],ratio,lo,hi])
with (e/'symbolic-summary.csv').open('w',newline='') as f:
 d=collections.defaultdict(list)
 for r in csv.DictReader((e/'symbolic-raw.csv').open()):d[r['workload']].append(r)
 w=csv.writer(f);w.writerow(['workload','median_v14_us','median_rc1_us','ratio','v14_owned_payload','rc1_owned_payload'])
 for k,g in d.items():
  a=st.median(float(r['v14_us']) for r in g);b=st.median(float(r['rc1_us']) for r in g);w.writerow([k,a,b,a/b,g[0]['v14_owned_payload'],g[0]['rc1_owned_payload']])
