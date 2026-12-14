"""Repaired Clang cohorts. Run after analyze.py."""
import pandas as pd
from statistics import median
import math
def clang(name):
    return pd.read_csv(name+'.csv').query("run=='repair' and compiler=='Clang'")
s=clang('summary')
x=clang('observations').query("phase=='paired' and status=='exact'")
cells=clang('cells').dropna(subset=['ratio'])
gaps=[]
for c in cells.query("metric in ['repeat_us','mixed_us']").itertuples():
    a=x[(x.artifact==c.artifact)&(x.op==c.op)].pivot(index=['seed','rep'],columns='policy',values=c.metric)
    b=a[['aa',c.policy]]
    assert len(b)==9 and b.notna().all().all()
    assert math.isclose(median(b[c.policy]/b.aa),c.ratio,rel_tol=1e-12)
    gaps.append([c.lib,c.metric,c.family,c.op,c.policy,median((b.aa-b[c.policy])*1000)])
d=pd.DataFrame(gaps,columns=['lib','metric','family','op','selected','aa_minus_native_ns'])
d.to_csv('paired_gaps.csv',index=False)
assert len(d)==104
print(d.groupby(['lib','metric']).aa_minus_native_ns.agg(['min','median','max']))
for lib in ['cudd','sylvan']:
    t=s[s.lib==lib]
    assert len(t)==10 and (t.n==26).all() and (t.gm>1).sum()==8
    assert (t[t.metric!='rss_kib'].gm>1).sum()==7
print(s.pivot(index='metric',columns='lib',values=['gm','win','tie','loss']).to_string())
