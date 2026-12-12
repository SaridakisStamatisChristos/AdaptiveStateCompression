import csv,math,random,statistics,json,pathlib,sys
p=pathlib.Path(sys.argv[1]); rows=list(csv.DictReader(p.open())); groups={};status={}
for r in rows:
 key=(r['policy'],r['status']);status['/'.join(key)]=status.get('/'.join(key),0)+1
 groups.setdefault((r['family'],r['seed'],r['rep']),{})[r['policy']]=r
families=sorted({x[0] for x in groups});pols=sorted({r['policy'] for r in rows if r['policy']!='fast_auto'});rng=random.Random(31007);summary=[]
def metric(r,m):
 return sum(float(r[k]) for k in ('setup_us','build_us','post_us','count_us')) if m=='cold' else float(r[m+'_query_us'])
for f in families:
 for pol in pols:
  for m in ['cold','first','warm']:
   seeds={}
   for (fam,seed,rep),pair in groups.items():
    if fam!=f or pol not in pair or 'fast_auto' not in pair:continue
    a,b=pair[pol],pair['fast_auto']
    if a['status']!='exact' or b['status']!='exact':continue
    x,y=metric(a,m),metric(b,m)
    if x<=0 or y<=0:continue
    seeds.setdefault(seed,[]).append(math.log(x/y))
   if not seeds:continue
   logs=[v for x in seeds.values() for v in x]; clusters=[statistics.mean(x) for x in seeds.values()];reps=sorted(math.exp(statistics.mean(rng.choices(clusters,k=len(clusters)))) for _ in range(10000))
   summary.append(dict(family=int(f),baseline=pol,metric=m,pairs=len(logs),seeds=len(seeds),geomean=math.exp(statistics.mean(logs)),ci95=[reps[249],reps[9749]],wins=sum(x>0 for x in logs)))
print(json.dumps(dict(status=status,paired=summary,warning='CI resamples only 3 seed clusters; conditional exploratory inference. All refusals retained in raw data.'),indent=2))
