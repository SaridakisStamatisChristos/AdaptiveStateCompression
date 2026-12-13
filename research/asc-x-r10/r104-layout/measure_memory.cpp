// Single-threaded C++ allocation payload accounting. Not an allocator/RSS bound.
#include "../r104/unified_session.hpp"
#include "../r104-inline-cache/session.hpp"
#include "session.hpp"
#include "../r104-direct-publication/session.hpp"
#include "../r104/session.hpp"
#include "../r104/hot_session.hpp"
#include "../r103/j_combined.hpp"
#include "../r103/lifecycle.hpp"
#include <cstdlib>
#include <new>
#include <iostream>
#include <limits>
#include <cstddef>
namespace mem {
struct Totals {size_t live=0,peak=0,cumulative=0,allocations=0;};
thread_local Totals t;thread_local bool enabled=false;
struct Header{void* raw;size_t bytes;bool tracked;};
void* allocate(size_t n,size_t align){n=n?n:1;align=std::max({align,alignof(Header),alignof(std::max_align_t)});if(n>SIZE_MAX-sizeof(Header)-align)throw std::bad_alloc();void* raw=std::malloc(n+sizeof(Header)+align);if(!raw)throw std::bad_alloc();auto start=reinterpret_cast<uintptr_t>(raw)+sizeof(Header);auto addr=(start+align-1)&~uintptr_t(align-1);auto* h=reinterpret_cast<Header*>(addr)-1;*h={raw,n,enabled};if(enabled){t.live+=n;t.peak=std::max(t.peak,t.live);t.cumulative+=n;++t.allocations;}return reinterpret_cast<void*>(addr);}
void release(void* p)noexcept{if(!p)return;auto* h=reinterpret_cast<Header*>(p)-1;if(h->tracked){if(t.live<h->bytes)std::abort();t.live-=h->bytes;}std::free(h->raw);}
}
void* operator new(size_t n){return mem::allocate(n,alignof(std::max_align_t));}void* operator new[](size_t n){return ::operator new(n);}void* operator new(size_t n,std::align_val_t a){return mem::allocate(n,size_t(a));}void* operator new[](size_t n,std::align_val_t a){return ::operator new(n,a);}
void operator delete(void* p)noexcept{mem::release(p);}void operator delete[](void* p)noexcept{mem::release(p);}void operator delete(void* p,size_t)noexcept{mem::release(p);}void operator delete[](void* p,size_t)noexcept{mem::release(p);}void operator delete(void* p,std::align_val_t)noexcept{mem::release(p);}void operator delete[](void* p,std::align_val_t)noexcept{mem::release(p);}void operator delete(void* p,size_t,std::align_val_t)noexcept{mem::release(p);}void operator delete[](void* p,size_t,std::align_val_t)noexcept{mem::release(p);}
using namespace ascx;
void reset(){if(mem::t.live)std::abort();mem::t={};mem::enabled=true;}
template<class S> void test(const char* policy,const std::vector<std::vector<U>>& w,unsigned family){size_t construct,retained,cleared,refused,peak,allocations,cumulative;bool refusal=false;reset();{S s(w,8);construct=mem::t.live;auto a=s.operand(0),b=s.operand(1),c=s.operand(2);auto d=s.compose(a,b,Op::unite);auto e=s.compose(a,b,Op::intersect);auto f=s.compose(a,b,Op::difference);auto g=s.compose(a,b,Op::minkowski);auto h=s.compose(d,c,Op::unite);(void)e;(void)f;(void)g;(void)h;retained=mem::t.live;s.clear_cache();cleared=mem::t.live;try{(void)s.compose(b,c,Op::difference);}catch(const AlgebraResource&){refusal=true;}refused=mem::t.live;peak=mem::t.peak;allocations=mem::t.allocations;cumulative=mem::t.cumulative;}mem::enabled=false;if(mem::t.live||!refusal)throw std::runtime_error("lifetime or refusal");std::cout<<family<<','<<policy<<','<<sizeof(S)<<','<<construct<<','<<retained<<','<<cleared<<','<<refused<<','<<peak<<','<<allocations<<','<<cumulative<<','<<mem::t.live<<'\n';}
int main(){std::cout<<"family,policy,object_bytes,construction_retained,after_operations,after_clear,after_refusal,peak_payload,allocations,cumulative_payload,after_destruction\n";for(unsigned f=0;f<3;++f){std::vector<std::vector<U>>w(3);for(unsigned j=0;j<3;++j)for(unsigned i=0;i<8;++i)w[j].push_back(f==0?1+i+j:f==1?(U(1)<<(3*i))*(j+1):(U(1)<<(i+24))+(i+1)*(j+1));test<r102::Session>("r102",w,f);test<r103i::Session>("i",w,f);test<r103j::Session>("j",w,f);test<r104::LSession>("l",w,f);test<r104::NSession>("n",w,f);test<r104p::Session>("p",w,f);test<r104ah::Session>("ah",w,f);test<r104ai::Session>("ai",w,f);test<r104layout::Session<false,false>>("aj",w,f);test<r104layout::Session<true,false>>("ak",w,f);test<r104layout::Session<true,true>>("al",w,f);}}
