#include "token_session.hpp"
#include <cassert>
#include <iostream>
#include <thread>
#include <mutex>
using namespace ascx;
int main(){using S=r104ao::Session<true,true>;r104ao::TokenSpace end(MAX-16);assert(end.reserve(8)==MAX-16);assert(end.reserve(8)==MAX-8);bool refused=false;try{end.reserve(1);}catch(const AlgebraResource&){refused=true;}assert(refused);r104ao::TokenSpace concurrent;std::vector<U> bases;std::mutex mutex;std::vector<std::thread> threads;for(int t=0;t<4;++t)threads.emplace_back([&]{for(int i=0;i<10000;++i){U b=concurrent.reserve(13);std::lock_guard lock(mutex);bases.push_back(b);}});for(auto& t:threads)t.join();std::sort(bases.begin(),bases.end());for(size_t i=0;i<bases.size();++i)assert(bases[i]==1+13*i);S::Handle stale;{S s({{1}},3);stale=s.operand(0);}S s({{2},{3}},5);auto a=s.operand(0);auto reject=[&](S::Handle h){bool ok=false;try{s.count(h);}catch(const std::invalid_argument&){ok=true;}assert(ok);};reject(stale);reject({a.token-1});reject({a.token+2});reject({MAX});reject({0});auto b=s.operand(1);auto z=s.compose(a,b,Op::unite);assert(z.token==a.token+2&&s.count(z)==(Count{3,false}));assert(s.compose(b,a,Op::unite).token==z.token);std::cout<<bases.size()<<" disjoint concurrent token reservations; exhaustion, stale, future and foreign handles PASS\n";}
