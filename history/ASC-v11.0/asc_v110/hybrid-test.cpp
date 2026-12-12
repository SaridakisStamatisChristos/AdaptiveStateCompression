#include "asc-v11.0.hpp"
#include <vector>
#include <set>
#include <random>
#include <iostream>
#include <cstdlib>
using namespace asc;using V=std::vector<U>;
void req(bool b,const char* s){if(!b){std::cerr<<"FAIL "<<s<<'\n';std::exit(1);}}
std::set<U> oracle(const V&a){std::set<U> r{0};for(U x:a){V add;for(U y:r)if(x<=~U(0)-y)add.push_back(x+y);r.insert(add.begin(),add.end());}return r;}
int main(int argc,char**){bool quick=argc>1;std::mt19937_64 rng(10404);U checks=0,builds=0,resource=0,symbolic=0,selections=0;
for(int k=0;k<(quick?100:1000);++k){V a,high;U sum=0;for(int j=0;j<2+k%5;++j){U x=1+rng()%80;a.push_back(x);sum+=x;}U g=sum+1+rng()%100;for(int j=0;j<2+k%6;++j)a.push_back(g*(1+rng()%20));if(k%4==0)a.push_back(0);std::shuffle(a.begin(),a.end(),rng);auto r=oracle(a);
 for(U cap:{U(0),U(2048),U(1)<<20}){HybridIndex h(cap);bool ok=h.build(a);req(h.peak_heap()<=cap&&h.live_heap()<=cap,"budget");if(!ok){++resource;req(h.query(0)==Answer::resource&&h.live_heap()==0,"resource cleanup");continue;}++builds;symbolic+=h.symbolic_factors();req(h.factors()>=2,"factor cut");for(int j=0;j<40;++j){U t=j%2?*std::next(r.begin(),rng()%r.size()):rng()%20000;req(h.query(t)==(r.contains(t)?Answer::yes:Answer::no),"oracle");++checks;}req(!h.build(V{3,3,5})&&h.query(0)==Answer::resource&&h.live_heap()==0,"failed rebuild");}}
// Huge lower-state space, upper independently represented by an arbitrary
// odd modulus and a non-band set of normalized weights. Oracle enumerates
// only the high weights and the bridge choice, never the lower power set.
for(int k=0;k<(quick?40:400);++k){int n=16+k%9;V a,upper;U mask=0;for(int i=0;i<n;++i){U x=U(1)<<(2*i);a.push_back(x);mask|=x;}U bridge=(U(1)<<(2*n-1))+1;a.push_back(bridge);U g=(U(1)<<(2*n+1))+123+2*(rng()%1000);for(int i=0;i<8;++i){U q=k%2?1+i%3:2+rng()%20;upper.push_back(q);a.push_back(g*q);}auto u=oracle(upper);std::shuffle(a.begin(),a.end(),rng);
 HybridIndex h(128<<10);SuperIndex s(128<<10);req(h.build(a)&&h.symbolic_factors()>=1&&h.factors()>=2,"hybrid structured");req(s.build(a)&&s.strategy()==4,"planner selects hybrid");req(h.peak_heap()<=128<<10&&s.peak_heap()<=128<<10,"structured cap");++builds;++selections;symbolic+=h.symbolic_factors();for(int j=0;j<100;++j){U q=j%2?*std::next(u.begin(),rng()%u.size()):rng()%150;U r=j%3?(rng()&mask)+(j%2?bridge:0):rng()%g;U t=g*q+r;bool e=u.contains(q)&&((r&~mask)==0||(r>=bridge&&((r-bridge)&~mask)==0));req(h.query(t)==(e?Answer::yes:Answer::no)&&s.query(t)==(e?Answer::yes:Answer::no),"hybrid structured oracle");checks+=2;}}
// Overflow-sensitive upper group, clipping only at uint64 query domain.
{V a{1,2,4, U(1)<<63,U(1)<<63,U(1)<<63};HybridIndex h(1<<20);req(h.build(a),"overflow build");auto r=oracle(a);for(U t:r){req(h.query(t)==Answer::yes,"overflow positive");++checks;}for(U t:{U(8),(U(1)<<63)+8,~U(0)}){req(h.query(t)==Answer::no,"overflow negative");++checks;}}
{HybridIndex h(1<<20);V a;for(int i=0;i<64;++i)a.push_back(U(1)<<i);req(h.build(a)&&h.factors()==64,"64 factors");for(int i=0;i<256;++i){req(h.query(rng())==Answer::yes,"full domain");++checks;}}
std::cout<<"checks="<<checks<<" builds="<<builds<<" resource_builds="<<resource<<" symbolic_factors="<<symbolic<<" hybrid_selections="<<selections<<" mismatches=0\n";
}
