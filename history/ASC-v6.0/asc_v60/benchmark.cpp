#include "asc-v6.0.hpp"
#define asc asc50
#include "asc-v5.0.hpp"
#undef asc
#include <iostream>
#include <vector>
#include <random>
#include <iomanip>
#include <string>
#include <algorithm>
using U=asc::U; using V=std::vector<U>;
struct Case{std::string name; V a; U t;int reps;U cap=64ULL<<20;int expected=-1;};
volatile unsigned sink=0;
template<class F> double measure(F f,int reps){auto st=std::chrono::steady_clock::now();for(int i=0;i<reps;i++)sink=unsigned(f());auto en=std::chrono::steady_clock::now();return std::chrono::duration<double,std::micro>(en-st).count()/reps;}
template<class F,class G> std::pair<double,double> paired(F f,G g,int reps){sink=unsigned(f());sink=unsigned(g());std::vector<double>x,y;for(int i=0;i<9;i++){if(i%2){y.push_back(measure(g,reps));x.push_back(measure(f,reps));}else{x.push_back(measure(f,reps));y.push_back(measure(g,reps));}}std::sort(x.begin(),x.end());std::sort(y.begin(),y.end());return{x[4],y[4]};}
int main(){std::mt19937_64 rng(424242);std::vector<Case> cs;V a;
for(int i=0;i<200;i++)a.push_back(1000000+rng()%1000);cs.push_back({"clustered",a,20010000,100});a.clear();
for(int i=0;i<1000;i++)a.push_back(1+rng()%1000);cs.push_back({"uniform",a,240000,300});cs.push_back({"small_dense",a,4000,3000});cs.push_back({"easy",a,1100,3000});a.clear();
for(int i=0;i<500;i++)a.push_back(100000*(1+rng()%100));cs.push_back({"gcd_negative",a,20000001,1000});a.clear();
for(int i=0;i<28;i++)a.push_back(1000000000000ULL+(rng()%1000000000000ULL));cs.push_back({"wide_small_n",a,12000000000001ULL,3});a.clear();
for(int i=0;i<75;i++)a.push_back(1+rng()%30000);cs.push_back({"ambiguous",a,500000,200});cs.push_back({"probe_candidate",a,55000,200});a.clear();
for(int i=0;i<20;i++)a.push_back(10000000+(rng()%5000000));cs.push_back({"wide_20",a,100000000,20});
a.clear();for(int i=0;i<180;i++)a.push_back((1+rng()%16)*(1ULL<<40)+rng()%31);cs.push_back({"radix_positive_yes",a,a[0]+a[3]+a[7]+a[12]+a[19],20});cs.push_back({"radix_positive_no",a,35*(1ULL<<40)+50000,20});
a.clear();for(int i=0;i<180;i++)a.push_back((1+rng()%16)*1000000000000ULL+(rng()%101)-50);cs.push_back({"radix_signed_yes",a,a[0]+a[3]+a[7]+a[12]+a[19],20});cs.push_back({"radix_signed_no",a,35*1000000000000ULL+50000,20});
a.clear();for(int i=0;i<5000;i++)a.push_back(i%3==0?10007:i%3==1?10009:10037);cs.push_back({"duplicates",a,13333337,1});
a.clear();for(int i=0;i<34;i++)a.push_back(1000000000000ULL+rng()%1000000000000ULL);cs.push_back({"mitm34_negative",a,25000000000001ULL,3});
a.clear();for(int i=0;i<10000;i++)a.push_back(1+rng()%25);cs.push_back({"register_small",a,53,3000});
a.clear();for(int i=0;i<60;i++)a.push_back(1ULL<<i);cs.push_back({"superincreasing",a,(1ULL<<59)+(1ULL<<58)+123456789,20});
a.clear();for(int i=0;i<100;i++)a.push_back(1000000000ULL+(rng()%10)*64);a.push_back(1000000001ULL);cs.push_back({"residue_negative",a,3000000032ULL,20});
a.clear();for(int i=0;i<2000;++i)a.push_back(i%2?1000000007ULL:1000000009ULL);cs.push_back({"two_values_yes",a,1000000007ULL*333+1000000009ULL*217,1});cs.push_back({"two_values_no",a,550000000001ULL,1});
a.clear();for(int i=0;i<120;++i)a.push_back((1+rng()%1000)*1000000007ULL);a.push_back(987654321ULL);cs.push_back({"congruence_outlier",a,1000000007ULL*900+12345,1});
a.clear();for(int i=0;i<200;++i)a.push_back(800000000000ULL+rng()%300000000000ULL);cs.push_back({"pair_negative",a,2000000000001ULL,1});cs.push_back({"pair_positive",a,a[17]+a[155],1});
a.clear();for(int i=0;i<80;++i)a.push_back(600000000000ULL+rng()%400000000000ULL);cs.push_back({"triple_negative",a,2300000000001ULL,1});
a.clear();for(int i=0;i<120;++i)a.push_back(23456789019ULL+(1+rng()%100)*100000000003ULL);cs.push_back({"affine_positive",a,a[0]+a[1]+a[2]+a[3]+a[4]+a[5],1});cs.push_back({"affine_negative",a,a[0]+a[1]+a[2]+a[3]+a[4]+a[5]+1,1});
a.clear();for(int i=0;i<100;++i)a.push_back(i%4==0?1000000007ULL:i%4==1?1000000009ULL:i%4==2?1000000033ULL:1000000087ULL);cs.push_back({"four_counts",a,1000000007ULL*5+1000000009ULL*9+1000000033ULL*7+1000000087ULL*3,1});
a.clear();for(int i=0;i<120;++i)a.push_back((10000000+rng()%1000000)*63);for(int i=0;i<4;++i)a.push_back((10000000+rng()%1000000)*63+1);cs.push_back({"mod63_negative",a,30000000001ULL,1});
// Shared-residue exceptions (multiple compatible subsets), not unique peeling.
a.clear();for(int i=0;i<100;++i)a.push_back((100+rng()%1000)*1000000007ULL);for(int i=0;i<10;++i)a.push_back((100+rng()%1000)*1000000007ULL+1);cs.push_back({"residue_join_yes",a,a[1]+a[2]+a[3]+a[101]+a[102],3});cs.push_back({"residue_join_no",a,25000ULL*1000000007ULL+11,3});
a.clear();for(int i=0;i<32;++i)a.push_back(1000000000000ULL+rng()%1000000000000ULL);cs.push_back({"quarter_tight_no",a,23000000000001ULL,1,128ULL<<10});cs.push_back({"quarter_tight_yes",a,a[1]+a[3]+a[5]+a[7]+a[11]+a[14]+a[18]+a[21]+a[26]+a[29],1,128ULL<<10});
// Two-scale lattice, with >16 exceptions and nontrivial remainder gcd.
a.clear();{U B=1000000000039ULL,D=1000000007ULL;for(U i=0;i<24;++i)a.push_back((10+i)*B);for(U i=0;i<48;++i)a.push_back((40+i)*B+(1+rng()%50)*D);U t=a[3]+a[6]+a[26]+a[30]+a[37]+a[50]+a[65];cs.push_back({"two_scale_yes",a,t,1,64ULL<<20,1});U R=0;for(U x:a)R+=(x%B)/D;for(U r=0;r<=R;++r)if((t+1-r*D)%B==0)return 5;cs.push_back({"two_scale_no",a,t+1,1,64ULL<<20,0});}
// Dense exception cardinality, arbitrary (not binary/decimal) radix.
a.clear();{U B=700000000003ULL;for(U i=0;i<28;++i)a.push_back((10+i)*B);for(U i=0;i<42;++i)a.push_back((40+i)*B+1+rng()%19);U t=a[2]+a[12]+a[29]+a[35]+a[47]+a[65];cs.push_back({"many_exceptions_yes",a,t,1,64ULL<<20,1});U R=0;for(U x:a)R+=x%B;if(R>=1000)return 6;cs.push_back({"many_exceptions_no",a,(t/B)*B+1000,1,64ULL<<20,0});}
// Residue reachable in an unbounded cyclic filter, but too expensive in value.
a.clear();{U B=127;for(U i=0;i<32;++i)a.push_back((100000000+rng()%10000000)*B);for(U i=0;i<32;++i)a.push_back((900000000+rng()%10000000)*B+1);U t=5000000000ULL*B+15;U min_exception=*std::min_element(a.begin()+32,a.end());if(min_exception<=t/15)return 7;cs.push_back({"residue_min_bound",a,t,1,64ULL<<10,0});}
// New v6 workloads, exact expectations established independently.
a.clear();{U B=1000000000039ULL,C=130000000003ULL,D=1000003;for(U i=0;i<24;++i)a.push_back((10+i)*B);for(U i=0;i<24;++i)a.push_back((40+i)*B+(1+i%5)*C);for(U i=0;i<24;++i)a.push_back((70+i)*B+(1+i%5)*C+(1+i%3)*D);U t=a[1]+a[3]+a[26]+a[31]+a[48]+a[52]+a[60];cs.push_back({"three_scale_yes",a,t,1,64ULL<<20,1});U R=0,S=0;for(U x:a){R+=x%B/C;S+=x%B%C/D;}for(U r=0;r<=R;++r)for(U s=0;s<=S;++s)if(r*C+s*D<=t+1 && (t+1-r*C-s*D)%B==0)return 9;cs.push_back({"three_scale_no",a,t+1,1,64ULL<<20,0});}
a.clear();{U w=100003,t=0;for(U i=0;i<10;++i){for(U j=0;j<8;++j)a.push_back(w);t+=(1+i%7)*w;w=w*10+2*i+1;}cs.push_back({"group_gap_yes",a,t,1,64ULL<<20,1});auto gap_oracle=[&](U rem){for(U i=10;i--;){U x=a[i*8],lower=0;for(U j=0;j<i*8;++j)lower+=a[j];if(x<=lower)return false;U count=rem/x;if(count>8)return false;rem-=count*x;if(rem>lower)return false;}return rem==0;};if(!gap_oracle(t)||gap_oracle(t+1))return 10;cs.push_back({"group_gap_no",a,t+1,1,64ULL<<20,0});}
a.clear();{U m=509;for(U i=0;i<96;++i)a.push_back((10000000+rng()%1000000)*m+1+i%3);U t=500000000ULL*m+300;cs.push_back({"wide_residue_tight",a,t,1,64ULL<<10,0});}
std::cout<<"case,n,target,cap,v50_us,v60_us,speedup,v50_peak,v60_peak,v50_answer,v60_answer,fast,spec,mitm,radix,radix_no,duplicates,forced,residue_no,sorted_mitm,count_cert,congruence_peels,congruence_no,affine,affine_no,mod_forced,mod_no,cardinality,recursive,bounded_nodes,bounded_cert,quarter_calls,quarter_pops,join_cert,join_steps,digit_plans,digit_transforms,digit_cert,digit_steps,digit_no,residue_bound_cert,gcd_forced,group_calls,group_nodes,group_memo,group_band,group_cert,wide_residue,portfolio,hierarchy_plans,hierarchy_transforms,hierarchy_cert,hierarchy_no\n";
for(auto &c:cs){asc50::Stats old;asc::Stats now;auto r0=asc50::evaluate(c.a,c.t,c.cap,"auto",old);auto r1=asc::evaluate(c.a,c.t,c.cap,"auto",now);if(c.expected>=0 && (r1==asc::Answer::resource || int(r1)!=c.expected || (r0!=asc50::Answer::resource && int(r0)!=c.expected)))return 8;if(r0!=asc50::Answer::resource && r1!=asc::Answer::resource && int(r0)!=int(r1))return 1;if(c.name.starts_with("quarter_tight")){V left{0},right{0};for(U i=0;i<c.a.size();++i){auto& v=i<c.a.size()/2?left:right;U k=v.size();for(U j=0;j<k;++j)if(c.a[i]<=c.t-v[j])v.push_back(v[j]+c.a[i]);}std::sort(right.begin(),right.end());bool expected=false;for(U x:left)if(std::binary_search(right.begin(),right.end(),c.t-x)){expected=true;break;}if(r1==asc::Answer::resource || (r1==asc::Answer::yes)!=expected)return 2;}auto f0=[&]{return asc50::decide(c.a,c.t,c.cap);};auto f1=[&]{return asc::decide(c.a,c.t,c.cap);};auto [x,y]=paired(f0,f1,c.reps);std::cout<<c.name<<","<<c.a.size()<<","<<c.t<<","<<c.cap<<","<<x<<","<<y<<","<<x/y<<","<<old.peak<<","<<now.peak<<","<<int(r0)<<","<<int(r1)<<","<<now.fast_paths<<","<<now.speculative_steps<<","<<now.mitm_calls<<","<<now.radix_compressions<<","<<now.radix_rejections<<","<<now.duplicate_items<<","<<now.forced_items<<","<<now.residue_rejections<<","<<now.sorted_mitm<<","<<now.count_certificates<<","<<now.congruence_peels<<","<<now.congruence_rejections<<","<<now.affine_compressions<<","<<now.affine_rejections<<","<<now.modular_forced<<","<<now.modular_rejections<<","<<now.cardinality_certificates<<","<<now.recursive_passes<<","<<now.bounded_nodes<<","<<now.bounded_certificates<<","<<now.quarter_calls<<","<<now.quarter_pops<<","<<now.join_certificates<<","<<now.join_steps<<","<<now.digit_plans<<","<<now.digit_transforms<<","<<now.digit_certificates<<","<<now.digit_steps<<","<<now.digit_rejections<<","<<now.residue_bound_certificates<<","<<now.gcd_choice_forced<<","<<now.group_calls<<","<<now.group_nodes<<","<<now.group_memo_hits<<","<<now.group_band_hits<<","<<now.group_certificates<<","<<now.wide_residue_certificates<<","<<now.portfolio_attempts<<","<<now.hierarchy_plans<<","<<now.hierarchy_transforms<<","<<now.hierarchy_certificates<<","<<now.hierarchy_rejections<<std::endl;}}
