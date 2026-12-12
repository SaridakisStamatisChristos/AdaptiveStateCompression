#include "asc-v10.0.hpp"
#include <vector>
#include <set>
#include <random>
#include <iostream>
#include <cstdlib>
using namespace asc;using V=std::vector<U>;
void check(bool b,const char* s){if(!b){std::cerr<<s<<'\n';std::exit(1);}}
std::set<U> reachable(const V&a){std::set<U>d{0};for(U x:a){V v;for(U y:d)if(x<=~U(0)-y)v.push_back(x+y);d.insert(v.begin(),v.end());}return d;}
int main(int argc,char**){bool quick=argc>1;std::mt19937_64 rng(71289);U checks=0,builds=0,resource=0,multi=0;for(int j=0;j<(quick?100:1500);++j){V a,scales;U B=2+rng()%8;for(U i=0;i<1+rng()%4;++i){B=B*(3+rng()%5)+rng()%2;scales.push_back(B);}std::reverse(scales.begin(),scales.end());for(U i=0;i<10;++i){U x=rng()%3;for(U b:scales)x+=(rng()%3)*b;a.push_back(x);}a.push_back(1);auto oracle=reachable(a);CoordinateIndex index(1<<20);bool ok=index.build(a,scales);if(!ok)continue;++builds;check(index.live_heap()==index.peak_heap()&&index.live_heap()<=1<<20,"budget");a.assign(a.size(),~U(0)); // must not borrow the original weights
 for(U i=0;i<32;++i){U t=i%2?*std::next(oracle.begin(),rng()%oracle.size()):rng()%(*oracle.rbegin()+10);auto r=index.query(t);++checks;resource+=r==Answer::resource;check(r==Answer::resource||(r==Answer::yes)==oracle.contains(t),"index result");}
 check(!index.build(a,V{0})&&!index.ready()&&index.live_heap()==0&&index.query(0)==Answer::resource,"invalid rebuild invalidates old index");++checks;
 }
 // A real 16-dimensional exact index: all coordinates present.
 V scales,a{1};U b=1;for(int i=0;i<15;++i){b*=5;scales.push_back(b);a.push_back(b);}std::reverse(scales.begin(),scales.end());CoordinateIndex maxdim(1<<20);check(maxdim.build(a,scales)&&maxdim.dimensions()==16&&maxdim.span()==65535,"16 dimensions");U t=0;for(U i=0;i<a.size();i+=2)t+=a[i];check(maxdim.query(t)==Answer::yes&&maxdim.query(t+2)==Answer::no,"16-dimensional decisions");checks+=2;check(maxdim.query(t,0)==Answer::resource,"bounded query");++checks;
 CoordinateIndex zero(0);check(!zero.build(a,scales)&&!zero.ready()&&zero.live_heap()==0,"zero budget");++checks;
 // A deliberately non-unique target-coordinate equation: 10=2*5=5*2.
 V aa{5,5,2,2,2,2,2,1};V ss{5,2};CoordinateIndex m(1024);check(m.build(aa,ss)&&m.query(10)==Answer::yes&&m.query(22)==Answer::no,"multi-target index");checks+=2;
 CoordinatePlan basis,p;U total;check(coordinate_basis(aa,~U(0),ss,basis,total),"basis");coordinate_targets(basis,10,p);check(p.count>1,"multi target count");multi=p.count;
 // Saturated original numerical sum (exceeds UINT64_MAX), packed sum fits.
 U big=~U(0)/3;V large{big,big,big,big,1,1};CoordinateIndex overflow(1024);check(overflow.build(large,V{big})&&overflow.query(big*3+1)==Answer::yes&&overflow.query(big*2-1)==Answer::no,"overflow-safe index");checks+=2;
 std::cout<<"index_builds="<<builds<<" index_checks="<<checks<<" index_resources="<<resource<<" max_dimensions="<<maxdim.dimensions()<<" max_dimension_span="<<maxdim.span()<<" multi_goals="<<multi<<" mismatches=0\n";
}
