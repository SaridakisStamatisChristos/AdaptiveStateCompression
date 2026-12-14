import pandas as pd
x=pd.read_csv('pilot.csv')
keys=['family','seed','rep','op']
assert len(x)==3840 and not x.duplicated(keys+['policy']).any()
print(x.groupby(['policy','status']).size())
assert (x.status=='exact').all()
values=[k for k in x if k.endswith('_ns')]
def select(p):return x[x.policy==p].set_index(keys)[values].sort_index()
a=select('aa')
out=[]
for p in ['p','r','z']:
 y=select(p)
 assert y.index.equals(a.index) and (y>0).all().all() and (a>0).all().all()
 for (f,o),v in (y/a).groupby(level=['family','op']):
  assert len(v)==40
  for k in values:
   out.append([p,f,o,k,len(v),v[k].median(),v[k].min(),v[k].max(),int((v[k]>1).sum()),a.loc[(f,slice(None),slice(None),o),k].median(),y.loc[(f,slice(None),slice(None),o),k].median()])
res=pd.DataFrame(out,columns=['control','family','op','metric','pairs','median_ratio','minimum','maximum','aa_wins','aa_ns','control_ns'])
res.to_csv('comparison.csv',index=False)
print(res.query('control=="z" and family==5 and metric in ["first_ns","changed_ns","total_ns"]').to_string(index=False))
