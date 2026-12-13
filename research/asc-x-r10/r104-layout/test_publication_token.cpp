#include "token_session.hpp"
#include <cassert>
#include <iostream>
using namespace ascx;
int main(){using S=r104ao::Session<true,true>;using V=std::vector<U>;size_t n=0;
 for(size_t limit:{size_t(3),size_t(8),size_t(9),size_t(17),size_t(33),size_t(65),size_t(129),size_t(257)}){
  S s({{1,2},{2,4},{3,6}},limit);auto a=s.operand(0),b=s.operand(1);std::vector<S::Handle> results;
  for(size_t i=3;i<limit;++i){s.clear_cache();auto z=s.compose(a,b,Op::unite);assert(z.token==a.token+i);assert(s.count(z)==(Count{6,false}));assert(s.values(z)==V({0,1,2,3,4,6}));assert(s.compose(b,a,Op::unite).token==z.token);results.push_back(z);++n;}
  s.clear_cache();bool refused=false;try{s.compose(a,b,Op::difference);}catch(const AlgebraResource&){refused=true;}assert(refused);
  for(auto z:results){assert(s.values(z)==V({0,1,2,3,4,6}));assert(s.query(z,6)&&!s.query(z,5));++n;}
  assert(s.count(a)==(Count{4,false}));assert(s.count(b)==(Count{4,false}));assert(s.compose(a,a,Op::intersect).token==a.token);
 }
 V a,b;for(unsigned i=0;i<31;++i){a.push_back(U(1)<<(2*i));b.push_back(U(2)<<(2*i));}S s({a,b});auto z=s.compose(s.operand(0),s.operand(1),Op::minkowski);assert(s.count(z)==(Count{U(1)<<62,false}));bool refused=false;try{s.values(z,SIZE_MAX);}catch(const AlgebraResource&){refused=true;}assert(refused);assert(s.query(z,(U(1)<<62)-1));++n;
 std::cout<<n<<" exact publication, growth, cache-clear, capacity and materialization cases PASS\n";
}
