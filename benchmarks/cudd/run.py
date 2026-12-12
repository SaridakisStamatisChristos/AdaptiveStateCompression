#!/usr/bin/env python3
"""Frozen, paired cold-process benchmark. No resource result is treated as no."""
import csv, json, os, random, resource, statistics, subprocess, sys
from pathlib import Path
out=Path(sys.argv[2] if len(sys.argv)>2 else "cudd-evidence")
out.mkdir(parents=True,exist_ok=True)
binary=sys.argv[1]
names=["powers_40","powers_60","bridge_16","bridge_32","pairs_8","pairs_12","pairs_16",
       "repeated_256","random60_8","random60_10","random60_12","random60_14","dense_128","overflow"]
cols=["case","engine","optimized","status","build_us","order_us","query_8192_us",
      "original_nodes","final_nodes","internal_bytes","peak_rss_kib","hits","rep"]
def limit():
    resource.setrlimit(resource.RLIMIT_AS,(768<<20,768<<20))
def run(args,seconds):
    return subprocess.run([binary,*args],text=True,capture_output=True,timeout=seconds,preexec_fn=limit)
p=run(["qualify"],600)
(out/"qualification.log").write_text(p.stdout+p.stderr)
print(p.stdout,flush=True)
if p.returncode!=0 or "QUALIFIED cases=1000" not in p.stdout:
    raise SystemExit("qualification failed")
rows=[]
rng=random.Random(38403)
with (out/"raw.csv").open("w",newline="") as f:
    writer=csv.writer(f);writer.writerow(cols)
    for rep in range(3):
        tasks=[(i,e,o) for i in range(len(names)) for e in ("asc","cudd")
               for o in ([0,1] if i in (0,2,4,5,7,8,12) else [0])]
        rng.shuffle(tasks)
        for i,e,o in tasks:
            try:
                p=run([str(i),e,str(o)],45)
                line=next((x for x in p.stdout.splitlines() if x.startswith("ROW,")),None)
                if p.returncode==0 and line:
                    row=line.split(",")[1:]+[rep]
                elif p.returncode==3:
                    row=[names[i],e,o,"resource"]+[""]*8+[rep]
                else:
                    (out/"failure.log").write_text(p.stdout+p.stderr)
                    raise RuntimeError(f"unexpected exit {p.returncode}: {i} {e} {o}: {p.stderr}")
            except subprocess.TimeoutExpired:
                row=[names[i],e,o,"timeout"]+[""]*8+[rep]
            writer.writerow(row);f.flush();rows.append(dict(zip(cols,row)))
            print("TRIAL",*row,flush=True)
groups={}
for r in rows:groups.setdefault((r["case"],r["engine"],str(r["optimized"])),[]).append(r)
summary=[]
for (case,engine,opt),rs in sorted(groups.items()):
    good=[r for r in rs if r["status"]=="exact"]
    rec=dict(case=case,engine=engine,optimized=opt,exact=len(good),trials=len(rs))
    if good:
        for k in cols[4:-1]:rec[k]=statistics.median(float(r[k]) for r in good)
    summary.append(rec)
with (out/"summary.json").open("w") as f:json.dump(summary,f,indent=2)
print("SUMMARY",json.dumps(summary),flush=True)
