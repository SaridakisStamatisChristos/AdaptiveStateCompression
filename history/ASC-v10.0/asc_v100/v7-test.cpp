#include "asc-v10.0.hpp"
#include <vector>
#include <set>
#include <random>
#include <iostream>
#include <cstdlib>
using namespace asc;using V=std::vector<U>;
bool oracle(const V&a,U t){if(t<=4096){std::vector<unsigned char>d(t+1);d[0]=1;for(U x:a)if(x&&x<=t)for(U j=t+1;j-->x;)d[j]|=d[j-x];return d[t];}std::set<U>d{0};for(U x:a)if(x&&x<=t){V add;for(U y:d)if(x<=t-y)add.push_back(x+y);d.insert(add.begin(),add.end());if(d.contains(t))return true;}return false;}
void require(bool v,const char* s){if(!v){std::cerr<<s<<'\n';std::exit(1);}}
int main(int argc,char**){bool quick=argc>1;std::mt19937_64 rng(7122026);U plans=0,active=0,multi=0,reject=0,decisions=0,dag=0,dagdec=0,cuts=0,hits=0,pub=0,transforms=0;for(int j=0;j<(quick?400:5000);++j){V a,scales;U d=2+rng()%5,base=2+rng()%8;for(U i=0;i<d-1;++i){base=base*(3+rng()%10)+rng()%3;scales.push_back(base);}std::reverse(scales.begin(),scales.end());for(U i=0;i<8+rng()%5;++i){U x=rng()%3;for(U b:scales)x+=(rng()%3)*b;a.push_back(x);}U t=0;if(j%2){for(U x:a)if(rng()%2)t+=x;}else t=rng()%(scales.front()*12);bool e=oracle(a,t);
 for(U fuel:{U(0),U(10),U(20000)}){CoordinatePlan p;int r=coordinate_plan(a,t,scales,p,fuel);++plans;if(r==0){++reject;require(!e,"coordinate rejection");}if(p.count){++active;multi+=p.count>1;for(U cap:{U(0),U(1024),U(1<<20)}){Stats z;Budget b{cap,z};int v=coordinate_execute(a,t,p,b);++plans;decisions+=v>=0;require((v<0||bool(v)==e)&&!z.live&&z.peak<=cap,"coordinate execution");}}}
 for(U cap:{U(0),U(1<<20)}){Stats z;auto v=decide_coordinates(a,t,scales,cap,z);++pub;require((v==Answer::resource||(v==Answer::yes)==e)&&!z.live&&z.peak<=cap,"replayed plan");}
 for(U fuel:{U(0),U(10),U(120000)}){Stats z;int v=residue_dag(a,t,z,fuel);++dag;dagdec+=v>=0;cuts+=z.dag_cuts;hits+=z.dag_hits;require(v<0||bool(v)==e,"dag");}}
 // Large values, arbitrary bases and malformed hints.
 for(int j=0;j<(quick?100:1000);++j){V a;for(int i=0;i<12;++i)a.push_back(rng());U t=rng();if(j%2){t=0;for(U x:a)if(x<=~U(0)-t&&rng()%2)t+=x;}bool e=oracle(a,t);V bases{~U(0)/4,1ULL<<40,1ULL<<20,17};Stats z;auto v=decide_coordinates(a,t,bases,1<<20,z);++pub;require((v==Answer::resource||(v==Answer::yes)==e)&&!z.live,"wide coordinate");int r=residue_dag(a,t,z);++dag;require(r<0||bool(r)==e,"wide dag");for(V bad:{V{0},V{1},V{7,8},V{7,7},V{~U(0)}}){CoordinatePlan p;int c=coordinate_plan(a,t,bad,p);++plans;require(c<0&&!p.count,"malformed scale");}}
 // Exact independent oracle on original values, structured 4-6 dimensions.
 for(int j=0;j<(quick?30:300);++j){V a,scales;U d=4+rng()%3,B=1009;for(U i=1;i<d;++i){B=B*127+2*i+1;scales.push_back(B);}std::reverse(scales.begin(),scales.end());for(U i=0;i<12;++i){U x=(rng()%3)*1009;for(U b:scales)x+=(rng()%3)*b;a.push_back(x);}U t=0;for(U x:a)if(rng()%2)t+=x;t+=j%2;bool e=oracle(a,t);Stats z;auto v=decide_coordinates(a,t,scales,64ULL<<20,z);++pub;require((v==Answer::resource||(v==Answer::yes)==e)&&!z.live,"structured replay");transforms+=z.coordinate_certificates;}
 // Full discovery with a known separated-scale construction. A +1 cannot
 // be represented: all lower coordinates combined fit below the next base.
 V a;U B=1000000000000039ULL,C=100000000003ULL,D=100000003ULL,E=1009;for(U i=0;i<12;++i)a.push_back((10+i)*B);for(U i=0;i<12;++i)a.push_back((30+i)*B+(1+i%3)*C);for(U i=0;i<12;++i)a.push_back((50+i)*B+(1+i%3)*C+(1+i%3)*D);for(U i=0;i<12;++i)a.push_back((70+i)*B+(1+i%3)*C+(1+i%3)*D+(1+i%3)*E);U t=a[1]+a[3]+a[15]+a[17]+a[28]+a[39]+a[43];for(U k:{U(0),U(1)}){Stats z;auto v=evaluate(a,t+k,64ULL<<20,"auto",z);++pub;require(v==(k?Answer::no:Answer::yes),"full discovery");transforms+=z.coordinate_transforms+z.coordinate_certificates+z.coordinate_rejections;std::cout<<"discovery "<<k<<" plans="<<z.coordinate_plans<<" transforms="<<z.coordinate_transforms<<" rejections="<<z.coordinate_rejections<<"\n";}
 // Exercise the configured maximum dimension with a bounded coordinate box.
 V powers;U b=2;for(U i=0;i<15;++i){b=b*3+1;powers.push_back(b);}std::reverse(powers.begin(),powers.end());V weights{powers[0]+1,powers[1]+2,powers[2]+3};Stats z;auto v=decide_coordinates(weights,weights[0]+weights[1],powers,1<<20,z);++pub;require(v==Answer::yes||v==Answer::resource,"max dimension");
 std::cout<<"plan_checks="<<plans<<" active="<<active<<" multi="<<multi<<" rejects="<<reject<<" execution_decisions="<<decisions<<" dag_checks="<<dag<<" dag_decisions="<<dagdec<<" dag_cuts="<<cuts<<" dag_hits="<<hits<<" public="<<pub<<" structured_certificates="<<transforms<<" mismatches=0\n";
}
