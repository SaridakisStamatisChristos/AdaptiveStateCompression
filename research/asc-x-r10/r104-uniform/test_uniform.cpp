#include "uniform.hpp"
#include <cassert>
#include <random>
#include <set>
#include <iostream>
using namespace ascx;
using V=std::vector<U>;using T=std::set<U>;
T sums(const V&w){T a{0};for(U v:w){T b=a;for(U x:a)if(v<=MAX-x)b.insert(x+v);a.swap(b);}return a;}
T combine(const T&a,const T&b,Op op){T z;for(U x:a){if(op==Op::minkowski){for(U y:b)if(y<=MAX-x)z.insert(x+y);}else if(op==Op::unite||(b.contains(x)==(op==Op::intersect)))z.insert(x);}if(op==Op::unite)z.insert(b.begin(),b.end());return z;}
int main(){std::mt19937_64 g(487991);size_t probes=0, cases=0;for(unsigned width=2;width<=8;++width)for(unsigned n=2;n<=5;++n)for(unsigned trial=0;trial<80;++trial){U max=(U(1)<<width)-1,c=1+g()%(max-1),d=1+g()%(max-c);if(!(c&1)&&!(d&1))continue;unsigned base=g()%(65-n*width);std::vector<V>w(2);for(unsigned i=0;i<n;++i){w[0].push_back(c<<(base+i*width));w[1].push_back(d<<(base+i*width));}for(auto& x:w)std::shuffle(x.begin(),x.end(),g);auto u=r104ad::Uniform::certify(w);assert(u);auto a=sums(w[0]),b=sums(w[1]);for(size_t l=0;l<2;++l)for(size_t r=0;r<2;++r)for(unsigned o=0;o<4;++o){Op op=Op(o);if(!u->supports(l,r,op))continue;auto t=combine(l?b:a,r?b:a,op);assert(u->count(l,r,op)==(Count{t.size(),false}));assert(u->values(l,r,op,4096)==V(t.begin(),t.end()));for(U x:t){assert(u->query(l,r,op,x));++probes;}for(unsigned k=0;k<200;++k){U x=k%2?g():((g()&((U(1)<<(n*width))-1))<<base);assert(u->query(l,r,op,x)==t.contains(x));++probes;}++cases;}}
 std::vector<V> full(1);for(unsigned i=0;i<64;++i)full[0].push_back(U(1)<<i);auto u=r104ad::Uniform::certify(full);assert(u&&u->count(0,0,Op::intersect)==(Count{0,true})&&u->query(0,0,Op::intersect,MAX));assert(!u->supports(0,0,Op::minkowski));assert(!r104ad::Uniform::certify({{1,8,64},{3,24,24}}));assert(!r104ad::Uniform::certify({{1,8,64},{7,56,448}}));assert(!r104ad::Uniform::certify({{1,8,0}}));std::cout<<cases<<" exact uniform digit cases, "<<probes<<" probes PASS\n";}
