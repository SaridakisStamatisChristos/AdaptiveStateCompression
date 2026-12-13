import csv,sys,collections,statistics,math,json
rows=list(csv.DictReader(open(sys.argv[1])))
pairs=collections.defaultdict(dict)
for r in rows:
 k=tuple(r[i] for i in ('family','op','seed','rep'))
 if r['policy'] in pairs[k]: raise ValueError('duplicate observation')
 pairs[k][r['policy']]=r
metrics=['setup_us','first_us','repeat_us','changed_us','count_us','membership_us','mixed_us','cold_us']
def val(r,m): return float(r['setup_us'])+float(r['first_us']) if m=='cold_us' else float(r[m])
out={'status':dict(collections.Counter(r['status'] for r in rows)),'policy_status':{},'comparisons':[]}
for p in sorted({r['policy'] for r in rows}):
 out['policy_status'][p]=dict(collections.Counter(r['status'] for r in rows if r['policy']==p))
 for q in ('i','g','f','d','r102'):
  if p==q:continue
  for m in metrics:
   cells=collections.defaultdict(list)
   for k,v in pairs.items():
    if p in v and q in v and v[p]['status']==v[q]['status']=='exact':
     a,b=val(v[p],m),val(v[q],m)
     if a>0 and b>0:cells[k[:2]].append(a/b)
   for (f,o),v in sorted(cells.items()):
    out['comparisons'].append({'baseline':p,'candidate':q,'metric':m,'family':f,'op':o,'pairs':len(v),'geomean':math.exp(statistics.mean(map(math.log,v))),'median':statistics.median(v),'min':min(v),'max':max(v)})
print(json.dumps(out,indent=2))
