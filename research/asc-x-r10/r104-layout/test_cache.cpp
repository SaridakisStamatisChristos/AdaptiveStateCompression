#include "cache.hpp"
#include "../r104/hot_cache.hpp"
#include <cassert>
#include <random>
#include <map>
#include <tuple>
#include <iostream>
using namespace ascx;
int main(){size_t probes=0;std::mt19937_64 g(0x10448231);for(size_t n:{size_t(3),size_t(6),size_t(12)})for(size_t limit:{size_t(1024),size_t(100000),size_t(1)<<25,(size_t(1)<<30)-1}){
 r104layoutcache::PublishCache<true> p(n,limit);r104::HotCache<true> baseline(n,limit);std::map<std::tuple<size_t,size_t,unsigned>,size_t> truth;
 auto step=[&](size_t a,size_t b,Op op){size_t x=a,y=b;if(op!=Op::difference&&y<x)std::swap(x,y);auto key=std::tuple{x,y,unsigned(op)};auto [it,new_]=truth.try_emplace(key,0);if(new_)it->second=g()%limit;size_t expected=it->second;auto hit=p.probe_valid(a,b,op),old=baseline.probe_valid(a,b,op);assert(hit==old);if(hit)assert(hit-1==expected);else{p.publish_valid(a,b,op,expected);assert(baseline.get(a,b,op,[&]{return expected;})==expected);}assert(p.probe_valid(a,b,op)==expected+1);if(op!=Op::difference)assert(p.probe_valid(b,a,op)==expected+1);++probes;};
 for(size_t a=0;a<n;++a)for(size_t b=0;b<n;++b)for(unsigned o=0;o<4;++o)step(a,b,Op(o));
 for(size_t i=0;i<100000;++i){size_t a=i%3==0?g()%n:i%3==1?limit-1-g()%16:g()%limit,b=i%5==0?g()%n:i%5==1?limit-1-g()%16:g()%limit;auto op=Op(g()%4);step(a,b,op);if(i%3==0)step(a,b,op);if(i%17==0)step(b,a,op);if(i%173==0){p.clear();baseline.clear();assert(!p.probe_valid(a,b,op));}}
 }std::cout<<probes<<" exact publication probes, original/derived/wide modes, clear/eviction and reverse keys PASS; cache bytes "<<sizeof(r104layoutcache::PublishCache<true>)<<" / "<<sizeof(r104::HotCache<true>)<<'\n';}
