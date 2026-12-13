#include "session.hpp"
#include "../r104-uniform/session.hpp"
#include <chrono>
#include <iostream>
#include <random>
#include <sys/resource.h>
#include <memory>
using namespace ascx;
using Clock=std::chrono::steady_clock;
using V=std::vector<U>;
struct Faults {long minor,major,vol,invol;};
Faults faults(){rusage r{};getrusage(RUSAGE_SELF,&r);return {r.ru_minflt,r.ru_majflt,r.ru_nvcsw,r.ru_nivcsw};}
struct Measurement{double ns;long minor,major,vol,invol;};
template<class F> Measurement measure(F fn,size_t n){auto a=faults();auto t=Clock::now();fn();auto e=Clock::now();auto b=faults();return {std::chrono::duration<double,std::nano>(e-t).count()/n,b.minor-a.minor,b.major-a.major,b.vol-a.vol,b.invol-a.invol};}
void print(Measurement m){std::cout<<','<<m.ns<<','<<m.minor<<','<<m.major<<','<<m.vol<<','<<m.invol;}
Count oracle(unsigned n,Op o){return {o==Op::unite?(U(1)<<(n+1))-1:o==Op::intersect?1:o==Op::difference?(U(1)<<n)-1:U(1)<<(2*n),false};}
bool member(U v,unsigned n,U side,Op op){if(v>>(n*3))return false;bool l=true,r=true,m=true;for(unsigned i=0;i<n;++i){U d=(v>>(3*i))&7;l&=d==0||d==1;r&=d==0||d==side;m&=d==0||d==1||d==side||d==side+1;}return op==Op::unite?l||r:op==Op::intersect?l&&r:op==Op::difference?l&&!r:m;}
template<class S> void run(unsigned seed,unsigned rep,Op op,size_t n,const char* policy){unsigned d=19+seed%3;U side=2+seed%2;std::vector<V>w(3);for(unsigned i=0;i<d;++i)for(unsigned j=0;j<3;++j)w[j].push_back((j==0?1:j==1?side:5-side)<<(3*i));std::vector<std::unique_ptr<S>> v;v.reserve(n);using H=typename S::Handle;std::vector<H>a(n),b(n),c(n),first(n),changed(n);auto setup=measure([&]{for(size_t i=0;i<n;++i){v.push_back(std::make_unique<S>(w));a[i]=v[i]->operand(0);b[i]=v[i]->operand(1);c[i]=v[i]->operand(2);}},n);auto f=measure([&]{for(size_t i=0;i<n;++i){first[i]=v[i]->compose(a[i],b[i],op);asm volatile("" : : "g"(&first[i]) : "memory");}},n);auto repeat=measure([&]{for(size_t i=0;i<n;++i)for(int k=0;k<32;++k){auto z=v[i]->compose(a[i],b[i],op);asm volatile("" : : "g"(&z) : "memory");}},n*32);auto ch=measure([&]{for(size_t i=0;i<n;++i){changed[i]=v[i]->compose(a[i],c[i],op);asm volatile("" : : "g"(&changed[i]) : "memory");}},n);std::mt19937_64 g(seed+rep);for(size_t i=0;i<n;++i){if(v[i]->count(first[i])!=oracle(d,op)||v[i]->count(changed[i])!=oracle(d,op))throw std::runtime_error("count");for(int k=0;k<64;++k){U t=g();if(k%2){t=0;for(unsigned j=0;j<d;++j)t|=(g()%5)<<(3*j);}if(v[i]->query(first[i],t)!=member(t,d,side,op)||v[i]->query(changed[i],t)!=member(t,d,5-side,op))throw std::runtime_error("membership");}}std::cout<<seed<<','<<rep<<','<<unsigned(op)<<','<<n<<','<<policy;print(setup);print(f);print(repeat);print(ch);std::cout<<'\n';}
int main(int argc,char**argv){if(argc==5){unsigned seed=std::stoul(argv[1]);Op op=Op(std::stoul(argv[2]));size_t n=std::stoul(argv[3]);if(std::string(argv[4])=="ad")run<r104ad::Session>(seed,0,op,n,"ad");else run<r104af::Session>(seed,0,op,n,"af");return 0;}std::mt19937 g(49001);for(unsigned seed:{49001,49007,49013,49019})for(unsigned rep=0;rep<7;++rep)for(unsigned o=0;o<4;++o)for(size_t n:{size_t(1),size_t(512)}){if(g()%2){run<r104ad::Session>(seed,rep,Op(o),n,"ad");run<r104af::Session>(seed,rep,Op(o),n,"af");}else{run<r104af::Session>(seed,rep,Op(o),n,"af");run<r104ad::Session>(seed,rep,Op(o),n,"ad");}}}
