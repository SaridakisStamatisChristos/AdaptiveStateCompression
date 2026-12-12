#include "asc-v10.0.hpp"
#define asc asc90
#include "asc-v9.0.hpp"
#undef asc
#include <iostream>
#include <vector>
#include <random>
#include <algorithm>
#include <chrono>
#include <cstdlib>
using U=asc::U;using V=std::vector<U>;
volatile unsigned sink10=0;
void req(bool b){if(!b)std::exit(2);}
template<class F> double timed(F f){auto a=std::chrono::steady_clock::now();f();return std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-a).count();}
double med(std::vector<double> v){std::sort(v.begin(),v.end());return v[v.size()/2];}
int main(){std::cout<<"case,n,queries,cap,v9_built,v10_built,v9_us,v10_us,speedup,v9_peak,v10_peak,v9_live,v10_live,v10_strategy,v10_nodes\n";std::mt19937_64 rng(10404);
 for(int n:{16,20,24,28})for(U cap:{64ULL<<20,32ULL<<10}){V a,ts;std::vector<bool> e;U mask=0;for(int i=0;i<n;++i){U x=U(1)<<(2*i);a.push_back(x);mask|=x;}U bridge=(U(1)<<(2*n-1))+1;a.push_back(bridge);U g=(U(1)<<(2*n+1))+123,sum=0;for(int i=0;i<32;++i){U q=1+i%5;a.push_back(q*g);sum+=q;}for(int j=0;j<256;++j){U q=rng()%(sum+10),r=j%2?(rng()&mask)+(j%4==1?bridge:0):rng()%g;U t=g*q+r;ts.push_back(t);e.push_back(q<=sum&&((r&~mask)==0||(r>=bridge&&((r-bridge)&~mask)==0)));}
  asc90::SuperIndex old(cap);asc::SuperIndex now(cap);bool o=old.build(a),b=now.build(a);req(b&&now.strategy()==4);for(U i=0;i<ts.size();++i){auto y=now.query(ts[i]);req(y==(e[i]?asc::Answer::yes:asc::Answer::no));if(o){auto x=old.query(ts[i]);req(x==(e[i]?asc90::Answer::yes:asc90::Answer::no));}}
  std::vector<double>x,y;for(int k=0;k<9;++k){auto f=[&]{asc90::SuperIndex d(cap);req(d.build(a)==o);if(o)for(U t:ts)sink10=unsigned(d.query(t));};auto h=[&]{asc::SuperIndex d(cap);req(d.build(a)&&d.strategy()==4);for(U t:ts)sink10=unsigned(d.query(t));};if(k%2){y.push_back(timed(h));x.push_back(timed(f));}else{x.push_back(timed(f));y.push_back(timed(h));}}
  std::cout<<"hybrid_"<<n<<','<<a.size()<<','<<ts.size()<<','<<cap<<','<<o<<','<<b<<','<<med(x)<<','<<med(y)<<','<<(o?med(x)/med(y):-1)<<','<<old.peak_heap()<<','<<now.peak_heap()<<','<<old.live_heap()<<','<<now.live_heap()<<','<<now.strategy()<<','<<now.nodes()<<'\n';
 }
}
