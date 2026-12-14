from itertools import product
from math import gcd
p=998244353
assert all(p%d for d in range(2,31600))
assert p-1==2**23*7*17 and all(pow(3,(p-1)//d,p)!=1 for d in (2,7,17))
n=0
for a,b in product(range(1,13),repeat=2):
 g=gcd(a,b)
 for x,y in product(range(32),repeat=2):
  A={i*a for i in range(5) if x>>i&1}
  B={i*b for i in range(5) if y>>i&1}
  C={a*(b//g)*k for k in range(min(4//(b//g),4//(a//g))+1) if x>>(b//g*k)&y>>(a//g*k)&1}
  assert C==A&B and A-C==A-B
  D={i*g for i in [v//g for v in A]+[v//g for v in B]}
  assert D==A|B
  n+=1
print(n,'grid pairs, NTT prime and generator checked')
def nodes(vals,order):
 pool={}
 def rec(s,k):
  if not s:return 0
  if k==len(order):return 1
  m=1<<order[k]
  l=rec([x for x in s if not x&m],k+1)
  h=rec([x for x in s if x&m],k+1)
  return l if l==h else pool.setdefault((k,l,h),len(pool)+2)
 rec(vals,0)
 return len(pool)
for m in range(1,13):
 s=[x+(x<<m) for x in range(1<<m)]
 assert nodes(s,range(64))==3*2**m-3+64-2*m
 assert nodes(s,[j for x in range(m) for j in (x,x+m)]+list(range(2*m,64)))==64+m
 if m>=2:
  w=[4**j for j in range(m)]+[1+2**(2*m-1)]
  s={0}
  for x in w:s|={x+y for y in s}
  assert nodes(s,range(64))==m+63
print('ROBDD enumeration passed through m=12')
