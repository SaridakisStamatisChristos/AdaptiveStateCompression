import csv,math,numpy as np,matplotlib.pyplot as plt
from matplotlib.colors import LinearSegmentedColormap
plt.rcParams.update({'pdf.fonttype':42,'font.size':9})
rows=list(csv.DictReader(open('cells_s1.csv')))
fig,axes=plt.subplots(2,1,figsize=(8.1,3.8))
fig.subplots_adjust(left=.116,right=.99,top=.89,bottom=.18,hspace=.6)
pal=LinearSegmentedColormap.from_list('rel',['#a43e0d','#f7f5ef','#005674'])
for ax,c in zip(axes,['gcc','clang']):
 a=np.full((4,20),np.nan)
 for i,p in enumerate(['carry_packed','sylvan_packed','vector','bits']):
  for t in rows:
   if t['contrast']==c+'/'+p and t['metric']=='first' and t['ratio']:
    a[i,int(t['family'])*4+int(t['op'])]=math.log2(float(t['ratio']))
 im=ax.imshow(a,cmap=pal,aspect='auto',vmin=-4,vmax=4)
 ax.set_xticks(range(20),list('UID+'*5));ax.set_yticks(range(4),['CUDD','Sylvan','Vector','Bitmap'])
 ax.tick_params(length=0,pad=3)
 for j,f in enumerate('ABCDE'):
  ax.text(4*j+1.5,-.88,f,ha='center',weight='bold')
  if j:ax.axvline(j*4-.5,color='white',lw=2)
 for i,j in zip(*np.where(np.isnan(a))):ax.text(j,i,'×',ha='center',va='center')
 ax.text(-3,-.88,'GCC' if c=='gcc' else 'Clang',weight='bold')
 for sp in ax.spines.values():sp.set_visible(False)
bar=fig.colorbar(im,cax=fig.add_axes([.29,.072,.525,.035]),orientation='horizontal',ticks=[-4,-2,0,2,4])
bar.ax.set_xticklabels(['≤1/16','1/4','1','4','≥16'])
fig.text(.25,.08,'Control faster',ha='right');fig.text(.85,.08,'AA faster')
fig.savefig('../matched.pdf')
