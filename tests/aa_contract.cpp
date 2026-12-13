#include <asc/aa.hpp>
#include <asc/diagram.hpp>
#include <cassert>
#include <iostream>
#include <vector>
#include <type_traits>
using namespace asc::aa;
static_assert(std::is_same_v<Session,::ascx::r104aa::Session<true,true,true>>);
int main(){
  Session s({{2,4},{3,6}});
  auto a=s.operand(0),b=s.operand(1);
  auto u=s.compose(a,b,Op::unite),i=s.compose(a,b,Op::intersect);
  auto d=s.compose(a,b,Op::difference),m=s.compose(a,b,Op::minkowski);
  assert(s.values(u)==std::vector<U>({0,2,3,4,6,9}));
  assert(s.values(i)==std::vector<U>({0,6}));
  assert(s.values(d)==std::vector<U>({2,4}));
  assert(s.values(m)==std::vector<U>({0,2,3,4,5,6,7,8,9,10,11,12,13,15}));
  assert(s.count(u)==(Count{6,false}) && s.query(u,9) && !s.query(u,5));
  assert(s.count(s.compose(u,i,Op::difference))==(Count{4,false}));
  auto w=s.witness_plan(a).witness(6); assert(w && w->size()==2 && (*w)[0]==0 && (*w)[1]==1);
  auto sp=s.split_plan(a,b).split(11); assert(sp && sp->first+sp->second==11 && s.query(a,sp->first) && s.query(b,sp->second));
  auto next=s.appended(a,8); assert(next.query(next.operand(0),14) && !s.query(a,14));
  s.clear_cache(); assert(s.values(m)==std::vector<U>({0,2,3,4,5,6,7,8,9,10,11,12,13,15}));
  std::cout<<"AA public API, legacy symbolic coexistence, same-session lifecycle PASS\n";
}
