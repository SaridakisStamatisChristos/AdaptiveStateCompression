#!/usr/bin/env python3
"""Frozen closure runner: smoke before paired final, all statuses retained."""
import csv, subprocess, sys, resource, random, json
from pathlib import Path
binary,out,stage,shard=sys.argv[1:];shard=int(shard)
assert stage in ("smoke","final") and 0<=shard<4
out=Path(out);out.mkdir(exist_ok=True,parents=True)
rng=random.Random(3840312+shard)
tasks=[]
for i in range(6):
    for p in ("carry","rel_prebuilt","fused_prebuilt"):
        tasks.append(("relation",i,0,0,"asc",p))
for seed in range(5):
    for p in ("carry_append","knowledge","managed"):
        tasks.append(("lifecycle",0,0,seed,"carry_rebuild",p))
for p in ("knowledge_big","managed_big"):
    tasks.append(("pool",0,0,0,"carry",p))
for i in range(6):
    for op in range(4):
        for seed in range(3) if i==2 else range(1):
            for p in ("asc","adaptive","sparse"):
                tasks.append(("rep",i,op,seed,"carry",p))
tasks=[x for i,x in enumerate(tasks) if i%4==shard]
def limit():resource.setrlimit(resource.RLIMIT_AS,(768<<20,768<<20))
fields=["stage","shard","pair","rep","mode","case","arg","seed","baseline","challenger","policy","status","exit","stdout","stderr"]
counts={};pair=0;bad=0
with (out/(stage+".csv")).open("w",newline="") as f:
    w=csv.DictWriter(f,fieldnames=fields);w.writeheader()
    for rep in range(1 if stage=="smoke" else 30):
        order=tasks[:];rng.shuffle(order)
        for mode,i,arg,seed,base,p in order:
            pair+=1;es=[base,p];rng.shuffle(es)
            for e in es:
                row=dict(stage=stage,shard=shard,pair=pair,rep=rep,mode=mode,case=i,arg=arg,seed=seed,baseline=base,challenger=p,policy=e)
                cmd=[binary,mode,str(i),str(arg),str(seed),e]
                try:
                    x=subprocess.run(cmd,capture_output=True,text=True,timeout=45,preexec_fn=limit)
                    prefix={"relation":"REL,","lifecycle":"LIFE,","pool":"POOL,","rep":"REP,"}[mode]
                    line=next((v for v in x.stdout.splitlines() if v.startswith(prefix)),None)
                    status="exact" if x.returncode==0 and line else "resource" if x.returncode==3 else "failure"
                    row.update(status=status,exit=x.returncode,stdout=x.stdout,stderr=x.stderr)
                except subprocess.TimeoutExpired as ex:
                    row.update(status="timeout",stdout=str(ex.stdout),stderr=str(ex.stderr))
                counts[row["status"]]=counts.get(row["status"],0)+1
                bad+=row["status"]=="failure";w.writerow(row);f.flush()
                print("CLOSURE",json.dumps(row,separators=(",",":")),flush=True)
            if bad:break
        if bad:break
(out/(stage+"-status.json")).write_text(json.dumps(counts,indent=2))
print("STATUS",json.dumps(counts),flush=True)
sys.exit(1 if bad else 0)
