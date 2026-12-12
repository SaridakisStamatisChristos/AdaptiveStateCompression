#include "asc-v10.0.hpp"
#include <vector>
#include <iostream>
#include <algorithm>
#include <chrono>
#include <cstdlib>
using U=asc::U;using V=std::vector<U>;
volatile unsigned sink10=0;
void req(bool b){if(!b)std::exit(2);}
template<class F> double timed(F f,int reps){auto a=std::chrono::steady_clock::now();for(int i=0;i<reps;++i)f();return std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-a).count()/reps;}
double med(std::vector<double> v){std::sort(v.begin(),v.end());return v[v.size()/2];}
int main(){std::cout<<"case,weights,nodes,wire_bytes,verify_us,trusted_restore_us,ratio,verify_peak,restore_peak\n";for(int n:{64,512,4096}){V a(n,1000000007ULL);asc::DecisionIndex d(64ULL<<20),v(64ULL<<20),r(64ULL<<20);req(d.build(a));std::vector<std::byte>w(d.snapshot_size());req(d.write(w));req(v.verify_snapshot(a,w)&&r.restore_trusted_snapshot(w)&&v.equivalent(r)==asc::Answer::yes);std::vector<double>x,y;for(int i=0;i<9;++i){auto f=[&]{req(v.verify_snapshot(a,w));sink10=unsigned(v.query(a[0]));};auto g=[&]{req(r.restore_trusted_snapshot(w));sink10=unsigned(r.query(a[0]));};int reps=n>512?3:20;if(i%2){y.push_back(timed(g,reps));x.push_back(timed(f,reps));}else{x.push_back(timed(f,reps));y.push_back(timed(g,reps));}}std::cout<<"repeated,"<<n<<','<<d.nodes()<<','<<w.size()<<','<<med(x)<<','<<med(y)<<','<<med(x)/med(y)<<','<<v.peak_heap()<<','<<r.peak_heap()<<'\n';}}
