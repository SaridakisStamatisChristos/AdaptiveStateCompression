// Separate diagnostic: forced conversion of certified exact views to disjoint boxes.
// Same frozen R9.1 seeds; not a new independent holdout. No native timing claim.
#include "view.hpp"
#include "../lifecycle/algebra_lib.hpp"
int main(){using namespace ascx;using namespace r9b;std::cout<<"family,op,seed,rep,status,conversion_us,boxes\n";for(unsigned f=0;f<7;++f)for(unsigned o=0;o<4;++o)for(unsigned seed:{1217,1321,1429}){auto op=static_cast<Op>(o);auto c=create(f,seed,op);r9::ViewPlan p({c.w.begin(),c.w.end()});for(unsigned rep=0;rep<10;++rep){auto z=p.compose(0,1,op);auto t=Clock::now();auto m=z.materialize();double elapsed=us(t);std::cout<<f<<','<<o<<','<<seed<<','<<rep<<',';if(!m){std::cout<<"not_applicable,,\n";continue;}verify([&](U x){return m->query(x);},wide(m->count()),c.first);std::cout<<"exact,"<<elapsed<<','<<m->boxes()<<'\n';}}}
