#include "portfolio.hpp"
#include <cassert>
#include <iostream>
#include <random>
#include <set>
using namespace ascx;
std::set<U> oracle(const std::vector<U>& w){std::set<U>s{0};for(U x:w){auto t=s;for(U y:s)if(y<=MAX-x)t.insert(y+x);s.swap(t);}return s;}
int main(){std::mt19937_64 g(0xacc51);std::size_t checked=0,accepted=0,refused=0;for(int trial=0;trial<6000;++trial){std::vector<U>w;for(unsigned i=0;i<8;++i){U x=trial%3==0?g()%32:trial%3==1?((g()%8)|1)<<(g()%16):g();w.push_back(x);}auto s=oracle(w);auto p=Portfolio::build(w);assert(p.count()==(Count{static_cast<U>(s.size()),false}));auto b=BlockIndex::build(w);if(b){++accepted;assert(b->count()==p.count());}else ++refused;auto test=[&](U x){bool yes=s.contains(x);assert(p.query(x)==yes);if(b){auto m=b->decode(x);assert(m.has_value()==yes);if(m){U t=0;for(unsigned i=0;i<w.size();++i)if((*m>>i)&1){assert(w[i]<=MAX-t);t+=w[i];}assert(t==x);}}++checked;};for(U x:s)test(x);for(int i=0;i<64;++i)test(i%2?g()%256:g());}
// Block collision within a digit is allowed when numeric sums coincide; residue alias is not.
std::vector<U>w;for(unsigned i=0;i<60;i+=3){w.push_back(U(1)<<i);w.push_back(U(1)<<i);w.push_back(U(3)<<i);}auto b=BlockIndex::build(w);assert(b&&b->blocks()==20&&b->entries()==120);U card=1;for(int i=0;i<20;++i)card*=6;assert(b->count()==(Count{card,false}));for(unsigned i=0;i<10000;++i){U x=0;for(unsigned k=0;k<60;k+=3)x|=(g()%6)<<k;assert(b->query(x));assert(!b->query(x| (U(7)<<60)));}
std::vector<U>powers;for(unsigned i=0;i<64;++i)powers.push_back(U(1)<<i);b=BlockIndex::build(powers);assert(b&&b->count()==(Count{0,true})&&b->decode(MAX)==MAX);assert(Portfolio::build(powers).count()==(Count{0,true}));assert(!BlockIndex::build(std::vector<U>{MAX,1}));assert(!BlockIndex::build(std::vector<U>{1,3,7},BlockLimits{1,100}));
// Forced fallback and full-domain no-wrap checks.
Limits l;l.sparse=0;l.dense_bits=0;l.block.entries=0;auto p=Portfolio::build(std::vector<U>{MAX,2},l);assert(p.count()==(Count{3,false})&&p.query(MAX)&&p.query(2)&&!p.query(1));std::cout<<"randomized oracle probes="<<checked<<" block accepts="<<accepted<<" rejects="<<refused<<" structured probes=20000 full-domain and forced fallback PASS\n";
}
