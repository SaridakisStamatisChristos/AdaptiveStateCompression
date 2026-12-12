#!/usr/bin/env python3
"""Frozen terminal gate runner; one subprocess per observation."""
import csv, subprocess, sys, resource, random, json
from pathlib import Path
binary,reference,out,shard=sys.argv[1:];shard=int(shard)
out=Path(out);out.mkdir(exist_ok=True,parents=True)
rng=random.Random(3840312+shard)
fields=["stage","shard","pair","rep","mode","case","arg","policy","baseline","challenger","memory_mib","node_cap","fuel","status","exit","stdout","stderr"]
counts={};pair=0;bad=0
def run(writer,stage,mode,i,arg,policy,base="",challenger="",rep=0,lim=None,exe=binary):
    global bad
    timeout,process={"order":(45,768<<20),"limits":(90,2<<30),"boundary":(45,768<<20),"big":(120,3<<30),"split":(120,3<<30)}[mode]
    def limit():resource.setrlimit(resource.RLIMIT_AS,(process,process))
    row=dict(stage=stage,shard=shard,pair=pair,rep=rep,mode=mode,case=i,arg=arg,policy=policy,baseline=base,challenger=challenger)
    cmd=[exe,mode,str(i),str(arg),policy] if mode!="boundary" else [exe,"boundary"]
    if lim:
        row.update(zip(("memory_mib","node_cap","fuel"),lim));cmd+=list(map(str,lim))
    try:
        p=subprocess.run(cmd,capture_output=True,text=True,timeout=timeout,preexec_fn=limit)
        prefix={"order":"ORDER,","big":"BIG,","split":"SPLIT,","limits":"LIMIT,","boundary":"BOUNDARY,"}[mode]
        payload=next((x for x in p.stdout.splitlines() if x.startswith(prefix)),None)
        status="exact" if p.returncode==0 and payload else "resource" if p.returncode==3 else "failure"
        row.update(status=status,exit=p.returncode,stdout=p.stdout,stderr=p.stderr)
    except subprocess.TimeoutExpired as e:
        row.update(status="timeout",stdout=str(e.stdout),stderr=str(e.stderr))
    counts[stage+":"+row["status"]]=counts.get(stage+":"+row["status"],0)+1
    bad+=row["status"]=="failure";writer.writerow(row);f.flush()
    print("TERMINAL",json.dumps(row,separators=(",",":")),flush=True)
    return row
with (out/"terminal.csv").open("w",newline="") as f:
    w=csv.DictWriter(f,fieldnames=fields);w.writeheader()
    if shard<6:
        cases=(0,2,4,5,7,8,10,13,14,16,18,20)[2*shard:2*shard+2]
        tasks=[(i,p) for i in cases for p in (["ordered","carry","fixed","post","auto_sift","auto_window"]+(["interleave"] if i in (4,5) else []))]
        # Diagnostic vs baseline check on both fixed and ordered source graph fingerprint.
        for i in cases:
            for p in ("asc","ordered"):
                a=run(w,"instrument-check","order",i,0,p)
                z=run(w,"reference-check","order",i,0,p,exe=reference)
                if a["status"]!=z["status"]:bad+=1
                elif a["status"]=="exact":
                    x=next(v for v in a["stdout"].splitlines() if v.startswith("ORDER,")).split(",")
                    y=next(v for v in z["stdout"].splitlines() if v.startswith("ORDER,")).split(",")
                    if (x[5:7],x[-2:])!=(y[5:7],y[-2:]):bad+=1
        for rep in range(30):
            ts=tasks[:];rng.shuffle(ts)
            for i,p in ts:
                pair+=1;es=["asc",p];rng.shuffle(es)
                for e in es:run(w,"paired","order",i,rep,e,"asc",p,rep)
                if bad:break
            if bad:break
    elif shard<9:
        seed=shard-6
        for mode,op in [("big",i) for i in range(5)]+[("split",0)]:
            pair+=1;es=["asc","carry"];rng.shuffle(es)
            for e in es:run(w,"large",mode,seed,op,e,"asc","carry")
            if bad:break
    elif shard<15:
        k=shard-9;n=17+k//3;seed=k%3
        limits=sorted(set([(m,1<<24,10**9) for m in (64,128,256,512,1024)]+[(1024,nc,10**9) for nc in (1<<18,1<<20,1<<22,1<<24)]+[(1024,1<<24,fuel) for fuel in (10**5,10**6,10**7,10**8,10**9)]))
        for lim in limits:
            pair+=1;es=["asc","carry"];rng.shuffle(es)
            for e in es:run(w,"sweep","limits",n,seed,e,"asc","carry",lim=lim)
            if bad:break
    elif shard==15:
        run(w,"contract","boundary",0,0,"asc")
    else:raise ValueError("shard")
(out/"status.json").write_text(json.dumps({"counts":counts,"unexpected":bad},indent=2))
sys.exit(1 if bad else 0)
