#include "../r104/unified_session.hpp"
#include "../r104/hot_session.hpp"
#include <cassert>
#include <thread>
#include <vector>
#include <set>
#include <iostream>
// Sessions are single-threaded; only independent instances and the shared
// atomic owner-ID generator are exercised concurrently.
template<class S> void test(){std::vector<std::vector<ascx::U>> owners(8);std::vector<std::thread> threads;for(int i=0;i<8;++i)threads.emplace_back([&,i]{for(int j=0;j<100;++j){S s({{1,2},{3,5}});auto a=s.operand(0),b=s.operand(1);owners[i].push_back(a.owner);auto r=s.compose(a,b,ascx::Op::minkowski);assert(s.query(r,11)&&!s.query(r,12));}});for(auto& t:threads)t.join();std::set<ascx::U> ids;for(auto& v:owners)for(auto x:v)assert(ids.insert(x).second);assert(ids.size()==800);}
int main(){test<ascx::r104::NSession>();test<ascx::r104p::Session>();std::cout<<"1600 independent concurrent session identities PASS\n";}
