#include "session.hpp"
#include <cassert>
#include <set>
#include <random>
#include <iostream>
using namespace ascx;
#ifdef R104_L
using S=r104::LSession;
#else
using S=r104::KSession;
#endif
using V=std::vector<U>;using T=std::set<U>;
T sums(V w){T a{0};for(auto x:w){T b=a;for(auto y:a)if(y<=MAX-x)b.insert(y+x);a.swap(b);}return a;}
T truth(const T&a,const T&b,Op op){T z;for(auto x:a){if(op==Op::minkowski){for(auto y:b)if(x<=MAX-y)z.insert(x+y);}else if(op==Op::unite||(b.contains(x)==(op==Op::intersect)))z.insert(x);}if(op==Op::unite)z.insert(b.begin(),b.end());return z;}
template<class F> void reject(F f){bool ok=false;try{f();}catch(const std::invalid_argument&){ok=true;}assert(ok);}
int main(){std::mt19937_64 g(0x103ff);std::vector<V>w{{},{0},{MAX},{MAX,1},{MAX-1,2},{1,1,1}};for(int i=0;i<20;++i)w.push_back({g()%100,g()%100,g(),0});S s(w,2048),other(w,2048);std::vector<S::Handle> h;std::vector<T> e;for(size_t i=0;i<w.size();++i){h.push_back(s.operand(i));e.push_back(sums(w[i]));}size_t probes=0;for(int i=0;i<1000;++i){size_t a=g()%w.size(),b=g()%w.size();auto op=Op(g()%4);auto z=s.compose(h[a],h[b],op);auto t=truth(e[a],e[b],op);assert(s.count(z)==(Count{t.size(),false}));for(U x:t){assert(s.query(z,x));++probes;}for(int k=0;k<32;++k){U x=k<16?g()%256:g();assert(s.query(z,x)==t.contains(x));++probes;}if(op!=Op::difference)assert(s.compose(h[b],h[a],op).id==z.id);if(i%17==0)s.clear_cache();}auto x=h[0];for(size_t id:{SIZE_MAX,size_t(1)<<30,size_t(2048)}){auto invalid=x;invalid.id=id;reject([&]{s.compose(invalid,x,Op::unite);});reject([&]{s.compose(x,invalid,Op::intersect);});}reject([&]{s.compose(other.operand(0),x,Op::unite);});reject([&]{s.compose(x,other.operand(0),Op::unite);});reject([&]{s.compose(x,x,Op(255));});S small({{1},{2}},3);auto z=small.compose(small.operand(0),small.operand(1),Op::unite);bool refused=false;try{small.compose(small.operand(0),small.operand(1),Op::minkowski);}catch(const AlgebraResource&){refused=true;}assert(refused);assert(small.count(z)==(Count{3,false}));assert(small.compose(small.operand(0),small.operand(1),Op::unite).id==z.id);std::cout<<probes<<" probes; 1000 mixed operations, eviction, reversed keys, invalid handles, resource refusal PASS\n";}
