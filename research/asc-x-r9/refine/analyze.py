import csv,math,random,statistics,json,sys,collections
rows=list(csv.DictReader(open(sys.argv[1]))); groups=collections.defaultdict(dict); status=collections.Counter(); rng=random.Random(905)
for r in rows:
 status[r['policy']+'/'+r['status']]+=1;groups[tuple(r[k] for k in ('family','op','seed','rep'))][r['policy']]=r
cells=sorted({k[:2] for k in groups});pols=sorted({r['policy'] for r in rows});results=[]
def metric(r,m): return sum(float(r[k]) for k in ('setup_us','first_us','count_us')) if m=='cold' else float(r[m+'_us'])
for fam,op in cells:
 for candidate in ('r8','plan','cache','graph','view'):
  for baseline in pols:
   if baseline==candidate:continue
   for m in ('cold','first','repeat','changed','membership'):
    by=collections.defaultdict(list)
    for (f,o,s,_),pair in groups.items():
     if (f,o)!=(fam,op) or candidate not in pair or baseline not in pair:continue
     a,b=pair[candidate],pair[baseline]
     if a['status']!=b['status'] or a['status']!='exact':continue
     x,y=metric(a,m),metric(b,m)
     if x>0 and y>0:by[s].append(math.log(y/x))
    if not by:continue
    vals=[v for vs in by.values() for v in vs]; clusters=[statistics.mean(vs) for vs in by.values()]; boot=sorted(math.exp(statistics.mean(rng.choices(clusters,k=len(clusters)))) for _ in range(500))
    results.append(dict(family=int(fam),op=int(op),candidate=candidate,baseline=baseline,metric=m,pairs=len(vals),seeds=len(by),ratio=math.exp(statistics.mean(vals)),ci95=[boot[12],boot[487]],wins=sum(v>0 for v in vals)))
print(json.dumps(dict(status=status,comparisons=results,warning='Conditional paired ratios; 3 seed clusters only; 500 bootstrap replicates, no population claim.'),indent=2))
