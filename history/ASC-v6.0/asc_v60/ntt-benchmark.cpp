#include "asc-v6.0.hpp"
#include <iostream>
#include <vector>
#include <random>
using namespace asc;using V=std::vector<U>;volatile unsigned sink=0;
template<class F>double time(F fn){auto a=Clock::now();for(int i=0;i<9;++i)sink=unsigned(fn());return std::chrono::duration<double,std::micro>(Clock::now()-a).count()/9;}
int main(){std::mt19937_64 rng(606060);std::cout<<"n,target,dense_us,ntt_us,ratio,dense_peak,ntt_peak,ntt_merges,answer\n";for(U n:{U(32),U(128),U(512)}){V a;for(U i=0;i<n;++i)a.push_back(1+rng()%250);U t=std::min<U>(n*50,16000);Stats d,p;Budget db{64ULL<<20,d},pb{64ULL<<20,p};bool e=solve(a,t,"dense",db),v=polynomial_ntt(a,t,pb);if(e!=v||!p.ntt_merges||d.live||p.live)return 1;auto f=[&]{Stats z;Budget b{64ULL<<20,z};return solve(a,t,"dense",b);};auto g=[&]{Stats z;Budget b{64ULL<<20,z};return polynomial_ntt(a,t,b);};std::array<double,5>x{},y{};for(int i=0;i<5;++i){if(i%2){y[i]=time(g);x[i]=time(f);}else{x[i]=time(f);y[i]=time(g);}}std::sort(x.begin(),x.end());std::sort(y.begin(),y.end());std::cout<<n<<","<<t<<","<<x[2]<<","<<y[2]<<","<<x[2]/y[2]<<","<<d.peak<<","<<p.peak<<","<<p.ntt_merges<<","<<e<<"\n";}}
