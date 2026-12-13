import sys,csv,math,statistics as st,collections,json
metrics=['setup_ns','first_ns','changed_ns','count_ns','membership_ns','repeat_ns','mixed_ns','total_ns']
def gm(x):return math.exp(st.mean(math.log(v) for v in x)) if x else None
out={}
for path in sys.argv[1:]:
 rows=list(csv.DictReader(open(path))); idx={(r['family'],r['seed'],r['rep'],r['op'],r['policy']):r for r in rows if r['status']=='exact'};result={}
 for cand,base in [('r','p'),('u','p'),('u','r'),('t','p'),('v','p'),('v','t'),('v','r'),('w','p'),('w','r')]:
  for m in metrics:
   pairs=collections.defaultdict(list)
   for k,r in idx.items():
    if k[-1]!=cand:continue
    b=idx.get((*k[:-1],base));a=float(r[m]);v=float(b[m]) if b else 0
    if a>0 and v>0:pairs[(k[0],k[1],k[3])].append(v/a)
   cells={ '/'.join(k):st.median(v) for k,v in pairs.items() if len(v)==5}
   for f in ('all','0','1','2','3'):
    vals=[v for k,v in cells.items() if f=='all' or k.startswith(f+'/')]
    result[f'{cand}/{base}/{m}/{f}']={'cells':len(vals),'geomean':gm(vals),'min':min(vals,default=None),'below_0.8':sum(x<.8 for x in vals),'wins':sum(x>=1 for x in vals)}
   result[f'{cand}/{base}/{m}/per_cell']=cells
 out[path]={'counts':dict(collections.Counter(r['status'] for r in rows)),'policy_counts':{p:dict(collections.Counter(r['status'] for r in rows if r['policy']==p)) for p in set(r['policy'] for r in rows)},'results':result}
print(json.dumps(out,indent=2,sort_keys=True))
