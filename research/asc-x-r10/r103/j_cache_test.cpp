#include "j_cache.hpp"
#include <cassert>
#include <map>
#include <tuple>
#include <iostream>
using namespace ascx;
int main(){for(size_t n=1;n<=12;++n){r103j::PortfolioCache cache(n);std::map<std::tuple<size_t,size_t,unsigned>,size_t> truth;size_t next=0;auto check=[&](size_t a,size_t b,Op op){auto x=a,y=b;if(op!=Op::difference&&y<x)std::swap(x,y);auto key=std::tuple{x,y,unsigned(op)};auto [it,new_]=truth.try_emplace(key,next);if(new_)++next;size_t called=0;auto get=[&]{++called;return it->second;};assert(cache.get(a,b,op,get)==it->second);return called;};for(size_t a=0;a<n;++a)for(size_t b=0;b<n;++b)for(unsigned o=0;o<4;++o)check(a,b,Op(o));for(size_t a=0;a<n;++a)for(size_t b=0;b<n;++b)for(unsigned o=0;o<4;++o){auto calls=check(a,b,Op(o));if(n<=6)assert(!calls);}for(size_t a=n;a<n+20;++a)for(size_t b=0;b<n+20;++b)for(unsigned o=0;o<4;++o)check(a,b,Op(o));for(size_t a=0;a<n;++a)for(size_t b=0;b<n;++b)for(unsigned o=0;o<4;++o){auto calls=check(a,b,Op(o));if(n<=6)assert(!calls);}cache.clear();assert(check(0,0,Op::unite)==1);bool rejected=false;try{cache.get(0,0,Op(255),[]{return 0;});}catch(const std::invalid_argument&){rejected=true;}assert(rejected);}std::cout<<"12 portfolio sizes; canonical keys, derived churn, clear, invalid op PASS; cache bytes "<<sizeof(r103j::PortfolioCache)<<" vs "<<sizeof(r101::PackedCache)<<'\n';}
