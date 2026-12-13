#include "stride_session.hpp"
#include <random>
#include <cassert>
#include <set>
#include <iostream>
using namespace ascx;
using V=std::vector<U>;
using T=std::set<U>;
T sums(const V&w){T a{0};for(U v:w){T b=a;for(U x:a)if(v<=MAX-x)b.insert(x+v);a.swap(b);}return a;}
T combine(const T&a,const T&b,Op op){T z;for(U x:a){if(op==Op::minkowski){for(U y:b)if(y<=MAX-x)z.insert(x+y);}else if(op==Op::unite||(b.contains(x)==(op==Op::intersect)))z.insert(x);}if(op==Op::unite)z.insert(b.begin(),b.end());return z;}
template<class E> void reject(E f){bool ok=false;try{f();}catch(const std::invalid_argument&){ok=true;}assert(ok);}
template<class E> void refuse(E f){bool ok=false;try{f();}catch(const AlgebraResource&){ok=true;}assert(ok);}
template<bool Fast> void boundary(){using S=r104aa::Session<Fast,true,true>;S s({{1,1,1},{1,3,3},{MAX,MAX,1}},100),foreign({{2}});auto a=s.operand(0),b=s.operand(1);auto z=s.compose(a,b,Op::difference);assert(s.values(z)==V({2}));assert(s.count(z)==(Count{1,false}));auto invalid=a;invalid.id=SIZE_MAX;reject([&]{s.count(invalid);});reject([&]{s.query(foreign.operand(0),0);});reject([&]{s.compose(a,b,Op(255));});refuse([&]{s.values(a,3);});reject([&]{s.witness_plan(z);});s.clear_cache();assert(s.query(z,2));auto ov=s.operand(2);assert(s.values(ov)==V({0,1,MAX}));S small({{1},{2}},3);auto t=small.compose(small.operand(0),small.operand(1),Op::unite);refuse([&]{small.compose(small.operand(0),small.operand(1),Op::minkowski);});assert(small.values(t)==V({0,1,2}));
 V l,r;for(unsigned i=0;i<20;++i){l.push_back(U(1)<<(3*i));r.push_back(U(3)<<(3*i));}S sym({l,r});auto x=sym.operand(0),y=sym.operand(1);auto m=sym.compose(x,y,Op::minkowski);assert(sym.count(m)==(Count{U(1)<<40,false}));assert(sym.query(m,l[19]+r[18]));refuse([&]{sym.values(m);});auto inter=sym.compose(x,y,Op::intersect);assert(sym.values(inter)==V({0}));auto sub=sym.compose(m,x,Op::intersect);assert(sym.count(sub)==sym.count(x));assert(sym.query(sub,l[19])&&!sym.query(sub,r[18]));
 V full;for(unsigned i=0;i<64;++i)full.push_back(U(1)<<i);S max({full});assert(max.count(max.operand(0))==(Count{0,true}));assert(max.query(max.operand(0),MAX));refuse([&]{max.values(max.operand(0));});}
int main(){using E=r104aa::StrideEngine;std::vector<V> recipes;for(unsigned k=0;k<256;++k){V w;for(unsigned j=0;j<4;++j)w.push_back((k>>(2*j))&3);recipes.push_back(w);}size_t cells=0;for(unsigned scale:{1u,2u,3u,4u,16u,64u})for(unsigned i=0;i<recipes.size();i+=3)for(unsigned j=0;j<recipes.size();j+=5){V a=recipes[i],b=recipes[j];for(auto& x:a)x*=scale;for(auto& x:b)x*=scale==3?5:1;auto ea=E::build(a),eb=E::build(b);auto sa=sums(a),sb=sums(b);for(unsigned o=0;o<4;++o){auto op=Op(o);auto truth=combine(sa,sb,op);auto z=E::compose(ea,eb,op);assert(z.count()==(Count{truth.size(),false}));assert(z.values()==V(truth.begin(),truth.end()));for(U x=0;x<75;++x)assert(z.query(x)==truth.contains(x));++cells;}}boundary<true>();std::cout<<cells<<" exact AP/dense operation cases; V ownership, refusal, derived symbolic conversion, full-domain PASS\n";}
