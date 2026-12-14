"""Recount independently using mask expansion, decimal ratios and sorted ranks."""
import csv,itertools,collections,decimal
D=decimal.Decimal
def read(p):return list(csv.DictReader(open(p+'.csv')))
rows=read('raw'); trace=read('trace')
assert len(rows)==5976 and len(trace)==120
expected={}
def sums(x):
 return {sum(a for a,b in zip(x,bits) if b) for bits in itertools.product((0,1),repeat=len(x))}
for t in trace:
 f,s,o=map(int,[t['family'],t['seed'],t['op']])
 a,b,c=[list(map(int,t[j].split())) for j in ('left','right','other')]
 for i,right in enumerate([b,c]):
  if f!=4:
   x,y=sums(a),sums(right)
   u=len([x|y,x&y,x-y][o]) if o<3 else len({p+q for p in x for q in y})
  else:
   n=10+s%2;assert sorted(a)==sorted([16**j for j in range(n)]*2)
   assert sorted(right)==[(i+3)*16**j for j in range(n)]
   A={0,1,2};B={0,i+3}
   u=[len(A)**n+len(B)**n-len(A&B)**n,len(A&B)**n,len(A)**n-len(A&B)**n,len({p+q for p in A for q in B})**n][o]
  assert u==int(t[['first','changed'][i]])
  if not i:expected[f,s,o]=u
assert len(expected)==120
for f in range(5):print('route counts',f,[sum(int(t[k]) for t in trace if int(t['family'])==f) for k in list(trace[0])[8:]])
d={}
for i,t in enumerate(rows):
 f,s,r,o=map(int,[t[k] for k in ('family','seed','rep','op')])
 key=(f,o,s,r,t['compiler'],t['policy'])
 assert key not in d
 d[key]=t
 if t['status']=='exact':assert int(t['hi'])==0 and int(t['lo'])==expected[f,s,o]
 if i%2:assert rows[i-1]['compiler']!=t['compiler'] and all(rows[i-1][k]==t[k] for k in list(t)[:5])
print(collections.Counter(t['status'] for t in rows))
def val(t,m):return D(t[m]) if m!='cold' else D(t['setup'])+D(t['first'])
def near(a,b):assert abs(D(a)/b-1)<D('1e-10')
g=collections.defaultdict(list)
cells=read('cells_s1')
for t in cells:
 c,p=t['contrast'].split('/');m=t['metric'];f,o=int(t['family']),int(t['op'])
 v=[]
 for s,r in itertools.product(range(827401,827407),range(3)):
  a,b=(d[f,o,s,r,c,'aa'],d[f,o,s,r,p,'aa']) if p=='gcc' else (d[f,o,s,r,c,p],d[f,o,s,r,c,'sham' if p in 'inline stride word cache stack concat view'.split() else 'aa'])
  if a['status']==b['status']=='exact':v.append((val(a,m)/val(b,m),s))
 assert len(v)==int(t['pairs'])
 if len(v)<18:assert not t['ratio'];continue
 estimates=[]
 for seed in [0,*range(827401,827407)]:
  w=sorted(x for x,j in v if j!=seed)
  k=len(w)//2
  z=(w[k]+w[(len(w)-1)//2])/2
  near(t['omit'+str(seed) if seed else 'ratio'],z);estimates.append(z)
 g[t['contrast'],m].append(estimates)
for t in read('summary_s1'):
 v=g[t['contrast'],t['metric']]
 assert len(v)==int(t['complete'])
 if v:
  import math
  z=[math.prod(a)**(D(1)/len(a)) for a in zip(*v)]
  near(t['GM'],z[0]);near(t['omit_min'],min(z[1:]));near(t['omit_max'],max(z[1:]))
  assert int(t['above'])==sum(a[0]>1 for a in v)
print('checked',len(cells),'cell metrics',len(g),'summaries')
for f,o,s,r,c in itertools.product(range(5),range(4),range(827401,827407),range(3),['gcc','clang']):
 policies={'bits','vector','carry_packed','sylvan_packed','aa','sham'}
 if f==4:policies.add('view')
 else:
  policies.add('inline')
  if o==3:policies.update(['concat','stack'])
  else:
   policies.add('cache')
   if f<2:policies.add(['stride','word'][f])
 for p in policies:
  status='resource' if f==4 and (p=='bits' or (p=='vector' and o==3)) else 'exact'
  assert d[f,o,s,r,c,p]['status']==status
assert len(cells)==3120 and len(g)==250
print('Full schedule and status partition verified')
