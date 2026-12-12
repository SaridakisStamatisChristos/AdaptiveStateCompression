// Frozen before timing. Independent original-domain workloads; no backend hints.
#include "asc.hpp"
#define asc asc20
#include "history/asc-v2.0(1).hpp"
#undef asc
#define asc asc21
#include "history/ASC-v2.1/asc-v2.1.hpp"
#undef asc
#define asc asc13
#include "history/ASC-v13.0/asc_v130/asc-v13.0.hpp"
#undef asc
#define asc asc14
#include "history/ASC-v14.0/asc_v140/asc-v14.0.hpp"
#undef asc
#include <boost/dynamic_bitset.hpp>
#include <boost/version.hpp>
#include <iostream>
#include <vector>
#include <random>
#include <cmath>
#include <iomanip>
#include <fstream>
#include <string>
#include <cstdlib>
using U=std::uint64_t;using V=std::vector<U>;constexpr U M=~U(0);constexpr U CAP=8ULL<<20;
struct Result{int answer;U peak;}; // 0 no, 1 yes, 2 resource
struct Case{std::string name;V a;U t,cap;int expected,reps;};
// Independent dense engine, descending in-place 64-bit shifts; exact cap.
Result dense(const V&a,U t,U cap){if(!t)return{1,0};U words=t/64+1;if(words>cap/8)return{2,0};V d(words);d[0]=1;U hi=0;
 for(U x:a)if(x&&x<=t){U last=std::min(t,hi+std::min(x,t-hi)),q=x/64,r=x%64;
  for(U i=last/64+1;i-->q;){U z=d[i-q]<<r;if(r&&i>q)z|=d[i-q-1]>>(64-r);d[i]|=z;}
  hi=last;if((d[t/64]>>(t%64))&1)return{1,words*8};}
 return{0,words*8};}
// External Boost.DynamicBitset algorithm adapter, counting both retained and
// temporary bitset payload. Standard allocator metadata is excluded.
struct Track{U cap,live=0,peak=0;};static thread_local Track* track=nullptr;
template<class T>struct CountAlloc{using value_type=T;CountAlloc()=default;template<class S>CountAlloc(const CountAlloc<S>&){}T* allocate(std::size_t n){if(n>(track->cap-track->live)/sizeof(T))throw std::bad_alloc();auto p=std::allocator<T>{}.allocate(n);track->live+=n*sizeof(T);track->peak=std::max(track->peak,track->live);return p;}void deallocate(T*p,std::size_t n){track->live-=n*sizeof(T);std::allocator<T>{}.deallocate(p,n);}template<class S>bool operator==(const CountAlloc<S>&)const{return true;}};
Result boost_dp(const V&a,U t,U cap){if(!t)return{1,0};if(t==M||t/64+1>cap/8)return{2,0};Track b{cap};track=&b;int ans=2;try{boost::dynamic_bitset<U,CountAlloc<U>> d(t+1);d.set(0);ans=0;for(U x:a)if(x&&x<=t){d|=d<<x;if(d.test(t)){ans=1;break;}}}catch(const std::bad_alloc&){ans=2;}if(b.live)std::abort();track=nullptr;return{ans,b.peak};}
Result mitm(const V&a,U t,U cap){if(!t)return{1,0};if(a.size()>42)return{2,0};auto n=a.size()/2;U size=U(1)<<n;if(size>cap/8)return{2,0};V d;d.reserve(size);d.push_back(0);for(std::size_t i=0;i<n;++i){auto len=d.size();for(std::size_t j=0;j<len;++j)if(a[i]<=t-d[j])d.push_back(d[j]+a[i]);}std::sort(d.begin(),d.end());auto search=[&](auto&&self,std::size_t i,U rem)->bool{if(i==a.size())return std::binary_search(d.begin(),d.end(),rem);if(self(self,i+1,rem))return true;return a[i]<=rem&&self(self,i+1,rem-a[i]);};return{search(search,n,t)?1:0,size*8};}
std::vector<Case> cases(){std::mt19937_64 r(0xf20320ac88ULL);std::vector<Case> c;
 auto add=[&](std::string n,V a,U t,int e,int reps=40,U cap=CAP){c.push_back({n,std::move(a),t,cap,e,reps});};
 auto densecase=[&](std::string name,int n,U max,U t,int reps=40){V a;for(int i=0;i<n;++i)a.push_back(1+r()%max);auto e=dense(a,t,CAP).answer;add(name,a,t,e,reps);};
 densecase("small_register",16,50,53,300);densecase("dense_positive",180,200,6000,100);densecase("dense_large",120,10000,500000,8);densecase("dense_out_of_range",120,10000,1000000,8);
 {V a(100,30);add("repeated_positive",a,1500,1,100);add("repeated_negative",a,1501,0,100);}
 {V a;for(int i=0;i<80;++i)a.push_back((1000+r()%100)*1000000000ULL);U t=0;for(int i=0;i<20;++i)t+=a[i];add("large_gcd_positive",a,t,1,60);add("large_gcd_negative",a,t+1,0,60);}
 {V a;for(int i=0;i<32;++i)a.push_back(1000000000000ULL+r()%1000000000000ULL);U t=0;for(int i=0;i<12;++i)t+=a[i];add("wide_random_yes",a,t,1,1);U no=t+1;while(mitm(a,no,CAP).answer!=0)++no;add("wide_random_no",a,no,0,1);}
 {V a;for(unsigned i=0;i<30;++i)a.push_back(U(1)<<(2*i));U t=0;for(unsigned i=0;i<20;i+=2)t|=a[i];add("independent_binary_yes",a,t,1,2);add("independent_binary_no",a,t|2,0,2);}
 {V a(48,1000000000000ULL);a.push_back(1000000000001ULL);a.push_back(1000000000003ULL);add("core_exceptions_yes",a,22000000000004ULL,1,20);add("core_exceptions_no",a,22000000000002ULL,0,20);}
 {V a{M,M-1,3,7,0};add("uint64_boundary_yes",a,M,1,100);add("uint64_boundary_no",a,M-2,0,100);}
 {V a;for(int i=0;i<18;++i)a.push_back(1+r()%1000);U t=1234;add("tight_budget",a,t,dense(a,t,CAP).answer,30,128);}
 return c;}
