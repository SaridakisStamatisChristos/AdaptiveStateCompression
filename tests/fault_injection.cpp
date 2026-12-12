#include "asc/asc.hpp"
#include <cstdlib>
#include <iostream>
#include <vector>
#include <new>
#include <set>
// Inject failures only in actual tracked payload array allocations. This
// standalone test deliberately replaces global array allocation functions.
static thread_local long fail=-1;
void* operator new[](std::size_t n){if(fail==0){throw std::bad_alloc();}if(fail>0)--fail;if(auto p=std::malloc(n?n:1))return p;throw std::bad_alloc();}
void operator delete[](void* p) noexcept{std::free(p);}
void operator delete[](void* p,std::size_t) noexcept{std::free(p);}
using namespace asc;using V=std::vector<U>;static U checks=0,rollbacks=0,success=0;
void req(bool p,const char*m){++checks;if(!p){std::cerr<<m<<" failed "<<checks<<'\n';std::exit(1);}}
std::set<U> oracle(Input w){std::set<U> r{0};for(U x:w){V s;for(U y:r)if(x<=~U(0)-y)s.push_back(x+y);r.insert(s.begin(),s.end());}return r;}
int main(){constexpr U cap=2ULL<<20;V a{4,5,11,23,37,48,90},b{1,2,19,30,39,50};V both=a;both.insert(both.end(),b.begin(),b.end());auto A=oracle(a),B=oracle(b),C=oracle(both);
 for(int i=0;i<40;++i){DecisionIndex d(cap);req(d.build(a),"initial graph");fail=i;bool ok=d.append(b);fail=-1;ok?++success:++rollbacks;req(d.ready()&&d.peak_heap()<=cap,"append lifetime/budget");for(U t=0;t<400;++t)req(d.query(t)==((ok?C:A).contains(t)?Answer::yes:Answer::no),"append rollback semantics");}
 for(int i=0;i<40;++i){AdaptiveSet x(cap),y(cap),d(cap);req(x.build(a)&&y.build(b)&&d.build(a),"initial sets");fail=i;bool ok=d.compose(x,y,SetOp::minkowski);fail=-1;req(d.peak_heap()<=cap&&d.ready()==ok,"compose lifetime/budget");for(U t=0;t<400;++t){req(d.query(t)==(ok?(C.contains(t)?Answer::yes:Answer::no):Answer::resource),"compose result");req(x.query(t)==(A.contains(t)?Answer::yes:Answer::no)&&y.query(t)==(B.contains(t)?Answer::yes:Answer::no),"immutable sources");}}
 for(int i=0;i<24;++i){fail=i;KnowledgeStore s(cap);fail=-1;req(s.peak_heap()<=cap,"constructor budget");if(!s.ready())req(s.live_heap()==0,"partial allocation cleanup");}
 for(int i=0;i<24;++i){ManagedKnowledgeStore s(cap);auto h=s.compile(a);req(s.contains(h),"lease");fail=i;auto k=s.compile(b);fail=-1;req(s.contains(h)&&s.peak_heap()<=cap,"preserve protected root");for(U t=0;t<250;++t){req(s.query(h,t)==(A.contains(t)?Answer::yes:Answer::no),"protected root");if(s.contains(k))req(s.query(k,t)==(B.contains(t)?Answer::yes:Answer::no),"new root");}}
 std::cout<<"fault_checks="<<checks<<" append_rollbacks="<<rollbacks<<" append_commits="<<success<<" mismatches=0\n";
}
