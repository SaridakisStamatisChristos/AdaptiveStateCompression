#!/usr/bin/env python3
"""Verify terminal raw coverage from the durable repository JSONL records."""
import collections, json, pathlib, sys
root=pathlib.Path(sys.argv[1] if len(sys.argv)>1 else "evidence/cudd-phase2")
cases=(0,2,4,5,7,8,10,13,14,16,18,20)
policies=("ordered","carry","fixed","post","auto_sift","auto_window")
rows=[];vectors={}
for shard in range(16):
    p=root/f"terminal-{shard}.jsonl"
    a=[json.loads(line) for line in p.read_text().splitlines() if line.strip()]
    assert all(int(x["shard"])==shard for x in a),p
    rows.extend(a)
    for x in a:
        assert x["status"] in ("exact","resource","timeout"),x
        if x["status"]=="exact":assert x["exit"]==0 and x["stdout"],x
        if x["status"]=="resource":assert x["exit"]==3,x
        for line in x.get("stdout","").splitlines():
            if line.startswith("WEIGHTS,"):
                k=(int(x["case"]),int(x["arg"])) if x["mode"]=="limits" else (18,int(x["case"]))
                v=tuple(map(int,line.split(",")[1:]))
                assert k not in vectors or vectors[k]==v,(k,v)
                vectors[k]=v
    groups=collections.defaultdict(list)
    for x in a:
        if x["stage"] in ("paired","large","sweep"):groups[x["pair"]].append(x)
    for pair,g in groups.items():
        assert len(g)==2 and {x["policy"] for x in g}=={g[0]["baseline"],g[0]["challenger"]},(shard,pair,g)
        for k in ("mode","case","arg","rep","memory_mib","node_cap","fuel"):
            assert g[0].get(k)==g[1].get(k),(shard,pair,k)
    if shard<6:
        cs=cases[2*shard:2*shard+2]
        want={(i,rep,p) for i in cs for rep in range(30) for p in policies+(("interleave",) if i in (4,5) else ())}
        have=[(x["case"],x["rep"],x["challenger"]) for x in a if x["stage"]=="paired" and x["policy"]=="asc"]
        assert set(have)==want and len(have)==len(want)
        for i in cs:
            for pol in ("asc","ordered"):
                g=[x for x in a if x["stage"] in ("instrument-check","reference-check") and x["case"]==i and x["policy"]==pol]
                assert len(g)==2 and all(x["status"]=="exact" for x in g),g
                fields=[next(l for l in x["stdout"].splitlines() if l.startswith("ORDER,")).split(",") for x in g]
                assert (fields[0][5:7],fields[0][-2:])==(fields[1][5:7],fields[1][-2:]),g
    elif shard<9:
        expected={("big",i) for i in range(5)}|{("split",0)}
        have=[(x["mode"],x["arg"]) for x in a if x["policy"]=="asc"]
        assert set(have)==expected and len(have)==len(expected)
        assert all(x["case"]==shard-6 and x["status"]=="exact" for x in a)
    elif shard<15:
        want={(m,1<<24,10**9) for m in (64,128,256,512,1024)}|{(1024,n,10**9) for n in (1<<18,1<<20,1<<22,1<<24)}|{(1024,1<<24,f) for f in (10**5,10**6,10**7,10**8,10**9)}
        have=[(x["memory_mib"],x["node_cap"],x["fuel"]) for x in a if x["policy"]=="asc"]
        assert set(have)==want and len(have)==len(want)
        assert all(x["case"]==17+(shard-9)//3 and x["arg"]==(shard-9)%3 for x in a)
    else:
        assert len(a)==1 and a[0]["stage"]=="contract" and a[0]["status"]=="exact" and "BOUNDARY,109" in a[0]["stdout"]
assert len(rows)==4669,len(rows)
assert len(vectors)==6
for seed in range(3):assert vectors[17,seed]==vectors[18,seed][:-1]
print(json.dumps({"coverage":"COMPLETE","trials":len(rows),"counts":dict(collections.Counter(x["status"] for x in rows)),"stage_counts":dict(collections.Counter(x["stage"]+":"+x["status"] for x in rows)),"independent_input_vectors":{f"{n}:{s}":v for (n,s),v in sorted(vectors.items())},"fingerprints_verified":24},indent=2))
