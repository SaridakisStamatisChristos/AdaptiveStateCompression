import csv,itertools,collections,statistics,math
from statistics import median,geometric_mean as gm
rows=list(csv.DictReader(open('raw.csv')))
def index(r):return tuple(r[k] for k in ('family','op','seed','rep','compiler','policy'))
data={index(r):r for r in rows}
assert len(data)==len(rows)==5976
print(collections.Counter((r['policy'],r['status']) for r in rows if r['status']!='exact'))
print(collections.Counter(r['compiler'] for r in rows[::2]))
metrics='setup first cold changed repeat mixed count membership rss single'.split()
def val(r,m):
 return float(r['setup'])+float(r['first']) if m=='cold' else float(r[m])
group=collections.defaultdict(list)
for (f,o,s,r,c,p),a in data.items():
 if p=='aa':
  if c=='gcc':continue
  label='clang/gcc';b=data[f,o,s,r,'gcc','aa']
 else:
  label=c+'/'+p;b=data[f,o,s,r,c,'aa' if p in ['bits','vector','carry_packed','sylvan_packed','sham'] else 'sham']
 for m in metrics:
  v=group[label,m,f,o]
  if b['status']==a['status']=='exact':
   assert (a['hi'],a['lo'])==(b['hi'],b['lo'])
   v.append((s,val(a,m),val(b,m)))
agg=collections.defaultdict(list)
seeds=sorted(set(r['seed'] for r in rows))
with open('cells_s1.csv','w') as h:
 w=csv.writer(h,lineterminator='\n');w.writerow(['contrast','metric','family','op','pairs','median_num','median_den','ratio']+['omit'+s for s in seeds])
 for (label,m,f,o),v in sorted(group.items()):
  a=agg[label,m];rat=[]
  if len(v)==18:
   rat=[median(x/y for s,x,y in v if s!=j) for j in [None]+seeds]
   a.append(rat)
  w.writerow([label,m,f,o,len(v)]+([median(t) for t in list(zip(*v))[1:]]+rat if rat else ['']*(3+len(seeds))))
with open('summary_s1.csv','w') as h:
 w=csv.writer(h,lineterminator='\n');w.writerow('contrast metric complete above equal below GM omit_min omit_max'.split())
 for (label,m),v in sorted(agg.items()):
  z=list(zip(*v))
  if not z:w.writerow([label,m,0,0,0,0,'','','']);continue
  t=[gm(a) for a in z[1:]]
  w.writerow([label,m,len(v),sum(x>1 for x in z[0]),z[0].count(1),sum(x<1 for x in z[0]),gm(z[0]),min(t),max(t)])
