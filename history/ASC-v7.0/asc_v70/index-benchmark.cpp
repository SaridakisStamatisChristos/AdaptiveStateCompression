#include "asc-v7.0.hpp"
#define asc asc60
#include "asc-v6.0.hpp"
#undef asc
#include <iostream>
#include <vector>
#include <random>
#include <algorithm>
#include <chrono>
#include <cstdlib>
using U=asc::U;using V=std::vector<U>;
volatile unsigned sink=0;
template<class F>double time(F f){auto start=std::chrono::steady_clock::now();f();return std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count();}
double med(std::vector<double> a){std::sort(a.begin(),a.end());return a[a.size()/2];}
int main(){U B=1000000000000039ULL,C=100000000003ULL,D=100000003ULL,E=1009;V a,scales{B,C,D};for(U i=0;i<6;++i)a.push_back((1+i)*B);for(U i=0;i<6;++i)a.push_back((7+i)*B+(1+i%3)*C);for(U i=0;i<6;++i)a.push_back((13+i)*B+(1+i%3)*C+(1+i%3)*D);for(U i=0;i<6;++i)a.push_back((19+i)*B+(1+i%3)*C+(1+i%3)*D+(1+i%3)*E);
std::mt19937_64 rng(712783);V targets;for(int j=0;j<128;++j){U t=0;for(U x:a)if(rng()%3==0)t+=x;targets.push_back(t);targets.push_back(t+1);}asc::CoordinateIndex ix;if(!ix.build(a,scales))return 1;U peak=0;for(U i=0;i<targets.size();++i){asc60::Stats z;auto old=asc60::evaluate(a,targets[i],64ULL<<20,"auto",z);auto now=ix.query(targets[i]);peak=std::max(peak,z.peak);if(int(old)!=int(now)||int(now)!=int(i%2==0))return 2;}
auto f0=[&]{for(U t:targets)sink=unsigned(asc60::decide(a,t));};auto f1=[&]{for(U t:targets)sink=unsigned(ix.query(t));};auto build=[&]{asc::CoordinateIndex x;if(!x.build(a,scales))std::exit(3);sink=unsigned(x.query(targets[0]));};std::vector<double> old,query,setup;for(int j=0;j<9;++j){if(j%2){query.push_back(time(f1));old.push_back(time(f0));}else{old.push_back(time(f0));query.push_back(time(f1));}setup.push_back(time(build));}double x=med(old),y=med(query),z=med(setup);std::cout<<"n,queries,span,baseline_batch_us,index_build_us,index_batch_us,query_speedup,amortized_speedup,baseline_peak,index_heap\n"<<a.size()<<','<<targets.size()<<','<<ix.span()<<','<<x<<','<<z<<','<<y<<','<<x/y<<','<<x/(y+z)<<','<<peak<<','<<ix.live_heap()<<'\n';}
