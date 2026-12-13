#!/usr/bin/env python3
"""Paired exact observations only. No imputed refusal/timeout wins.
Geomeans of per-cell medians; cluster bootstrap over cells is descriptive,
not an independent-machine confidence interval. Tail of observed batch
latencies is not individual-call p95. All ratios >1 favor candidate.
"""
import argparse,csv,math,random,statistics as st,json,collections,pathlib
ap=argparse.ArgumentParser();ap.add_argument('local',type=pathlib.Path);ap.add_argument('native',type=pathlib.Path);ap.add_argument('out',type=pathlib.Path);args=ap.parse_args()
def read(paths):
 return [r for p in paths for r in csv.DictReader(p.open())]
def gm(xs):return math.exp(st.mean(math.log(x) for x in xs)) if xs else None
def quant(xs,p):return sorted(xs)[min(len(xs)-1,int((len(xs)-1)*p))] if xs else None
def data(rows,ids,cell,metric,cand,controls):
 d={tuple(r.get(k,'') for k in ids)+(r['policy'],):r for r in rows if r['status']=='exact'}
 by=collections.defaultdict(list);lat=collections.defaultdict(list);coverage=collections.Counter();
 def val(r):return sum(float(r[m]) for m in metric) if isinstance(metric,tuple) else float(r[metric])
 for k,r in d.items():
  if k[-1]!=cand:continue
  ck=tuple(r.get(i,'') for i in cell);cv=val(r)
  if cv<=0:continue
  lat[ck].append(cv)
  for p in controls:
   if k[:-1]+(p,) not in d:continue
   v=val(d[k[:-1]+(p,)])
   if v<=0:continue
   by[ck,p].append(v/cv);coverage[p]+=1
 cells={};fixed=collections.defaultdict(list)
 for (ck,p),vals in sorted(by.items()):
  med=st.median(vals);fixed[p].append(med)
  if ck not in cells or med<cells[ck]['ratio']:cells[ck]={'ratio':med,'control':p,'pairs':len(vals),'candidate_batch_p95':quant(lat[ck],.95)}
 vals=[x['ratio'] for x in cells.values()];rng=random.Random(104);
 boots=[gm(rng.choices(vals,k=len(vals))) for _ in range(1000)] if vals else []
 return {'cells':len(vals),'geomean':gm(vals),'median':st.median(vals) if vals else None,'min':min(vals) if vals else None,'wins':sum(x>1 for x in vals),'below_0.8':sum(x<.8 for x in vals),'bootstrap_95_cell_resample':[quant(boots,.025),quant(boots,.975)],'fixed_controls':{p:{'geomean':gm(v),'cells':len(v),'pairs':coverage[p]} for p,v in fixed.items()},'per_cell':{'/'.join(k):v for k,v in cells.items()}}
def status(rows):return dict(collections.Counter(r['status'] for r in rows))
report={};local=args.local;native=args.native
for c in ('gpp','clangpp'):
 for exp in ('cache','hot','sparse','life','q'):
  paths=list(local.glob(f'{exp}-{c}*.csv'))
  if not paths:continue
  rows=read(paths);r={'rows':len(rows),'status':status(rows),'results':{}};report[f'{exp}/{c}']=r
  if exp in ('cache','hot'):
   for reg in sorted(set(x['regime'] for x in rows)):
    sub=[x for x in rows if x['regime']==reg]
    for p in ['i','j','k','l','n']:
     if any(x['policy']==p for x in sub):r['results'][f'{reg}/{p}']=data(sub,['seed','rep','regime'],['seed'],'call_ns',p,['r102'])
  elif exp=='sparse':
   for p in ['j','o']:
    for metric in ['setup_ns','count_ns','first_ns','warm_ns']:r['results'][f'{p}/{metric}']=data(rows,['family','seed','n','rep'],['family','n'],metric,p,['r102'])
  else:
   p='q' if exp=='q' else 'r104'
   for t in sorted(set(x['task'] for x in rows)):
    sub=[x for x in rows if x['task']==t];controls=['r8','r9','adaptive','recipe','j_materialize']+(['r104'] if exp=='q' else [])
    for name,metric in [('operation','operation_us'),('total',('setup_us','operation_us'))]:r['results'][f'{t}/{name}']=data(sub,['family','seed','rep','task'],['family'],metric,p,controls)
for eng in ('cudd','sylvan'):
 for typ in ('paired','life','smoke'):
  rows=read(native.glob(f'r104-{eng}-*/{typ}.csv'));r={'rows':len(rows),'status':status(rows),'families':sorted(set(x['family'] for x in rows)),'results':{}};report[f'native/{eng}/{typ}']=r
  if typ=='smoke':continue
  hist=['r7','r8','plan','view','cache','r10','r101','r102','radix','adaptive','d','f','g','i','j'];nat=['carry','carry_direct','carry_packed','fused'] if eng=='cudd' else ['sylvan1','sylvan4','sylvan_direct','sylvan_packed']
  if typ=='paired':
   for p in ['k','l','n','p','j']:
    for m in ['setup_us','first_us','repeat_us','changed_us','count_us','membership_us','mixed_us']:
     for group,controls in [('historical',[x for x in hist if x!=p]),('native',nat)]:r['results'][f'{p}/{m}/{group}']=data(rows,['family','seed','rep','op'],['family','op'],m,p,controls)
  else:
   for t in sorted(set(x['task'] for x in rows)):
    sub=[x for x in rows if x['task']==t]
    for m,metric in [('operation','operation_us'),('total',('setup_us','operation_us'))]:
     for group,controls in [('historical',['r8','r9','adaptive','recipe','j_materialize']),('native',['carry'] if eng=='cudd' else ['sylvan1','sylvan4'])]:r['results'][f'{t}/{m}/{group}']=data(sub,['family','seed','rep','task'],['family'],metric,'r104',controls)
args.out.write_text(json.dumps(report,indent=2,sort_keys=True)+'\n')
