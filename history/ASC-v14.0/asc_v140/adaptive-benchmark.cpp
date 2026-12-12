#include "asc-v14.0.hpp"
#define asc asc13
#include "asc-v13.0.hpp"
#undef asc
#include <iostream>
#include <vector>
#include <random>
#include <iomanip>
#include <cstdlib>
using U=asc::U;using V=std::vector<U>;constexpr U cap=64ULL<<20;volatile U sink=0;
void req(bool b){if(!b)std::abort();}
template<class F>double time(F f,int reps){auto start=std::chrono::steady_clock::now();for(int i=0;i<reps;++i)sink=f();return std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count()/reps;}
template<class F,class G>std::pair<double,double> paired(F a,G b,int reps){sink=a();sink=b();std::array<double,7>x{},y{};for(unsigned i=0;i<7;++i)if(i%2){y[i]=time(b,reps);x[i]=time(a,reps);}else{x[i]=time(a,reps);y[i]=time(b,reps);}std::sort(x.begin(),x.end());std::sort(y.begin(),y.end());return{x[3],y[3]};}
void row(const char* name,std::pair<double,double> t,U m1,U m2){std::cout<<name<<','<<t.first<<','<<t.second<<','<<t.first/t.second<<','<<m1<<','<<m2<<'\n';}
int main(){std::cout<<std::setprecision(9)<<"workload,baseline_us,candidate_us,speedup,baseline_result_heap,candidate_result_heap\n";std::mt19937_64 rng(1402026);
 for(unsigned k=0;k<4;++k){V a,b;const char* names[]={"same_lattice_sum","cross_lattice_sum","cross_lattice_intersection","sparse_union"};if(k<3){for(unsigned i=0;i<1000;++i){a.push_back(6);b.push_back(k==0?6:12);}}else{for(unsigned i=0;i<8;++i){a.push_back(1000000000ULL+rng()%1000000);b.push_back(1000000000ULL+rng()%1000000);}}
  auto op=k==2?asc::SetOp::intersect:k==3?asc::SetOp::unite:asc::SetOp::minkowski;auto oldop=static_cast<asc13::SetOp>(static_cast<int>(op));asc13::DecisionIndex x(cap),y(cap),old(cap);asc::AdaptiveSet u(cap),v(cap),now(cap);req(x.build(a)&&y.build(b)&&u.build(a)&&v.build(b));req(old.compose(x,y,oldop)&&now.compose(u,v,op));V targets(256);for(auto& t:targets)t=k<3?rng()%20000:rng()%10000000000ULL;targets[0]=0;targets[1]=a[0];targets[2]=b[0];targets[3]=a[0]+b[0];for(U t:targets){auto p=old.query(t);req(int(p)==int(now.query(t)));if(k<3){bool expected=k==2?t<=6000&&t%12==0:t<=(k==0?12000:18000)&&t%6==0;req((p==asc13::Answer::yes)==expected);}}
  auto query_old=[&](auto& o){U s=0;for(U t:targets)s+=o.query(t)==asc13::Answer::yes;return s;};auto query_new=[&](auto& o){U s=0;for(U t:targets)s+=o.query(t)==asc::Answer::yes;return s;};
  auto m1=old.live_heap(),m2=now.live_heap();auto reuse=paired([&]{req(old.compose(x,y,oldop));return query_old(old);},[&]{req(now.compose(u,v,op));return query_new(now);},k==3?5:50);row(names[k],reuse,m1,m2);
  auto cold=paired([&]{asc13::DecisionIndex a1(cap),b1(cap),c1(cap);req(a1.build(a)&&b1.build(b)&&c1.compose(a1,b1,oldop));return query_old(c1);},[&]{asc::AdaptiveSet a1(cap),b1(cap),c1(cap);req(a1.build(a)&&b1.build(b)&&c1.compose(a1,b1,op));return query_new(c1);},k==3?3:20);std::string name=std::string(names[k])+"_cold";row(name.c_str(),cold,m1,m2);
 }
 for(unsigned k=0;k<3;++k){V a;const char* names[]={"dense_cold_vs_superindex","wide_sparse_cold_vs_superindex","bridge_cold_vs_superindex"};if(k==0)for(U i=0;i<1000;++i)a.push_back(1+rng()%100);if(k==1)for(U i=0;i<10;++i)a.push_back(1000000000000ULL+rng()%1000000);if(k==2){for(unsigned i=0;i<20;++i)a.push_back(1ULL<<(2*i));a.push_back((1ULL<<39)|1);}
  asc13::SuperIndex old(cap);asc::AdaptiveSet now(cap);req(old.build(a)&&now.build(a));V t(256);U sum=std::accumulate(a.begin(),a.end(),U(0));for(U& x:t)x=rng()%(sum+1);for(unsigned i=0;i<64;i++){t[i]=0;for(U x:a)if(rng()%2)t[i]+=x;}for(U x:t)req(int(old.query(x))==int(now.query(x)));
  auto f=[&]{asc13::SuperIndex q(cap);req(q.build(a));U r=0;for(U x:t)r+=q.query(x)==asc13::Answer::yes;return r;};auto g=[&]{asc::AdaptiveSet q(cap);req(q.build(a));U r=0;for(U x:t)r+=q.query(x)==asc::Answer::yes;return r;};row(names[k],paired(f,g,20),old.live_heap(),now.live_heap());
 }
 {V a;for(unsigned i=0;i<20;++i)a.push_back(1ULL<<(2*i));a.push_back((1ULL<<39)|1);asc::AdaptiveSet q(cap);req(q.build(a));V t(1<<20);for(auto& x:t)x=rng()&((1ULL<<40)-1);std::vector<asc::Answer> out(t.size()),parallel(t.size());req(q.query_batch(t,out,1)&&q.query_batch(t,parallel,4)&&out==parallel);auto r=paired([&]{req(q.query_batch(t,out,1));return U(out[0]);},[&]{req(q.query_batch(t,parallel,4));return U(parallel[0]);},2);row("parallel_queries_1_vs_4_workers",r,q.live_heap(),q.live_heap());}
 {V a,b;for(U i=0;i<18;i++){a.push_back(1ULL<<(2*i));b.push_back(1ULL<<(2*i+1));}a.push_back((1ULL<<37)|1);b.push_back((1ULL<<36)|2);asc::AdaptiveSet x(cap),y(cap);asc::AdaptiveSet::Policy p;p.max_runs=0;req(x.build(a,p)&&y.build(b,p));std::array<std::unique_ptr<asc::AdaptiveSet>,8> dst;std::array<asc::AdaptiveSet::ComposeJob,8> jobs;std::array<std::uint8_t,8> status{};for(unsigned i=0;i<8;i++){dst[i]=std::make_unique<asc::AdaptiveSet>(cap);jobs[i]={&x,&y,dst[i].get(),asc::SetOp::minkowski};}auto run=[&](unsigned workers){req(asc::AdaptiveSet::compose_batch(jobs,status,8*cap,workers));for(auto v:status)req(v);return U(dst[0]->query(0)==asc::Answer::yes);};run(1);V t(256);for(auto& u:t)u=rng()&((1ULL<<38)-1);std::vector<asc::Answer> expected;for(U u:t)expected.push_back(dst[0]->query(u));run(4);for(auto& q:dst)for(U i=0;i<t.size();i++)req(q->query(t[i])==expected[i]);auto r=paired([&]{return run(1);},[&]{return run(4);},3);U mem=0;for(auto& q:dst)mem+=q->live_heap();row("parallel_composition_1_vs_4_workers",r,mem,mem);}

}
