#include "asc-v9.0.hpp"
#define asc asc80
#include "asc-v8.0.hpp"
#undef asc
#include <iostream>
#include <vector>
#include <random>
#include <algorithm>
#include <chrono>
#include <cstdlib>
using U=asc::U;using V=std::vector<U>;
volatile unsigned sink9=0;
template<class F> double timed(F f){auto a=std::chrono::steady_clock::now();f();return std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-a).count();}
void run(const char* label,const V& a,const V& ts,const std::vector<bool>& truth,U cap){
 asc80::CompiledIndex old(cap);asc::SuperIndex idx(cap);bool o=old.build(a),b=idx.build(a);if(!b)std::exit(2);
 U oldr=0,newr=0;for(U i=0;i<ts.size();++i){auto x=old.query(ts[i]);auto y=idx.query(ts[i]);oldr+=x==asc80::Answer::resource;newr+=y==asc::Answer::resource;if((x!=asc80::Answer::resource&&(x==asc80::Answer::yes)!=truth[i])||(y!=asc::Answer::resource&&(y==asc::Answer::yes)!=truth[i]))std::exit(3);}
 std::vector<double> ob,nb,oq,nq;for(int k=0;k<7;++k){auto oldBuild=[&]{asc80::CompiledIndex v(cap);bool ok=v.build(a);if(ok!=o)std::exit(4);if(ok)for(U t:ts)sink9=unsigned(v.query(t));};auto newBuild=[&]{asc::SuperIndex v(cap);if(!v.build(a))std::exit(5);for(U t:ts)sink9=unsigned(v.query(t));};if(k%2){nb.push_back(timed(newBuild));ob.push_back(timed(oldBuild));}else{ob.push_back(timed(oldBuild));nb.push_back(timed(newBuild));}if(o)oq.push_back(timed([&]{for(U t:ts)sink9=unsigned(old.query(t));}));nq.push_back(timed([&]{for(U t:ts)sink9=unsigned(idx.query(t));}));}
 auto med=[](auto& v){if(v.empty())return -1.;std::sort(v.begin(),v.end());return v[v.size()/2];};double a0=med(ob),a1=med(nb),q0=med(oq),q1=med(nq);
 std::cout<<label<<','<<a.size()<<','<<ts.size()<<','<<cap<<','<<o<<','<<b<<','<<a0<<','<<a1<<','<<q0<<','<<q1<<','<<(o?a0/a1:-1)<<','<<(o?q0/q1:-1)<<','<<oldr<<','<<newr<<','<<old.peak_heap()<<','<<idx.peak_heap()<<','<<old.live_heap()<<','<<idx.live_heap()<<','<<idx.nodes()<<','<<idx.strategy()<<'\n';
}
int main(){std::cout<<"case,n,queries,cap,v8_built,v9_built,v8_build_query_us,v9_build_query_us,v8_query_us,v9_query_us,build_ratio,query_ratio,v8_resource,v9_resource,v8_peak,v9_peak,v8_live,v9_live,nodes,strategy\n";std::mt19937_64 rng(91207);
 for(int n:{16,20,24,30}){V a,ts;std::vector<bool> e;U mask=0;for(int i=0;i<n;++i){U x=U(1)<<(2*i);a.push_back(x);mask|=x;}U bridge=(U(1)<<(2*n-1))+1;a.push_back(bridge);for(int j=0;j<256;++j){U t=j%2?(rng()&mask)+(j%4==1?bridge:0):rng()&((U(1)<<(2*n))-1);ts.push_back(t);e.push_back((t&~mask)==0||(t>=bridge&&((t-bridge)&~mask)==0));}std::string label="bridge_"+std::to_string(n);run(label.c_str(),a,ts,e,64ULL<<20);if(n==30)run("bridge_30_tight",a,ts,e,256ULL<<10);}
 V a,ts;std::vector<bool> e;for(int i=0;i<256;++i)a.push_back(1+rng()%80);U sum=0;for(U x:a)sum+=x;std::vector<bool>d(sum+1);d[0]=1;for(U x:a)for(U j=sum+1;j-->x;)d[j]=d[j]||d[j-x];for(int i=0;i<256;++i){U x=rng()%(sum+100);ts.push_back(x);e.push_back(x<=sum&&d[x]);}run("ordinary_dense",a,ts,e,64ULL<<20);
 a.clear();ts.clear();e.clear();for(int i=0;i<64;++i)a.push_back(U(1)<<i);for(int i=0;i<256;++i){ts.push_back(rng());e.push_back(true);}run("full_binary",a,ts,e,64ULL<<20);
}