Result call(unsigned alg,const Case&c){switch(alg){case 0:{asc20::Stats s;auto v=asc20::evaluate(c.a,c.t,c.cap,"auto",s);return{int(v),s.peak};}case 1:{asc21::Stats s;auto v=asc21::evaluate(c.a,c.t,c.cap,"auto",s);return{int(v),s.peak};}case 2:{asc13::Stats s;auto v=asc13::evaluate(c.a,c.t,c.cap,"auto",s);return{int(v),s.peak};}case 3:{asc14::Stats s;auto v=asc14::evaluate(c.a,c.t,c.cap,"auto",s);return{int(v),s.peak};}case 4:{asc::Stats s;auto v=asc::evaluate(c.a,c.t,c.cap,"auto",s);return{int(v),s.peak};}case 5:return dense(c.a,c.t,c.cap);case 6:return boost_dp(c.a,c.t,c.cap);default:return mitm(c.a,c.t,c.cap);}}
int main(int argc,char**argv){auto cs=cases();const char*names[]={"v2.0","v2.1","v13","v14","rc1","dense","boost","mitm"};if(argc>1&&std::string(argv[1])=="dump"){for(auto&c:cs){std::cout<<c.name<<','<<c.t<<','<<c.cap<<','<<c.expected;for(U x:c.a)std::cout<<','<<x;std::cout<<'\n';}return 0;}
 if(argc==3){unsigned alg=std::stoul(argv[1]),i=std::stoul(argv[2]);if(alg>=8||i>=cs.size())return 2;auto r=call(alg,cs[i]);std::cout<<names[alg]<<','<<cs[i].name<<','<<r.answer<<','<<r.peak<<'\n';return 0;}
 std::cout<<"case,n,target,cap,expected,algorithm,answer,peak_payload,batch,ns_per_call\n";volatile int sink=0;
 for(auto&c:cs){for(unsigned a=0;a<8;++a){auto v=call(a,c);if(v.peak>c.cap||(v.answer!=2&&v.answer!=c.expected)){std::cerr<<"MISMATCH "<<c.name<<' '<<names[a]<<' '<<v.answer<<' '<<v.peak<<'\n';return 3;}}
 for(int k=0;k<9;++k){for(unsigned i=0;i<8;++i){unsigned a=(i+k)%8;auto s=std::chrono::steady_clock::now();Result res{};for(int j=0;j<c.reps;++j){res=call(a,c);sink=res.answer;}double ns=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-s).count()/c.reps;std::cout<<c.name<<','<<c.a.size()<<','<<c.t<<','<<c.cap<<','<<c.expected<<','<<names[a]<<','<<res.answer<<','<<res.peak<<','<<k<<','<<std::setprecision(12)<<ns<<'\n';}}
 std::cerr<<"completed "<<c.name<<'\n';}return sink<0;}
