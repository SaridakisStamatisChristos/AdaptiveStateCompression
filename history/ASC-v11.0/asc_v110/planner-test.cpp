#include "asc-v11.0.hpp"
#include <iostream>
#include <vector>
#include <set>
#include <random>
#include <cstdlib>
using namespace asc;using V=std::vector<U>;
bool oracle(const V&a,U t){std::set<U>s{0};for(U x:a)if(x&&x<=t){V next;for(U y:s)if(y<=t-x)next.push_back(y+x);s.insert(next.begin(),next.end());}return s.contains(t);}
void fail(const char* what,const V&a,U t){std::cerr<<what<<" t="<<t<<" a=";for(U x:a)std::cerr<<x<<",";std::cerr<<"\n";std::exit(1);}
int main(int argc,char**){bool quick=argc>1;std::mt19937_64 rng(50122026);U plans=0,active=0,multi=0,cert=0,bounds=0,bc=0,prop=0,forced=0,publics=0;
for(int i=0;i<(quick?1000:16000);++i){U B,D;switch(i%5){case 0:B=1000000000039ULL;D=1000000007;break;case 1:B=64*(2+rng()%8);D=32*(1+rng()%2);break;case 2:B=(1ULL<<58);D=(1ULL<<40);break;case 3:B=32+rng()%500;D=1+rng()%(B/2);break;default:B=10000019;D=99991;}V a;for(int j=0;j<3+int(rng()%12);++j){U q=rng()%10,r=rng()%std::min<U>(8,1+(B-1)/D);a.push_back(q*B+r*D);}if(i%7==0)a.push_back(~U(0));U t=0;if(i%2==0){for(U x:a)if(rng()%2&&x<=~U(0)-t)t+=x;}else t=(rng()%55)*B+(rng()%15)*D+(i%3==0?1:0);bool e=oracle(a,t);DigitPlan p;int c=digit_plan(a,t,B,p);++plans;if(c>=0){++cert;if(bool(c)!=e)fail("plan certificate",a,t);}if(p.active){++active;multi+=p.first!=p.last;for(U cap:{U(0),U(8),U(1<<20)}){Stats z;Budget b{cap,z};int v=digit_execute(a,t,p,b);++plans;if((v>=0&&bool(v)!=e)||z.live||z.peak>cap)fail("digit execution",a,t);}if(p.first==p.last){V v;for(U x:a)if(x&&x<=t)v.push_back(p.encode(x));++plans;if(oracle(v,p.span)!=e)fail("single transform",a,t);}}}
for(int i=0;i<(quick?1000:16000);++i){V a;for(int j=0;j<3+int(rng()%12);++j)a.push_back(i%4==0?rng():i%4==1?1+rng()%10000:i%4==2?1000000+127*(rng()%1000):1+rng()%60);U t=i%4==0?rng():rng()%10000000;if(i%3==0){t=0;for(U x:a)if(rng()%2&&x<=~U(0)-t)t+=x;}bool e=oracle(a,t);for(U m:{U(2),U(63),U(127),U(251),U(257)}){Stats z;int c=residue_bounds(a,t,m,z);++bounds;bc+=c>=0;if(c>=0&&bool(c)!=e)fail("residue bounds",a,t);}}
for(int i=0;i<(quick?1000:16000);++i){V a;U g=i%3==0?1000000007ULL:i%3==1?63:1+rng()%99;for(int j=0;j<4+int(rng()%12);++j)a.push_back(g*(1+rng()%50));if(i%2)a[rng()%a.size()]+=1+rng()%g;std::sort(a.begin(),a.end());U t=g*(1+rng()%100)+rng()%g;if(i%3==0){t=0;for(U x:a)if(rng()%2)t+=x;}bool e=oracle(a,t);V v=a;U n=v.size(),r=t;Stats z;int c=gcd_propagate(v.data(),n,r,z);v.resize(n);++prop;forced+=z.gcd_choice_forced;if((c>=0?bool(c):oracle(v,r))!=e)fail("gcd propagation",a,t);}
// Deliberate multi-target plans and a max-uint target, independent brute force.
for(U t:{U(48),U(160),U(320),U(480),U(640),~U(0)}){V a{64,64,96,96,160,160,192,224,288,320,352,384};DigitPlan p;int c=digit_plan(a,t,64,p);bool e=oracle(a,t);if(c>=0&&bool(c)!=e)fail("edge plan",a,t);if(p.active){Stats z;Budget b{1<<20,z};int r=digit_execute(a,t,p,b);if(r>=0&&bool(r)!=e)fail("edge execute",a,t);multi+=p.first!=p.last;++plans;}}
// Integration cases with 24+ usable items; reference uses independent set
// over original sums, kept small by repeated weights, not packed coordinates.
for(int i=0;i<(quick?100:1000);++i){V a;U B=1000000000039ULL,D=1000000007;for(int j=0;j<12;++j)a.push_back(B*(1+j%2));for(int j=0;j<18;++j)a.push_back(B*(3+j%3)+D*(1+j%4));U t=B*(30+rng()%25)+D*(rng()%35)+(i%2);bool e=oracle(a,t);for(U cap:{U(0),U(256),U(1<<20)}){Stats z;auto c=evaluate(a,t,cap,"auto",z);++publics;if((c!=Answer::resource&&bool(c==Answer::yes)!=e)||z.live||z.peak>cap)fail("public integration",a,t);}}
std::cout<<"digit_checks="<<plans<<" active="<<active<<" multi="<<multi<<" plan_rejections="<<cert<<" residue_checks="<<bounds<<" residue_decisions="<<bc<<" propagation_checks="<<prop<<" forced="<<forced<<" public_checks="<<publics<<" mismatches=0\n";
}
