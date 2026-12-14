import matplotlib as mpl
mpl.use('Agg')
import matplotlib.pyplot as plt
import pandas as pd,numpy as np
from matplotlib.patches import FancyBboxPatch
from statistics import geometric_mean
mpl.rcParams.update({'pdf.fonttype':42,'font.size':9,'savefig.bbox':'tight'})
navy='#143452';teal='#00756b';orange='#ae4922'
def save(name):
 plt.savefig(name+'.pdf',metadata={'CreationDate':None,'ModDate':None});plt.close()
x=pd.read_csv('cells.csv')
g,axes=plt.subplots(1,2,figsize=(7.1,3.8),sharey=True)
for ax,k,title in zip(axes,['repeat_us','mixed_us'],['Repeated pair','Two warmed pairs']):
 ax.set_title(title,loc='left',color=navy,fontweight='bold')
 ax.axvline(1,color=navy,ls='--',lw=.9)
 labels=[]
 for j,(run,cc,l), in enumerate(x[['run','compiler','lib']].drop_duplicates().sort_values(['run','compiler','lib'],key=lambda t:t.map({'original':0,'expanded':1,'repair':2,'GCC':0,'Clang':1,'cudd':0,'sylvan':1})).itertuples(index=False,name=None)):
  v=x[(x.compiler==cc)&(x.run==run)&(x.lib==l)&(x.metric==k)].ratio.dropna().sort_values()
  labels.append(dict(original='O',expanded='E',repair='R')[run]+'   '+cc+' / '+dict(cudd='CUDD',sylvan='Sylvan')[l])
  ax.scatter(v,9-j+np.linspace(-.19,.19,len(v)),s=8,c=[teal if a>1 else orange for a in v],alpha=.57,lw=0)
  ax.scatter(geometric_mean(v),9-j,s=22,c=navy,marker='D',edgecolor='white',linewidth=.45)
 ax.set_yticks(range(9,-1,-1),labels)
 ax.set_xscale('log',base=2);ax.set_xlim(.31,9);ax.set_xticks([.4,.7,1,2,4,8],['0.4','0.7','1','2','4','8'])
 ax.set_xlabel('Native time / AA time')
 for y in [7.5,3.5]:ax.axhline(y,color='#b6c4ce',lw=.65)
 ax.spines[:].set_visible(False);ax.tick_params(length=0,pad=5)
g.tight_layout();save('latency')
fig,ax=plt.subplots(figsize=(7.1,2.7));ax.set(xlim=(0,10),ylim=(0,4));ax.axis('off')
def box(x,y,w,label,c=navy):
 ax.add_patch(FancyBboxPatch((x,y),w,.81,boxstyle='round,pad=0.035,rounding_size=0.08',fc=c,ec='none'))
 ax.text(x+w/2,y+.405,label,color='white',ha='center',va='center',fontsize=8.5)
def edge(a,b):
 ax.annotate('',b,a,arrowprops=dict(arrowstyle='->',color=navy,lw=1))
box(.08,1.56,1.84,'Validate pair\nand operation')
box(2.42,1.56,1.75,'Identity or\ncache hit?')
box(4.95,3,2.42,'Original pair with\ncertified view',teal)
box(4.95,1.56,2.42,'Eligible recipe sum\nby concatenation',teal)
box(4.95,.12,2.42,'Numeric dispatch\nand portfolio',teal)
box(8.06,1.56,1.81,'Publish result\nand cache ID')
box(2.42,3,1.75,'Return live ID')
edge((1.95,1.965),(2.39,1.965));edge((3.3,2.4),(3.3,2.96))
for y in [3.4,1.965,.525]:
 edge((4.19,1.965),(4.91,y));edge((7.4,y),(8.03,1.965))
ax.text(2.95,2.63,'yes');ax.text(4.24,2.68,'miss')
save('dispatch')
