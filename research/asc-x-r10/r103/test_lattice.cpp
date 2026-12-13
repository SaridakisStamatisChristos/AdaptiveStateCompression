#include "lattice.hpp"
#include <cassert>
#include <random>
#include <set>
#include <iostream>
using namespace ascx;
using V=std::vector<U>;using T=std::set<U>;
T sums(V w){T a{0};for(auto x:w){T b=a;for(auto y:a)if(y<=MAX-x)b.insert(y+x);a.swap(b);}return a;}
T truth(const T&a,const T&b,Op op){T z;for(auto x:a)if(op==Op::unite||(b.contains(x)==(op==Op::intersect)))z.insert(x);if(op==Op::unite)z.insert(b.begin(),b.end());return z;}
int main(){std::mt19937_64 g(0x103da);size_t probes=0,cases=0,dense=0;for(int t=0;t<1200;++t){U a_step=1+g()%120,b_step=1+g()%120;if(t%9==0){a_step=MAX/2048;b_step=MAX/4096;}V a{a_step,a_step,5*a_step},b{b_step,b_step,7*b_step};for(int i=0;i<5;++i){a.push_back((1+g()%30)*a_step);b.push_back((1+g()%30)*b_step);}if(t%7==0){a.push_back(0);b.push_back(0);}auto A=sums(a),B=sums(b);auto x=r103d::Engine::build(a),y=r103d::Engine::build(b);if(std::string_view(x.kind())=="dense"&&std::string_view(y.kind())=="dense")++dense;for(auto op:{Op::unite,Op::intersect,Op::difference}){auto z=r103d::Engine::compose(x,y,op);auto e=truth(A,B,op);assert(z.count()==(Count{e.size(),false}));for(U v:e){assert(z.query(v));++probes;}for(int k=0;k<32;++k){U v=k%2?g():g()%10000;assert(z.query(v)==e.contains(v));++probes;}auto n=r103d::Engine::compose(z,z,Op::difference);assert(n.count()==(Count{0,false}));auto zz=r103d::Engine::compose(n,z,Op::unite);assert(zz.count()==z.count());for(U v:e)assert(zz.query(v));++cases;}}std::cout<<cases<<" independent Boolean cases; "<<dense<<" dense pairs; "<<probes<<" probes PASS\n";assert(dense>500);}
