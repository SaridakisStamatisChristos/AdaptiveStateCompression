import sys,csv,math,statistics as st,collections,json
METRICS=('setup_us','first_us','changed_us','count_us','single_count_us','membership_us','repeat_us','mixed_us')
def gm(x):return math.exp(st.mean(math.log(v) for v in x)) if x else None
def summarize(rows,candidate,controls,metric):
 index={(r['family'],r['seed'],r['rep'],r['op'],r['policy']):r for r in rows if r['status']=='exact'}
 by=collections.defaultdict(list)
 for k,r in index.items():
  if k[-1]!=candidate:continue
  for policy in controls:
   v=index.get((*k[:-1],policy));a=float(r[metric]);b=float(v[metric]) if v else 0
   if a>0 and b>0:by[(k[0],k[3],policy)].append(b/a)
 cells={}
 for (f,o,p),vals in by.items():
  if len(vals)!=len({(r['seed'],r['rep']) for r in rows if r['family']==f and r['op']==o}):continue
  k=f'{f}/{o}';v=st.median(vals)
  if k not in cells or v<cells[k]['ratio']:cells[k]={'ratio':v,'control':p,'pairs':len(vals)}
 vals=[v['ratio'] for v in cells.values()]
 return {'cells':len(vals),'geomean':gm(vals),'min':min(vals,default=None),'wins':sum(x>=1 for x in vals),'below_0.8':sum(x<.8 for x in vals),'per_cell':cells}
output={}
for path in sys.argv[1:]:
 rows=list(csv.DictReader(open(path)));candidates=[x for x in ('r','s','t') if any(r['policy']==x for r in rows)];controls=['p','n','r102','radix','r8','view'];result={}
 for c in candidates:
  for m in METRICS:
   result[c+'/'+m+'/p']=summarize(rows,c,['p'],m);result[c+'/'+m+'/envelope']=summarize(rows,c,controls,m)
 output[path]={'counts':dict(collections.Counter(r['status'] for r in rows)),'policy_counts':{p:dict(collections.Counter(r['status'] for r in rows if r['policy']==p)) for p in set(r['policy'] for r in rows)},'results':result}
print(json.dumps(output,indent=2,sort_keys=True))
