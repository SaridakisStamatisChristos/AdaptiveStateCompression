#include <asc/aa.hpp>
#include <asc/diagram.hpp>
int main(){
  asc::aa::Session s({{2,4},{3,6}});
  auto r=s.compose(s.operand(0),s.operand(1),asc::aa::Op::unite);
  return s.query(r,9) && s.count(r).low==6 ? 0 : 1;
}
