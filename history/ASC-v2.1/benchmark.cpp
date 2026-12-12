#include "asc-v2.1.hpp"
#define asc asc20
#include "asc-v2.0.hpp"
#undef asc
#include <iostream>
#include <vector>
#include <random>
#include <iomanip>
#include <string>
#include <algorithm>
using U=asc::U; using V=std::vector<U>;
struct Case{std::string name; V a; U t;int reps;};
volatile unsigned sink=0;
template<class F> double measure(F f,int reps){auto st=std::chrono::steady_clock::now();for(int i=0;i<reps;i++)sink=unsigned(f());auto en=std::chrono::steady_clock::now();return std::chrono::duration<double,std::micro>(en-st).count()/reps;}
template<class F,class G> std::pair<double,double> paired(F f,G g,int reps){sink=unsigned(f());sink=unsigned(g());std::vector<double>x,y;for(int i=0;i<9;i++){if(i%2){y.push_back(measure(g,reps));x.push_back(measure(f,reps));}else{x.push_back(measure(f,reps));y.push_back(measure(g,reps));}}std::sort(x.begin(),x.end());std::sort(y.begin(),y.end());return{x[4],y[4]};}
int main(){std::mt19937_64 rng(424242);std::vector<Case> cs;V a;
for(int i=0;i<200;i++)a.push_back(1000000+rng()%1000);cs.push_back({"clustered",a,20010000,100});a.clear();
for(int i=0;i<1000;i++)a.push_back(1+rng()%1000);cs.push_back({"uniform",a,240000,300});cs.push_back({"small_dense",a,4000,3000});cs.push_back({"easy",a,1100,3000});a.clear();
for(int i=0;i<500;i++)a.push_back(100000*(1+rng()%100));cs.push_back({"gcd_negative",a,20000001,1000});a.clear();
for(int i=0;i<28;i++)a.push_back(1000000000000ULL+(rng()%1000000000000ULL));cs.push_back({"wide_small_n",a,12000000000001ULL,3});a.clear();
for(int i=0;i<75;i++)a.push_back(1+rng()%30000);cs.push_back({"ambiguous",a,500000,200});cs.push_back({"probe_candidate",a,55000,200});a.clear();
for(int i=0;i<20;i++)a.push_back(10000000+(rng()%5000000));cs.push_back({"wide_20",a,100000000,20});
std::cout<<"case,n,target,v20_us,v21_us,speedup,v20_peak,v21_peak,v20_answer,v21_answer,fast,spec,mitm\n";
for(auto &c:cs){asc20::Stats old;asc::Stats now;auto r0=asc20::evaluate(c.a,c.t,64ULL<<20,"auto",old);auto r1=asc::evaluate(c.a,c.t,64ULL<<20,"auto",now);if(r0!=asc20::Answer::resource && r1!=asc::Answer::resource && int(r0)!=int(r1))return 1;auto f0=[&]{return asc20::decide(c.a,c.t);};auto f1=[&]{return asc::decide(c.a,c.t);};auto [x,y]=paired(f0,f1,c.reps);std::cout<<c.name<<","<<c.a.size()<<","<<c.t<<","<<x<<","<<y<<","<<x/y<<","<<old.peak<<","<<now.peak<<","<<int(r0)<<","<<int(r1)<<","<<now.fast_paths<<","<<now.speculative_steps<<","<<now.mitm_calls<<std::endl;}}
