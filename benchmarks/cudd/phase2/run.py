#!/usr/bin/env python3
"""Phase II paired subprocess trials; smoke and final never pooled."""
import csv, json, math, random, resource, statistics as st, subprocess, sys
from pathlib import Path
binary, target, stage = sys.argv[1:]
out=Path(target);out.mkdir(parents=True,exist_ok=True)
assert stage in ("smoke","final")
reps=1 if stage=="smoke" else 30
rng=random.Random(3840312)
tasks=[]
def add(mode,i,arg,baseline,others):
    for policy in others:tasks.append((mode,i,arg,baseline,policy))
if stage=="smoke":
    for i in [0,4,5,7,8,13,18,23]:
        policies=["carry","fixed","post","auto_sift","auto_window","adaptive"]
        if i in (4,5):policies+=["interleave"]
        add("build",i,0,"asc",policies)
    for i in (0,4):
        for op in range(4):add("algebra",i,op,"asc",["carry","knowledge","managed","adaptive"])
        add("algebra",i,3,"asc",["grouped","rel_interleave","fused"])
else:
    for i in range(26):
        seeds=range(5) if 14<=i<=23 else range(1)
        for seed in seeds:
            policies=["carry","fixed","post","auto_sift","auto_window","adaptive"]
            if 4<=i<=6:policies+=["interleave"]
            add("build",i,seed,"asc",policies)
    for i in range(6):
        for op in range(4):add("algebra",i,op,"asc",["carry","knowledge","managed","adaptive"])
        add("algebra",i,3,"asc",["grouped","rel_interleave","fused"])
# Avoid opaque aggregation: each matched pair has its own baseline execution.
def limits():resource.setrlimit(resource.RLIMIT_AS,(768<<20,768<<20))
fields=["stage","pair","rep","mode","case","arg","baseline","challenger","policy","status","exit","setup_us","build_us","post_us","query_us","first_us","repeat_us","nodes","peak_live_nodes","library_bytes","reorders","reorder_ms","rss_kib","cardinality","diagnostic"]
def trial(mode,i,arg,policy):
    cmd=[binary,mode,str(i),str(arg),policy]
    try:
        p=subprocess.run(cmd,capture_output=True,text=True,timeout=45,preexec_fn=limits)
        d={"exit":p.returncode,"diagnostic":p.stderr.strip()}
        prefix="DATA," if mode=="build" else "ALG2,"
        vals=next((x[len(prefix):].split(",") for x in p.stdout.splitlines() if x.startswith(prefix)),None)
        keys=(["setup_us","build_us","post_us","query_us","nodes","peak_live_nodes","library_bytes","reorders","reorder_ms","rss_kib","cardinality"] if mode=="build" else ["setup_us","first_us","repeat_us","nodes","library_bytes","rss_kib","cardinality"])
        if p.returncode==0 and vals is not None and len(vals)==len(keys):
            d.update(zip(keys,vals));d["status"]="exact"
        elif p.returncode==3:d["status"]="resource"
        else:d.update(status="failure",diagnostic=(p.stdout+"\n"+p.stderr).strip())
        return d
    except subprocess.TimeoutExpired as e:
        return {"status":"timeout","diagnostic":str(e)}
rows=[]
with (out/"raw.csv").open("w",newline="") as f:
    writer=csv.DictWriter(f,fieldnames=fields);writer.writeheader()
    pair=0
    for rep in range(reps):
        order=tasks[:];rng.shuffle(order)
        for mode,i,arg,base,other in order:
            pair+=1
            es=[base,other];rng.shuffle(es)
            for e in es:
                row=dict(stage=stage,pair=pair,rep=rep,mode=mode,case=i,arg=arg,baseline=base,challenger=other,policy=e)
                row.update(trial(mode,i,arg,e));writer.writerow(row);f.flush();rows.append(row)
                print("TRIAL",json.dumps(row,separators=(",",":")),flush=True)
def quantile(xs,p):
    return st.quantiles(xs,n=100,method="inclusive")[int(p*100)-1] if len(xs)>1 else xs[0]
def describe(xs):
    if not xs:return None
    return dict(n=len(xs),median=st.median(xs),mean=st.mean(xs),sd=st.stdev(xs) if len(xs)>1 else None,
                iqr=quantile(xs,.75)-quantile(xs,.25),minimum=min(xs),maximum=max(xs),p05=quantile(xs,.05),p95=quantile(xs,.95))
pairs={}
for row in rows:pairs.setdefault(row["pair"],[]).append(row)
cells={}
for pp in pairs.values():
    a,b=pp
    if a["policy"]!=a["baseline"]:a,b=b,a
    key=(a["mode"],a["case"],a["arg"],a["challenger"])
    cells.setdefault(key,[]).append((a,b))
summary=[]
boot=random.Random(424242)
for key,ps in sorted(cells.items()):
    mode,i,arg,policy=key
    rec=dict(mode=mode,case=i,arg=arg,challenger=policy,pairs=len(ps),
             baseline_status={s:sum(a["status"]==s for a,b in ps) for s in ("exact","resource","timeout","failure")},
             challenger_status={s:sum(b["status"]==s for a,b in ps) for s in ("exact","resource","timeout","failure")},metrics={})
    for metric in (["setup_us","build_us","post_us","query_us","rss_kib"] if mode=="build" else ["setup_us","first_us","repeat_us","rss_kib"]):
        av=[float(a[metric]) for a,b in ps if a["status"]=="exact"]
        bv=[float(b[metric]) for a,b in ps if b["status"]=="exact"]
        rr=[math.log(float(b[metric])/float(a[metric])) for a,b in ps if a["status"]==b["status"]=="exact" and float(a[metric])>0 and float(b[metric])>0]
        ci=None
        if stage=="final" and len(rr)>=2:
            samples=sorted(math.exp(st.mean(boot.choices(rr,k=len(rr)))) for _ in range(2000))
            ci=[samples[49],samples[1949]]
        rec["metrics"][metric]=dict(baseline=describe(av),challenger=describe(bv),paired_n=len(rr),
            geometric_challenger_over_asc=math.exp(st.mean(rr)) if rr else None,conditional_ci95=ci,
            paired_log_standardized_effect=st.mean(rr)/st.stdev(rr) if len(rr)>1 and st.stdev(rr)>0 else None)
    summary.append(rec)
(out/"summary.json").write_text(json.dumps(summary,indent=2))
status={s:sum(r["status"]==s for r in rows) for s in ("exact","resource","timeout","failure")}
print("FINAL_STATUS",json.dumps(status),flush=True)
(out/"status.json").write_text(json.dumps(dict(stage=stage,trials=len(rows),**status),indent=2))
# Resource and timeout are data. Unexpected failures are smoke blockers.
sys.exit(1 if status["failure"] else 0)
