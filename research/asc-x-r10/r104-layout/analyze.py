import csv, json, statistics, math, sys
from pathlib import Path
from collections import defaultdict, Counter
root=Path(sys.argv[1]); out=Path(sys.argv[2])
new={'aj','ak','al','am','an','ao'}
meta={
'algebra':(('family','seed','op'),['setup_us','first_us','changed_us','repeat_us','mixed_us','count_us','single_count_us','membership_us']),
'direct':(('family','seed','op'),['setup_us','first_us','changed_us','repeat_us','mixed_us','count_us','single_count_us','membership_us']),
 'token':(('family','seed','op'),['setup_us','first_us','changed_us','repeat_us','mixed_us','count_us','single_count_us','membership_us']),
 'bench_hot':(('seed','regime'),['setup_ns','call_ns']), 'bench_hot_token':(('seed','regime'),['setup_ns','call_ns']),
 'bench_sparse':(('family','seed','n'),['setup_ns','count_ns','first_ns','warm_ns']), 'bench_sparse_index':(('family','seed','n'),['setup_ns','count_ns','first_ns','warm_ns']), 'bench_sparse_token':(('family','seed','n'),['setup_ns','count_ns','first_ns','warm_ns'])}
def geom(vals): return math.exp(statistics.mean(map(math.log,vals))) if vals else None
summary={}
for f in sorted(root.glob('*.csv')):
 name=f.stem.rsplit('-',1)[0]
 if name not in meta:continue
 keys,metrics=meta[name];rows=list(csv.DictReader(f.open())); groups=defaultdict(lambda:defaultdict(list)); stat=Counter(r['status'] for r in rows)
 for r in rows:
  if r['status']=='exact':groups[tuple(r[k] for k in keys)][r['policy']].append(r)
 policies=sorted({r['policy'] for r in rows}); result={'rows':len(rows),'statuses':dict(stat),'policies':{}}
 for p in sorted(new.intersection(policies)):
  result['policies'][p]={}
  for metric in metrics:
   for control in ['ai','historical','all_other']:
    ratios=[];details=[]
    for key,cell in groups.items():
     if len(cell[p])!=3:continue
     if control=='ai': choices=['ai']
     elif control=='historical':choices=[k for k in policies if k not in new and k!='ai']
     else:choices=[k for k in policies if k!=p]
     med={k:statistics.median(float(r[metric]) for r in cell[k]) for k in choices if len(cell[k])==3}
     if not med:continue
     c=min(med,key=med.get); v=statistics.median(float(r[metric]) for r in cell[p]);
     if v<=0 or med[c]<=0:continue
     ratio=med[c]/v;ratios.append(ratio);details.append({'cell':key,'control':c,'ratio':ratio,'baseline':med[c],'candidate':v})
    by={}
    for i,k in enumerate(keys):
     if k not in ('family','regime'):continue
     by[k]={x:geom([d['ratio'] for d in details if d['cell'][i]==x]) for x in sorted({d['cell'][i] for d in details})}
    result['policies'][p][metric+'/'+control]={'geomean':geom(ratios),'cells':len(ratios),'min':min(ratios) if ratios else None,'wins':sum(x>=1 for x in ratios),'below_080':sum(x<.8 for x in ratios),'groups':by,'raw':details}
 summary[f.stem]=result
out.write_text(json.dumps(summary,indent=2)+'\n')
