#!/usr/bin/env python3
"""Aggregate completed shards only. Conditional ratios exclude incomplete pairs, with coverage reported."""
import collections,csv,json,math,random,statistics as st,sys,zipfile
from pathlib import Path
rng=random.Random(3840312)
data=[]
for path in map(Path,sys.argv[1:]):
 with zipfile.ZipFile(path) as z:
  if "raw.csv" not in z.namelist():continue
  rows=list(csv.DictReader(z.read("raw.csv").decode().splitlines()))
  for row in rows:row["shard"]=path.stem
  data.extend(rows)
pairs=collections.defaultdict(list)
for row in data:pairs[row["shard"],row["pair"]].append(row)
cells=collections.defaultdict(list)
for pp in pairs.values():
 if len(pp)!=2:raise ValueError("unpaired raw input")
 a,b=pp
 if a["policy"]!=a["baseline"]:a,b=b,a
 cells[a["mode"],a["case"],a["arg"],a["challenger"]].append((a,b))
def value(row,metric):
 if metric=="total_build":return sum(float(row[k]) for k in ("setup_us","build_us","post_us"))
 if metric=="construction":return sum(float(row[k]) for k in ("build_us","post_us"))
 return float(row[metric])
def gm(x):return math.exp(st.mean(x))
def bootstrap(instances):
 # Resample instance clusters, then timing pairs within each selected cluster.
 if len(instances)<2:return None
 n=len(instances);samples=[]
 for _ in range(2000):
  pick=rng.choices(instances,k=n)
  samples.append(gm([st.mean(rng.choices(x,k=len(x))) for x in pick]))
 samples.sort();return [samples[49],samples[1949]]
records=[]
agg=collections.defaultdict(list)
for (mode,case,arg,policy),pp in sorted(cells.items()):
 for metric in (["construction","total_build","query_us"] if mode=="build" else ["first_us","repeat_us"]):
  x=[math.log(value(b,metric)/value(a,metric)) for a,b in pp if a["status"]==b["status"]=="exact" and value(a,metric)>0 and value(b,metric)>0]
  records.append(dict(mode=mode,case=int(case),arg=int(arg),policy=policy,metric=metric,planned=len(pp),exact_pairs=len(x),geomean=gm(x) if x else None))
  if x and policy!="grouped":agg[mode,policy,metric].append(x)
aggregates=[]
for (mode,policy,metric),xs in sorted(agg.items()):
 aggregates.append(dict(mode=mode,policy=policy,metric=metric,instances=len(xs),pairs=sum(map(len,xs)),equal_instance_geomean=gm([st.mean(x) for x in xs]),cluster_ci95=bootstrap(xs)))
# Oracle-best CUDD is descriptive: pick best median observed challenger/ASC ratio
# per workload using measured outcomes, not a deployable policy or unbiased estimate.
oracle=collections.defaultdict(list)
for row in records:
 if row["policy"] in ("carry","fixed","post","auto_sift","auto_window","interleave","rel_interleave","fused") and row["geomean"] is not None:
  oracle[row["mode"],row["case"],row["arg"],row["metric"]].append(row)
best=[min(xs,key=lambda r:r["geomean"]) for xs in oracle.values()]
print(json.dumps(dict(trials=len(data),status=dict(collections.Counter(r["status"] for r in data)),cells=records,aggregates=aggregates,oracle_best=best),indent=2))
