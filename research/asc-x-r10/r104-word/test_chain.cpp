#include "word_session.hpp"
#include "stride_session.hpp"
#include <cassert>
#include <random>
#include <set>
#include <iostream>
using namespace ascx;
using V=std::vector<U>;
using T=std::set<U>;
T sums(const V&w){T a{0};for(U v:w){T b=a;for(U x:a)if(v<=MAX-x)b.insert(x+v);a.swap(b);}return a;}
T combine(const T&a,const T&b,Op op){T z;for(U x:a){if(op==Op::minkowski){for(U y:b)if(y<=MAX-x)z.insert(x+y);}else if(op==Op::unite||(b.contains(x)==(op==Op::intersect)))z.insert(x);}if(op==Op::unite)z.insert(b.begin(),b.end());return z;}
template<class S> size_t test(){std::mt19937_64 g(0x10448471);size_t checked=0;for(unsigned trial=0;trial<400;++trial){std::vector<V>w(4);for(unsigned j=0;j<w.size();++j){U scale=trial%5==0?(U(1)<<(j*2)):trial%5==1?3+j*2:trial%5==2?MAX/(3+j*2):trial%5==3?1:U(1)<<60;for(unsigned i=0;i<6;++i)w[j].push_back((g()%5)*std::min(scale,MAX/4));}S s(w,96),foreign({{1}});std::vector<typename S::Handle> handles;std::vector<T> oracle;for(unsigned j=0;j<w.size();++j){handles.push_back(s.operand(j));oracle.push_back(sums(w[j]));}for(unsigned k=0;k<48;++k){size_t a=g()%handles.size(),b=g()%handles.size();Op op=Op(g()%3);if(k<4)op=Op::minkowski,a=g()%4,b=g()%4;auto t=combine(oracle[a],oracle[b],op);auto z=s.compose(handles[a],handles[b],op);assert(s.count(z)==(Count{t.size(),false}));assert(s.values(z,262144)==V(t.begin(),t.end()));for(U x:t)assert(s.query(z,x));for(unsigned q=0;q<16;++q){U x=q%2?g()%2048:g();assert(s.query(z,x)==t.contains(x));}handles.push_back(z);oracle.push_back(std::move(t));if(k%11==0)s.clear_cache();++checked;}bool reject=false;try{s.compose(foreign.operand(0),handles[0],Op::unite);}catch(const std::invalid_argument&){reject=true;}assert(reject);}
// Co-prime huge lattice steps: LCM overflow leaves only 0 in uint64.
for(U a:{MAX/8,MAX/9,MAX/11}){U b=a-1;S s({{a,a,a},{b,b,b}},10);auto x=s.operand(0),y=s.operand(1);auto i=s.compose(x,y,Op::intersect),d=s.compose(x,y,Op::difference);assert(s.values(i)==V{0});assert(s.values(d)==V({a,2*a,3*a}));++checked;}
return checked;}
int main(){auto x=test<r104x::Session<true,true,false>>();auto y=test<r104x::Session<false,false,true>>();auto z=test<r104aa::Session<true,true,true>>();std::cout<<x+y+z<<" derived-chain and overflow cases PASS (X/Y/AA)\n";}
