#!/usr/bin/env python3
"""Frozen extension; separate setup-excluded and precompiled-algebra metrics."""
import csv,json,random,resource,statistics,subprocess,sys
from pathlib import Path
out=Path(sys.argv[2] if len(sys.argv)>2 else "cudd-evidence");out.mkdir(parents=True,exist_ok=True)
binary=sys.argv[1]
cases=["powers_40","powers_60","bridge_16","bridge_32","pairs_8","pairs_12","pairs_16",
       "repeated_256","random60_8","random60_10","random60_12","random60_14","dense_128","overflow"]
acases=["uniform","repeated","correlated","random60","overflow","powers_bridge"]
ops=["union","intersection","difference","minkowski"]
def limit():resource.setrlimit(resource.RLIMIT_AS,(768<<20,768<<20))
rng=random.Random(38403)
def execute(prefix,cols,tasks):
    rows=[]
    with (out/(prefix.lower()+"-raw.csv")).open("w",newline="") as f:
        writer=csv.writer(f);writer.writerow(cols)
        for rep in range(3):
            tasks=list(tasks);rng.shuffle(tasks)
            for args,ident in tasks:
                try:
                    p=subprocess.run([binary,*args],text=True,capture_output=True,timeout=45,preexec_fn=limit)
                    line=next((x for x in p.stdout.splitlines() if x.startswith(prefix+",")),None)
                    if p.returncode==0 and line:row=line.split(",")[1:]+[rep]
                    elif p.returncode==3:row=ident+["resource"]+[""]*(len(cols)-len(ident)-2)+[rep]
                    else:
                        (out/(prefix.lower()+"-failure.log")).write_text(p.stdout+p.stderr)
                        raise RuntimeError(f"unexpected exit {p.returncode}: {args}: {p.stderr}")
                except subprocess.TimeoutExpired:
                    row=ident+["timeout"]+[""]*(len(cols)-len(ident)-2)+[rep]
                if len(row)!=len(cols):raise RuntimeError("row shape")
                writer.writerow(row);f.flush();rows.append(dict(zip(cols,row)))
                print(prefix+"_TRIAL",*row,flush=True)
    sidx=cols.index("status")
    groups={}
    for r in rows:groups.setdefault(tuple(str(r[k]) for k in cols[:sidx]),[]).append(r)
    result=[]
    for key,rs in sorted(groups.items()):
        good=[r for r in rs if r["status"]=="exact"]
        rec=dict(zip(cols[:sidx],key));rec.update(exact=len(good),trials=len(rs))
        if good:
            for k in cols[sidx+1:-1]:rec[k]=statistics.median(float(r[k]) for r in good)
        result.append(rec)
    (out/(prefix.lower()+"-summary.json")).write_text(json.dumps(result,indent=2))
    print(prefix+"_SUMMARY",json.dumps(result),flush=True)
execute("WARM",["case","engine","status","first_us","rebuild_us","nodes","setup_peak_rss_kib",
                "first_peak_rss_kib","rebuild_peak_rss_kib","rep"],
        [(["warm",str(i),e],[name,e]) for i,name in enumerate(cases) for e in ("asc","cudd")])
execute("ALG",["case","engine","operation","status","compose_us","nodes","operand_peak_rss_kib",
               "compose_peak_rss_kib","cardinality","rep"],
        [(["algebra",str(i),e,str(j)],[name,e,op]) for i,name in enumerate(acases)
         for e in ("asc","cudd") for j,op in enumerate(ops)])
