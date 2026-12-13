#include "cert_combined.hpp"
#include <cassert>
#include <set>
#include <random>
#include <iostream>
using namespace ascx;using V=std::vector<U>;using T=std::set<U>;
T sums(const V&w){T a{0};for(U x:w){T b=a;for(U y:a)if(y<=MAX-x)b.insert(x+y);a.swap(b);}return a;}
T truth(const T&a,const T&b,Op op){T z;for(U x:a){if(op==Op::minkowski){for(U y:b)if(x<=MAX-y)z.insert(x+y);}else if(op==Op::unite||(b.contains(x)==(op==Op::intersect)))z.insert(x);}if(op==Op::unite)z.insert(b.begin(),b.end());return z;}
int main(){std::mt19937_64 g(0x103ff7);size_t cases=0,probes=0,fallback=0,symbolic=0;for(int t=0;t<100;++t){unsigned n=2+g()%8,blocks=2+g()%5;std::vector<V>w(n);for(unsigned i=0;i<n;++i)for(unsigned j=0;j<blocks;++j){U x=g()%4;w[i].push_back(x<<(6*j));}if(t%7==0)w[1]=w[0];r103f::ViewPlan p(w);if(p.symbolic()){++symbolic;if(n>8)++fallback;}std::vector<T>a;for(auto& x:w)a.push_back(sums(x));for(unsigned i=0;i<n;++i)for(unsigned j=0;j<n;++j)for(auto op:{Op::unite,Op::intersect,Op::difference,Op::minkowski}){auto z=p.compose(i,j,op);auto e=truth(a[i],a[j],op);assert(z.count()==(Count{e.size(),false}));for(U v:e){assert(z.query(v));++probes;}for(int k=0;k<16;++k){U x=k%2?g():g()%(U(1)<<(6*blocks));assert(z.query(x)==e.contains(x));++probes;}if(auto mat=z.materialize()){auto vals=mat->values(262144);assert(T(vals.begin(),vals.end())==e);}++cases;}}assert(symbolic>50&&fallback>0);std::cout<<cases<<" product cases; "<<probes<<" independent probes; "<<symbolic<<" symbolic plans; "<<fallback<<" >8-operand fallback plans PASS\n";}
