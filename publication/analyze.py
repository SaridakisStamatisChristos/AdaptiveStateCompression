import csv,json,zipfile,io,itertools,statistics as st,math,random,collections
from pathlib import Path
C=collections.Counter
med=st.median
def save(p,rows):
 with open(p+'.csv','w',newline='') as f:
  w=csv.DictWriter(f,fieldnames=rows[0]);w.writeheader();w.writerows(rows)
truth={(r['family'],r['seed'],r['op']):int(r['count']) for r in csv.DictReader(open('oracle.csv')) if r['side']=='1'}
runs={49130744904:'original',49159438604:'expanded',49163434037:'repair'}
metrics=['setup_us','first_us','changed_us','repeat_us','mixed_us','count_us','single_count_us','membership_us','rss_kib','cold_us']
rows=[];cells=[];policies=[];env=[];pairs=[]
for a in json.load(open('artifacts.json')):
 if a['run'] not in runs:continue
 run=runs[a['run']];z=zipfile.ZipFile('raw/%s.zip'%a['id'])
 _,lib,f=a['name'].rsplit('-',2)
 compiler='Clang' if 'clang' in a['name'] else 'GCC'
 ctx=dict(run=run,compiler=compiler,lib=lib,artifact=a['id'])
 e=z.read('environment.txt').decode().splitlines()
 env.append(dict(**ctx,family=f,cpu=next(x.split(':',1)[1].strip() for x in e if x.startswith('Model name')),version=next(x for x in e if 'clang version' in x or 'g++ (' in x),python=e[-1]))
 for phase in ['smoke','paired']:
  obs=list(csv.DictReader(io.StringIO(z.read(phase+'.csv').decode())))
  seeds=([48601,48607,48611] if run=='original' else [69203,69209,69217]) if phase=='paired' else [48600 if run=='original' else 69200]
  ts=list(itertools.product(seeds,range(3 if phase=='paired' else 1),range(4)))
  rng=random.Random(486121);rng.shuffle(ts);keys=[]
  for s,r,o in ts:
   ps=['aa','p','r']+(['carry','carry_cache','carry_direct','carry_packed']+(['fused','unfused'] if o==3 else []) if lib=='cudd' else ['sylvan1','sylvan4','sylvan_cache','sylvan_direct','sylvan_packed'])
   rng.shuffle(ps);keys.extend((f,str(s),str(r),str(o),p) for p in ps)
  assert keys==[tuple(x[k] for k in ['family','seed','rep','op','policy']) for x in obs],a['id']
  for x in obs:
   assert None not in x
   if x['status']=='exact':
    assert int(x['count_hi'])*2**64+int(x['count_lo'])==truth[x['family'],x['seed'],x['op']],x
    x['cold_us']=float(x['setup_us'])+float(x['first_us'])
    assert all(0<float(x[k])<math.inf for k in metrics)
   else:assert x['status'] in ['resource','timeout','execution_failure']
   rows.append(dict(**ctx,phase=phase,**x))
  if phase=='smoke':continue
  for o in '0123':
   X=collections.defaultdict(dict)
   for x in obs:
    if x['op']==o:X[x['policy']][x['seed'],x['rep']]=x
   aa=X['aa'];assert len(aa)==9 and all(v['status']=='exact' for v in aa.values())
   for k in metrics:
    base=dict(**ctx,family=f,op=o,metric=k)
    ready=[]
    for p,D in X.items():
     if p in ['aa','p','r']:continue
     R=[float(D[i][k])/float(aa[i][k]) for i in aa if D[i]['status']=='exact']
     policies.append(dict(**base,policy=p,exact=len(R),ratio=med(R) if len(R)==9 else ''))
     if len(R)==9:ready.append((med(R),p))
    v,p=min(ready,default=(None,None))
    cells.append(dict(**base,eligible=len(ready),policy=p,ratio=v,aa_median=med(float(x[k]) for x in aa.values()),native_median=med(float(x[k]) for x in X[p].values()) if p else None))
    if p:
     for (s,r),x in aa.items():pairs.append(dict(**base,policy=p,seed=s,rep=r,ratio=float(X[p][s,r][k])/float(x[k])))
summary=[]
for run,cc,l,k in itertools.product(runs.values(),['GCC','Clang'],['cudd','sylvan'],metrics):
 sub=[x for x in cells if (x['run'],x['compiler'],x['lib'],x['metric'])==(run,cc,l,k)]
 if not sub:continue
 assert len(sub)==28
 v=[x['ratio'] for x in sub if x['eligible']]
 summary.append(dict(run=run,compiler=cc,lib=l,metric=k,n=len(v),win=sum(x>1 for x in v),tie=v.count(1),loss=sum(x<1 for x in v),gm=st.geometric_mean(v),minimum=min(v),median=med(v),maximum=max(v),below08=sum(x<.8 for x in v)))
for name,data in [('observations',rows),('cells',cells),('policies',policies),('environments',env),('ratios',pairs),('summary',summary)]:save(name,data)
print(C((x['run'],x['phase'],x['status']) for x in rows))
print(C((x['run'],x['phase']) for x in rows if x['policy']=='aa'))
print(C((x['family'],x['op']) for x in cells if not x['eligible']))
print(C(x['version'] for x in env),C(x['cpu'] for x in env))
for x in summary:
 print(*list(x.values())[:8],round(x['gm'],4),round(x['minimum'],3),round(x['maximum'],3),x['below08'])
