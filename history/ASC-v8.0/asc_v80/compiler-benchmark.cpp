#include "asc-v8.0.hpp"
#define asc asc70
#include "asc-v7.0.hpp"
#undef asc
#include <iostream>
#include <vector>
#include <random>
#include <chrono>
#include <algorithm>
using U=asc::U;using V=std::vector<U>;
volatile unsigned sink8=0;
template<class F> double timed(F f){auto a=std::chrono::steady_clock::now();f();return std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-a).count();}
void run(const char* name,const V&a,const V&targets,const std::vector<bool>&truth,U cap){asc::CompiledIndex idx(cap);if(!idx.build(a))std::exit(2);U oldPeak=0,oldRes=0,newRes=0;
for(U i=0;i<targets.size();i++){asc70::Stats s;auto r=asc70::evaluate(a,targets[i],cap,"auto",s);auto q=idx.query(targets[i]);oldPeak=std::max(oldPeak,s.peak);oldRes+=r==asc70::Answer::resource;newRes+=q==asc::Answer::resource;if((r!=asc70::Answer::resource&&(r==asc70::Answer::yes)!=truth[i])||(q!=asc::Answer::resource&&(q==asc::Answer::yes)!=truth[i]))std::exit(3);}
std::vector<double> o,b,q;for(int k=0;k<7;k++){auto old=[&]{for(U t:targets)sink8=unsigned(asc70::decide(a,t,cap));};auto fresh=[&]{asc::CompiledIndex c(cap);if(!c.build(a))std::exit(4);for(U t:targets)sink8=unsigned(c.query(t));};if(k%2){b.push_back(timed(fresh));o.push_back(timed(old));}else{o.push_back(timed(old));b.push_back(timed(fresh));}q.push_back(timed([&]{for(U t:targets)sink8=unsigned(idx.query(t));}));}for(auto* p:{&o,&b,&q})std::sort(p->begin(),p->end());std::cout<<name<<","<<a.size()<<","<<targets.size()<<","<<cap<<","<<o[3]<<","<<b[3]<<","<<q[3]<<","<<o[3]/b[3]<<","<<o[3]/q[3]<<","<<oldRes<<","<<newRes<<","<<oldPeak<<","<<idx.peak_heap()<<","<<idx.live_heap()<<","<<idx.factors()<<","<<idx.strategy()<<"\n";}
int main(){std::cout<<"case,n,queries,cap,v7_us,v8_build_query_us,v8_query_us,build_ratio,query_ratio,v7_resource,v8_resource,v7_peak,v8_peak,v8_retained,factors,strategy\n";std::mt19937_64 rng(8077);V a,t;std::vector<bool> e;V local{2,3,7,9,13,17,19,23};std::vector<bool>d(94);d[0]=1;for(U x:local)for(U j=94;j-->x;)d[j]=d[j]||d[j-x];U base=1;for(int i=0;i<6;i++){for(U x:local)a.push_back(x*base);base*=1000;}for(int k=0;k<64;k++){U x=0,b=1;bool ok=true;for(int i=0;i<6;i++){U digit=rng()%94;if(k%2)while(!d[digit])digit=rng()%94;ok&=d[digit];x+=digit*b;b*=1000;}t.push_back(x);e.push_back(ok);}run("six_independent_scales",a,t,e,64ULL<<20);
a.clear();t.clear();e.clear();for(int i=0;i<64;i++)a.push_back(U(1)<<i);for(int i=0;i<256;i++){t.push_back(rng());e.push_back(true);}run("all_uint64_binary",a,t,e,64ULL<<20);
a.clear();t.clear();e.clear();for(int i=0;i<256;i++)a.push_back(1+rng()%80);U sum=0;for(U x:a)sum+=x;std::vector<bool> v(sum+1);v[0]=1;for(U x:a)for(U j=sum+1;j-->x;)v[j]=v[j]||v[j-x];for(int i=0;i<256;i++){U x=rng()%(sum+100);t.push_back(x);e.push_back(x<=sum&&v[x]);}run("ordinary_dense",a,t,e,64ULL<<20);
}
