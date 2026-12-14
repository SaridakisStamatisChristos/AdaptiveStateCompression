import pandas as pd,numpy as np,zipfile,json
from io import BytesIO
from statistics import geometric_mean
frames=[]
for a in json.load(open('artifacts.json')):
 z=zipfile.ZipFile('raw/%s.zip'%a['id'])
 if 'paired.csv' not in z.namelist():continue
 t=pd.read_csv(BytesIO(z.read('paired.csv')),dtype={'count_lo':str})
 t['artifact']=a['id']
 frames.append(t)
x=pd.concat(frames,ignore_index=True)
assert len(x)==19530
x=x[x.status=='exact'].copy()
assert len(x)==18489
x['cold_us']=x.setup_us+x.first_us
key=['artifact','family','seed','rep','op']
metrics=[k for k in x if k.endswith('_us')]+['rss_kib']
assert not x.duplicated(key+['policy']).any()
aa=x[x.policy=='aa'].set_index(key)[metrics]
assert len(aa)==2520
n=x[~x.policy.isin(['aa','p','r'])].set_index(key)
r=n[metrics].div(aa.reindex(n.index).to_numpy())
r['policy']=n.policy
p=r.reset_index().groupby(['artifact','op','policy'])[metrics]
q=p.median().where(p.count().eq(9))
best=q.groupby(level=[0,1]).min().stack().sort_index()
c=pd.read_csv('cells.csv')
m=c.dropna(subset=['ratio']).set_index(['artifact','op','metric']).ratio.sort_index()
assert len(m)==2600 and m.index.equals(best.index) and np.allclose(m,best,rtol=1e-12,atol=0)
grp=['run','compiler','lib','metric']
s=pd.read_csv('summary.csv').set_index(grp).sort_index()
assert np.allclose(c.groupby(grp).ratio.apply(lambda a:np.exp(np.log(a).mean())),s.gm,rtol=1e-12,atol=0)
print('All 2600 available envelopes and 100 geometric means reproduced')
p=q.reset_index().merge(c[['artifact','run','compiler','lib']].drop_duplicates())
p=p[p.policy.str.endswith('packed')].groupby(grp[:3])[['repeat_us','mixed_us']].agg(lambda a:geometric_mean(a.dropna()))
p.to_csv('packed.csv')
print(p)
print(c.query("run=='repair' and metric in ['repeat_us','mixed_us'] and ratio>0").groupby(grp[1:])[['aa_median','native_median']].median()*1000)
