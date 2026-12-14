from pathlib import Path
import csv,statistics
cells=list(csv.DictReader(open('cells_s1.csv')))
S={(r['contrast'],r['metric']):r for r in csv.DictReader(open('summary_s1.csv'))}
s=Path('../paper.tex').read_text()
for cc in ['gcc','clang']:
 for p,name in zip(['carry_packed','sylvan_packed','vector','bits'],['CUDD','Sylvan','Vector','Bitmap']):
  k=cc+'/'+p
  a=S[k,'first']
  t='&'+name+'&'+a['above']+'/'+a['complete']+'&'+'&'.join(format(float(S[k,m]['GM']),'.2f' if m=='cold' else '.3f') for m in 'cold first changed repeat mixed membership'.split())
  assert t in s,t
  v=[float(r['ratio']) for r in cells if r['contrast']==k and r['metric']=='first' and r['family']!='4']
  print(k,'A-D first',statistics.geometric_mean(v))
for p in 'stride word inline concat stack view cache'.split():
 t='&'+S['gcc/'+p,'first']['complete']+'&'+'&'.join(format(float(S[c+'/'+p,m]['GM']),'.3f') for m in ['first','changed'] for c in ['gcc','clang'])
 assert t in s,t
print('15 numerical table rows match')
