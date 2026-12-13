#include "session.hpp"
#include <cassert>
#include <random>
#include <iostream>
using namespace ascx;
using V=std::vector<U>;
// Independent digit/carry dynamic program, not the SWAR implementation.
bool carry_oracle(U target,unsigned width,unsigned n,U a,U b){unsigned states=1;U mask=(U(1)<<width)-1;for(unsigned i=0;i<n;++i){unsigned next=0;U digit=target&mask;target>>=width;for(unsigned carry=0;carry<=2;++carry)if(states&(1u<<carry))for(U v:{U(0),a,b,a+b}){U z=v+carry;if((z&mask)==digit)next|=1u<<(z>>width);}states=next;}return target<=2&&(states&(1u<<target));}
int main(){using S=r104ae::Session;std::mt19937_64 g(0xaddeed);size_t checked=0;for(unsigned trial=0;trial<20;++trial){unsigned width=trial%2?2:3,n=19+trial%2,base=g()%(65-n*width);U a=1,b=width==2?2:1+g()%6;V l,r;for(unsigned i=0;i<n;++i){l.push_back(a<<(base+i*width));r.push_back(b<<(base+i*width));}std::shuffle(l.begin(),l.end(),g);std::shuffle(r.begin(),r.end(),g);S s({l,r},20);auto x=s.operand(0),y=s.operand(1),sum=s.compose(x,y,Op::minkowski);auto common=s.compose(x,y,Op::intersect);assert(s.count(common)==(a==b?Count{U(1)<<n,false}:Count{1,false}));for(unsigned k=0;k<2000;++k){U t=g();if(k%2){t=0;for(unsigned i=0;i<n;++i)t|=std::array<U,4>{0,a,b,a+b}[g()%4]<<(base+i*width);}bool expected=(!base||!(t&((U(1)<<base)-1)))&&carry_oracle(t>>base,width,n,a,b);assert(s.query(sum,t)==expected);++checked;}bool refused=false;try{s.values(sum,10);}catch(const AlgebraResource&){refused=true;}assert(refused);auto inter=s.compose(sum,x,Op::intersect);assert(s.count(inter)==s.count(x));for(U t:l)assert(s.query(inter,t));}
 // Self Minkowski has an actual inter-field carry; the certificate explicitly
 // declines it, and the original exact symbolic/portfolio path is exercised.
 V a,b;for(unsigned i=0;i<19;++i){a.push_back(U(5)<<(3*i));b.push_back(U(1)<<(3*i));}S s({a,b});auto h=s.operand(0),z=s.compose(h,h,Op::minkowski);for(unsigned k=0;k<3000;++k){U t=g();if(k%2){t=0;for(unsigned i=0;i<19;++i)t+=std::array<U,3>{0,5,10}[g()%3]<<(3*i);}assert(s.query(z,t)==carry_oracle(t,3,19,5,5));++checked;}V huge;for(unsigned i=0;i<63;++i)huge.push_back(U(1)<<i);S hs({huge});bool oversized=false;try{(void)hs.values(hs.operand(0),SIZE_MAX);}catch(const AlgebraResource&){oversized=true;}assert(oversized);std::cout<<checked<<" independent large uniform/derived/carry probes PASS\n";}
