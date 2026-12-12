import csv,math,random,statistics,json,sys,collections
rows=list(csv.DictReader(open(sys.argv[1]))); groups=collections.defaultdict(dict);status=collections.Counter();rng=random.Random(905)
for r in rows:status[r['policy']+'/'+r['status']]+=1;groups[tuple(r[k] for k in ('family','task','seed','rep'))][r['policy']]=r
cells=sorted({k[:2] for k in groups});pols=sorted({r['policy'] for r in rows});results=[]
for fam,task in cells:
 for baseline in pols:
  if baseline=='adaptive':continue
  for m in ['cold','op']:
   by=collections.defaultdict(list)
   for (f,o,s,_),pair in groups.items():
    if (f,o)!=(fam,task) or 'adaptive' not in pair or baseline not in pair:continue
    a,b=pair['adaptive'],pair[baseline]
    if a['status']!=b['status'] or a['status']!='exact':continue
    def v(r):return float(r['op_us'])+(float(r['setup_us']) if m=='cold' else 0)
    if v(a)>0 and v(b)>0:by[s].append(math.log(v(b)/v(a)))
   if not by:continue
   vals=[v for vs in by.values() for v in vs];clusters=[statistics.mean(vs) for vs in by.values()];boot=sorted(math.exp(statistics.mean(rng.choices(clusters,k=len(clusters)))) for _ in range(500));results.append(dict(family=int(fam),task=int(task),baseline=baseline,metric=m,pairs=len(vals),ratio=math.exp(statistics.mean(vals)),ci95=[boot[12],boot[487]],wins=sum(v>0 for v in vals)))
print(json.dumps(dict(status=status,comparisons=results,warning='Conditional paired estimates; three seed clusters; explicit refusals retained.'),indent=2))
