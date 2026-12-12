#include "asc-v11.0.hpp"
#include <vector>
#include <random>
#include <set>
#include <iostream>
#include <cstdlib>
using namespace asc;using V=std::vector<U>;
void require(bool b){if(!b){std::cerr<<"FAIL\n";std::exit(1);}}
std::set<U> oracle(const V&a){std::set<U> r{0};for(U x:a){V v;for(U y:r)if(x<=~U(0)-y)v.push_back(x+y);r.insert(v.begin(),v.end());}return r;}
int main(int argc,char**){std::mt19937_64 rng(8093721);U checks=0,builds=0,resources=0,intervals=0,multifactor=0,coord=0;int rounds=argc>1?400:2400;
for(int k=0;k<rounds;k++){V a;int n=rng()%13;for(int j=0;j<n;j++){U x;switch(k%5){case 0:x=rng()%80;break;case 1:x=(rng()%9)*1000000000000ULL+(rng()%3);break;case 2:x=rng();break;case 3:x=(U(1)<<(j*5))*(1+rng()%3);break;default:x=(rng()%7)*63;break;}a.push_back(x);}auto r=oracle(a);
for(U cap:{U(0),U(512),U(1)<<20}){FactorIndex idx(cap);bool ok=idx.build(a);require(idx.peak_heap()<=cap && idx.live_heap()<=cap);if(!ok){require(idx.query(0)==Answer::resource && idx.live_heap()==0);++resources;continue;}++builds;intervals+=idx.intervals();multifactor+=idx.factors()>1;auto cert=idx.certificate();for(int j=0;j<20;j++){U t=j%2?*std::next(r.begin(),rng()%r.size()):rng();if(j%4==0)t=rng()%300;require(idx.query(t)==(r.contains(t)?Answer::yes:Answer::no));++checks;}require(idx.build(a,&cert));std::vector<std::byte> wire(cert.wire_size());FactorCertificate decoded;require(cert.write(wire)&&FactorCertificate::read(wire,decoded)&&decoded==cert);require(idx.build(a,&decoded));require(!FactorCertificate::read(std::span<const std::byte>(wire).first(wire.size()-1),decoded));wire[0]^=std::byte{1};require(!FactorCertificate::read(wire,decoded));if(cert.count){++cert.base[0];require(!idx.build(a,&cert)&&idx.query(0)==Answer::resource&&idx.live_heap()==0);} }
CompiledIndex ci(1<<20);if(ci.build(a)){coord+=ci.strategy()==2;for(int j=0;j<10;j++){U t=j%2?*std::next(r.begin(),rng()%r.size()):rng();auto q=ci.query(t);require(q==Answer::resource||q==(r.contains(t)?Answer::yes:Answer::no));++checks;}}require(ci.peak_heap()<=1<<20);U t=*std::next(r.begin(),rng()%r.size());if(k%2 && t!=~U(0))++t;Stats st;auto got=evaluate(a,t,512,"compile",st);require(st.live==0&&st.peak<=512&&(got==Answer::resource||got==(r.contains(t)?Answer::yes:Answer::no)));++checks;}
// All 2^64 distinct sums represented by 64 complete single-element factors.
V binary;for(int i=0;i<64;i++)binary.push_back(U(1)<<i);FactorIndex b(1024);require(b.build(binary)&&b.factors()==64&&b.live_heap()==0);for(int i=0;i<1000;i++){require(b.query(rng())==Answer::yes);++checks;}
// Sum exceeds UINT64_MAX; independently enumerate clipped original sums.
V extreme{~U(0),~U(0)-1,7,9,10};auto r=oracle(extreme);require(b.build(extreme));for(U t:r){require(b.query(t)==Answer::yes);++checks;}require(b.query(1)==Answer::no);++checks;
// Exact coordinate discovery with no hint, after factor build exceeds cap.
V a;U B=1000000000039ULL;for(U i=1;i<=8;i++)a.push_back(i*B);for(U i=1;i<=8;i++)a.push_back((i+8)*B+(1+i%3)*1000003);CompiledIndex ci(16384);require(ci.build(a)&&ci.strategy()==2);auto rr=oracle(a);for(int j=0;j<1000;j++){U t=*std::next(rr.begin(),rng()%rr.size());if(j%2)t++;auto q=ci.query(t);require(q==(rr.contains(t)?Answer::yes:Answer::no));++checks;}++coord;
require(!ci.build(V(4097,1))&&!ci.ready()&&ci.live_heap()==0);require(ci.query(0)==Answer::resource);
V targets{0,1,7,9,10,11,15,~U(0),100};std::vector<Answer> results(targets.size());auto bs=decide_batch(binary,targets,results,1024);require(bs.compiled_queries==targets.size()&&bs.peak_heap<=1024);for(auto q:results){require(q==Answer::yes);++checks;}
bs=decide_batch(binary,targets,results,0);require(bs.fallback_queries==targets.size()&&bs.peak_heap==0);for(auto q:results){require(q!=Answer::no);++checks;}
Stats z;require(evaluate(binary,~U(0),1024,"compile",z)==Answer::yes&&z.peak<=1024&&z.live==0);++checks;
std::cout<<"checks="<<checks<<" builds="<<builds<<" resource_builds="<<resources<<" retained_intervals="<<intervals<<" multifactor_builds="<<multifactor<<" coordinate_selections="<<coord<<" mismatches=0\n";
}
