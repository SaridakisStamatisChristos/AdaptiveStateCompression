#!/usr/bin/env python3
import csv, math, statistics as st, collections, json, sys
from pathlib import Path

def gm(vals):
    return math.exp(st.mean(math.log(v) for v in vals)) if vals else None

def summarize(rows, candidate, controls, metric, grouping, reps):
    idx = {(r['family'],r['seed'],r['rep'],r['op'],r['policy']):r for r in rows if r['status']=='exact'}
    groups = collections.defaultdict(list)
    expected = collections.defaultdict(set)
    for r in rows:
        k=(r['family'],r['seed'],r['op']) if grouping=='seed' else (r['family'],r['op'])
        expected[k].add((r['seed'],r['rep']))
    for k,r in idx.items():
        if k[-1]!=candidate: continue
        for control in controls:
            base=idx.get((*k[:-1],control))
            if not base: continue
            a,b=float(r[metric]),float(base[metric])
            if a<=0 or b<=0: continue
            group=(k[0],k[1],k[3]) if grouping=='seed' else (k[0],k[3])
            groups[(*group,control)].append(b/a)
    cells={}
    for k,values in groups.items():
        group,control=k[:-1],k[-1]
        if len(values)!=len(expected[group]) or len(values)<reps: continue
        ratio=st.median(values)
        key='/'.join(group)
        if key not in cells or cells[key]['ratio']>ratio:
            cells[key]={'ratio':ratio,'control':control,'pairs':len(values)}
    result={'per_cell':cells}
    for f in ['all',*sorted({r['family'] for r in rows})]:
        vals=[v['ratio'] for k,v in cells.items() if f=='all' or k.startswith(f+'/')]
        result[f]={'cells':len(vals),'geomean':gm(vals),'min':min(vals,default=None),'below_0.8':sum(x<.8 for x in vals),'wins':sum(x>=1 for x in vals)}
    return result

def analyze(path):
    rows=list(csv.DictReader(open(path)))
    broad=Path(path).name.startswith('broad-')
    if broad:
        metrics=('setup_us','first_us','changed_us','count_us','single_count_us','membership_us','repeat_us','mixed_us')
        comparisons={'aa/p':('aa',['p']),'aa/r':('aa',['r']),'aa/envelope':('aa',sorted({r['policy'] for r in rows}-{'aa'}))}
    elif Path(path).name.startswith('stride-'):
        metrics=('setup_ns','first_ns','changed_ns','count_ns','membership_ns','repeat_ns','mixed_ns','total_ns')
        comparisons={'aa/'+b:('aa',[b]) for b in ('p','r','z')}
    else:
        metrics=('setup_ns','first_ns','changed_ns','count_ns','membership_ns','repeat_ns','mixed_ns','total_ns')
        comparisons={c+'/'+b:(c,[b]) for c,b in [('x','v'),('y','r'),('z','p'),('z','r')]}
    return {'statuses':dict(collections.Counter(r['status'] for r in rows)),
            'policy_statuses':{p:dict(collections.Counter(r['status'] for r in rows if r['policy']==p)) for p in sorted({r['policy'] for r in rows})},
            'results':{k+'/'+m:summarize(rows,c,b,m,'family' if broad else 'seed',9 if broad else 5) for k,(c,b) in comparisons.items() for m in metrics}}
if __name__=='__main__':
    print(json.dumps({Path(p).name:analyze(p) for p in sys.argv[1:]},indent=2,sort_keys=True))
