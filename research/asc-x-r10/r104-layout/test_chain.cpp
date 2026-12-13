#include "../r104-word/word_session.hpp"
#include "session.hpp"
#include "../r104-word/stride_session.hpp"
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
template<class E> void reject(E f){bool ok=false;try{f();}catch(const std::invalid_argument&){ok=true;}assert(ok);}
template<class E> void refuse(E f){bool ok=false;try{f();}catch(const AlgebraResource&){ok=true;}assert(ok);}
void boundary(){using S=r104layout::Session<true,true>;S s({{1,1,1},{1,3,3},{MAX,MAX,1}},100),foreign({{2}});auto a=s.operand(0),b=s.operand(1);auto z=s.compose(a,b,Op::difference);assert(s.values(z)==V({2}));assert(s.count(z)==(Count{1,false}));auto invalid=a;invalid.id=SIZE_MAX;reject([&]{s.count(invalid);});reject([&]{s.query(foreign.operand(0),0);});reject([&]{s.compose(a,b,Op(255));});refuse([&]{s.values(a,3);});reject([&]{s.witness_plan(z);});s.clear_cache();assert(s.query(z,2));auto ov=s.operand(2);assert(s.values(ov)==V({0,1,MAX}));S small({{1},{2}},3);auto t=small.compose(small.operand(0),small.operand(1),Op::unite);refuse([&]{small.compose(small.operand(0),small.operand(1),Op::minkowski);});assert(small.values(t)==V({0,1,2}));
 V l,r;for(unsigned i=0;i<20;++i){l.push_back(U(1)<<(3*i));r.push_back(U(3)<<(3*i));}S sym({l,r});auto x=sym.operand(0),y=sym.operand(1);auto m=sym.compose(x,y,Op::minkowski);assert(sym.count(m)==(Count{U(1)<<40,false}));assert(sym.query(m,l[19]+r[18]));refuse([&]{sym.values(m);});auto inter=sym.compose(x,y,Op::intersect);assert(sym.values(inter)==V({0}));auto sub=sym.compose(m,x,Op::intersect);assert(sym.count(sub)==sym.count(x));assert(sym.query(sub,l[19])&&!sym.query(sub,r[18]));
 V full;for(unsigned i=0;i<64;++i)full.push_back(U(1)<<i);S max({full});assert(max.count(max.operand(0))==(Count{0,true}));assert(max.query(max.operand(0),MAX));refuse([&]{max.values(max.operand(0));});}
int main(){boundary();std::cout<<test<r104layout::Session<true,true>>()<<" exact AI derived-chain and overflow cases PASS\n";}
