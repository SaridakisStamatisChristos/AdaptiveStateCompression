// Linux-only supplementary qualification: exercise the formerly nested
// 32 KiB sorting arrays on a 64 KiB pthread stack.
#include "asc/asc.hpp"
#include <pthread.h>
#include <vector>
#include <iostream>
using namespace asc;
struct Context {Input weights;bool passed=false;};
void* run(void* opaque){
    auto& c=*static_cast<Context*>(opaque);constexpr U cap=64ULL<<20;
    KnowledgeStore::Config cfg;cfg.symbolic.max_items=5000;
    KnowledgeStore store(cap,cfg);auto h=store.compile(c.weights);
    AdaptiveSet set(cap,{5000,262144});
    c.passed=store.contains(h)&&store.query(h,4200)==Answer::yes&&store.query(h,4201)==Answer::no
        &&set.build(c.weights)&&set.query(4200)==Answer::yes&&store.peak_heap()<=cap&&set.peak_heap()<=cap;
    return nullptr;
}
int main(){
    std::vector<U> weights(4200,1);Context c{weights};pthread_attr_t attr;pthread_t worker;
    if(pthread_attr_init(&attr))return 1;
    if(pthread_attr_setstacksize(&attr,64ULL<<10)){pthread_attr_destroy(&attr);return 2;}
    int rc=pthread_create(&worker,&attr,run,&c);pthread_attr_destroy(&attr);
    if(rc||pthread_join(worker,nullptr)||!c.passed)return 3;
    std::cout<<"stack_bytes=65536 items=4200 store_and_adaptive_build=PASS\n";
}
