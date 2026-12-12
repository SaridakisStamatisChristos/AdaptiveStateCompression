#include "asc-v10.0.hpp"
#define asc asc90
#include "asc-v9.0.hpp"
#undef asc
#include <vector>
#include <iostream>
#include <random>
#include <algorithm>
#include <chrono>
#include <cstdlib>
using U=asc::U;using V=std::vector<U>;
volatile unsigned sink10=0;
void req(bool b){if(!b)std::exit(2);}
template<class F> double timed(F f){auto a=std::chrono::steady_clock::now();f();return std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-a).count();}
double med(std::vector<double> v){std::sort(v.begin(),v.end());return v[v.size()/2];}
void run(const char* label,const V& a,const V& ts,const std::vector<bool>& e,U cap){
 asc90::DecisionIndex old(cap);asc::DecisionIndex now(cap);bool o=old.build(a),n=now.build(a);req(n);for(U i=0;i<ts.size();++i){req((now.query(ts[i])==asc::Answer::yes)==e[i]);if(o)req((old.query(ts[i])==asc90::Answer::yes)==e[i]);}std::vector<double> x,y;
 for(int k=0;k<9;++k){auto f=[&]{asc90::DecisionIndex d(cap);req(d.build(a)==o);if(o)for(U t:ts)sink10=unsigned(d.query(t));};auto g=[&]{asc::DecisionIndex d(cap);req(d.build(a));for(U t:ts)sink10=unsigned(d.query(t));};if(k%2){y.push_back(timed(g));x.push_back(timed(f));}else{x.push_back(timed(f));y.push_back(timed(g));}}
 std::cout<<label<<','<<a.size()<<','<<ts.size()<<','<<cap<<','<<o<<','<<n<<','<<med(x)<<','<<med(y)<<','<<(o?med(x)/med(y):-1)<<','<<old.peak_heap()<<','<<now.peak_heap()<<','<<old.live_heap()<<','<<now.live_heap()<<','<<now.collections()<<','<<now.transitions()<<'\n';
}
int main(){std::cout<<"case,n,queries,cap,v9_built,v10_built,v9_us,v10_us,speedup,v9_peak,v10_peak,v9_live,v10_live,v10_collection_attempts,v10_transition_attempts\n";std::mt19937_64 rng(101010);
 for(U cap:{64ULL<<20,64ULL<<10,32ULL<<10}){V a,ts;std::vector<bool> e;U mask=0;for(int i=0;i<30;++i){U x=U(1)<<(2*i);a.push_back(x);mask|=x;}U bridge=(U(1)<<59)+1;a.push_back(bridge);for(int j=0;j<256;++j){U t=j%2?(rng()&mask)+(j%4==1?bridge:0):rng()&((U(1)<<60)-1);ts.push_back(t);e.push_back((t&~mask)==0||(t>=bridge&&((t-bridge)&~mask)==0));}run("bridge30",a,ts,e,cap);}
 for(int n:{64,512,4096}){V a(n,1000000007ULL),ts;std::vector<bool> e;for(int j=0;j<256;++j){U t=U(rng()%(n+1))*a[0]+(j%2);ts.push_back(t);e.push_back(j%2==0);}run("repeated",a,ts,e,64ULL<<20);}
 {V a,ts;std::vector<bool> e;for(int i=0;i<256;++i)a.push_back(1+rng()%80);U sum=0;for(U x:a)sum+=x;std::vector<bool>d(sum+1);d[0]=1;for(U x:a)for(U j=sum+1;j-->x;)d[j]=d[j]||d[j-x];for(int i=0;i<256;++i){U t=rng()%(sum+100);ts.push_back(t);e.push_back(t<=sum&&d[t]);}run("ordinary_dense",a,ts,e,64ULL<<20);}
 // Query each intermediate prefix. Old baseline must rebuild; new index appends.
 {V a;for(int i=0;i<30;++i)a.push_back(U(1)<<(2*i));U cap=1<<20;std::vector<double>x,y;U op=0,np=0,live=0,oldlive=0,gcs=0,trans=0;auto f=[&]{asc90::DecisionIndex d(cap);U mask=0;for(U i=1;i<=a.size();++i){mask|=a[i-1];req(d.build(std::span<const U>(a).first(i)));req(d.query(mask)==asc90::Answer::yes&&d.query(2)==asc90::Answer::no);sink10=unsigned(d.query(mask));op=std::max(op,d.peak_heap());}oldlive=d.live_heap();};auto g=[&]{asc::DecisionIndex d(cap);req(d.build({}));U mask=0;for(U i=0;i<a.size();++i){mask|=a[i];req(d.append(std::span<const U>(a).subspan(i,1)));req(d.query(mask)==asc::Answer::yes&&d.query(2)==asc::Answer::no);sink10=unsigned(d.query(mask));}np=d.peak_heap();live=d.live_heap();gcs=d.collections();trans=d.transitions();};for(int k=0;k<9;++k){if(k%2){y.push_back(timed(g));x.push_back(timed(f));}else{x.push_back(timed(f));y.push_back(timed(g));}}std::cout<<"incremental_prefixes,30,60,"<<cap<<",1,1,"<<med(x)<<','<<med(y)<<','<<med(x)/med(y)<<','<<op<<','<<np<<','<<oldlive<<','<<live<<','<<gcs<<','<<trans<<'\n';}
}
