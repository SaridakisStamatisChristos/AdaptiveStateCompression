#include "asc-v11.0.hpp"
#include <vector>
#include <random>
#include <iostream>
#include <cstdlib>
using namespace asc;using V=std::vector<U>;
U tests=0;
void require(bool v,const char* msg){++tests;if(!v){std::cerr<<"FAIL "<<msg<<" test="<<tests<<"\n";std::exit(1);}}
bool brute(const V&a,U t,U i=0){if(!t)return true;if(i==a.size())return false;return (a[i]<=t && brute(a,t-a[i],i+1)) || brute(a,t,i+1);}
int main(){std::mt19937_64 rng(901711);U radix_hits=0,radix_nos=0,peels=0;
 for(int it=0;it<16000;++it){U B=it%3==0?(1ULL<<40):it%3==1?1000000000000ULL:(1ULL<<60);V a;int n=3+rng()%12;for(int i=0;i<n;++i){U q=1+rng()%7;U x=q*B+(rng()%101)-50;a.push_back(x);}std::sort(a.begin(),a.end());U t=0;for(U x:a)if(rng()%2 && x<=~U(0)-t)t+=x;if(it%2 && t<~U(0)-1000)t+=1+rng()%1000;bool e=brute(a,t);V cp=a;U nt=t;Stats z;int r=radix(cp.data(),cp.size(),nt,z);radix_hits+=z.radix_compressions;radix_nos+=z.radix_rejections;require(r<0?brute(cp,nt)==e:bool(r)==e,"radix");require(std::is_sorted(cp.begin(),cp.end()),"radix sorted");for(U cap:{U(0),U(64),U(4096),U(1<<20)}){Stats st;auto res=evaluate(a,t,cap,"auto",st);require(st.live==0 && st.peak<=cap && (res==Answer::resource || (res==Answer::yes)==e),"radix public");}}
 for(int it=0;it<30000;++it){U x=rng()|1,y=rng()|1,t=rng();if(it%2){x=1+rng()%200;y=1+rng()%200;t=rng()%2500;}U cx=rng()%12,cy=rng()%12;bool e=false;for(U i=0;i<=cx;++i){if(i && x>t/i)break;U rem=t-i*x;if(rem%y==0 && rem/y<=cy){e=true;break;}}if(it%3==0){U i=rng()%(cx+1),j=rng()%(cy+1);if((!i||x<=~U(0)/i)&&(!j||y<=~U(0)/j)&&i*x<=~U(0)-j*y){t=i*x+j*y;e=true;}}require(TwoCounts(x,y,cx,cy).hit(t)==e,"two count");}
 for(int it=0;it<10000;++it){V a;U x=1+rng()%100,y=1+rng()%100,z=1+rng()%100;for(int i=0;i<16;++i)a.push_back(i%3==0?x:i%3==1?y:z);U t=rng()%1500;require(small_alphabet(a,t)==int(brute(a,t)),"three count");}
 for(int it=0;it<10000;++it){V a;U g=1000000+ rng()%100;for(int i=0;i<10;++i)a.push_back(g*(1+rng()%8));a.push_back(g*4+1+rng()%(g-1));std::sort(a.begin(),a.end());U t=rng()%60000000; if(it%2){t=0;for(U x:a)if(rng()%2)t+=x;}bool e=brute(a,t);V cp=a;U n=cp.size(),nt=t;Stats z;int r=congruence_peel(cp.data(),n,nt,z);cp.resize(n);peels+=z.congruence_peels;require(r<0?brute(cp,nt)==e:bool(r)==e,"congruence");}
 for(int it=0;it<8000;++it){V a;U g=1000000007ULL;for(int i=0;i<8;++i)a.push_back(g*(1+rng()%8));for(U i=0,k=2+rng()%6;i<k;++i)a.push_back(g*(2+rng()%4)+(1ULL<<i));std::sort(a.begin(),a.end());U t=rng()%60000000000ULL;if(it%2){t=0;for(U x:a)if(rng()%2)t+=x;}bool e=brute(a,t);V cp=a;U n=cp.size(),nt=t;Stats z;int r=congruence_peel(cp.data(),n,nt,z);cp.resize(n);peels+=z.congruence_peels;require(r<0?brute(cp,nt)==e:bool(r)==e,"multi congruence");}
 for(int it=0;it<5000;++it){V a;for(int i=0;i<70;++i)a.push_back(1+rng()%10);std::sort(a.begin(),a.end());U t=rng()%400;auto dp=[&](const V&v){V d(t+1);d[0]=1;for(U x:v)if(x<=t)for(U j=t+1;j-->x;)d[j]|=d[j-x];return d[t];};U e=dp(a);Stats z;U n=group_duplicates(a.data(),a.size(),t,z);a.resize(n);require(dp(a)==e,"multiplicity");}
 // Public small-alphabet path, checked against independent bounded counts.
 for(int it=0;it<10000;++it){std::array<U,3> v{rng()|1,rng()|1,rng()|1},c{12+rng()%8,12+rng()%8,12+rng()%8};if(it%2)for(U& x:v)x=1+rng()%1000000;V a;for(U k=0;k<3;++k)for(U j=0;j<c[k];++j)a.push_back(v[k]);std::shuffle(a.begin(),a.end(),rng);U t=rng();if(it%2)t%=50000000;if(it%3==0){t=0;for(U x:a)if(rng()%2 && x<=~U(0)-t)t+=x;}
 bool e=false;for(U i=0;i<=c[0] && i<=t/v[0];++i){U rem=t-i*v[0];for(U j=0;j<=c[1] && j<=rem/v[1];++j){U r=rem-j*v[1];if(r%v[2]==0 && r/v[2]<=c[2])e=true;}}
 for(U cap:{U(0),U(1<<20)}){Stats z;auto r=evaluate(a,t,cap,"auto",z);require(z.live==0 && z.peak<=cap && (r==Answer::resource || (r==Answer::yes)==e),"public counts");if(t>=8192)require(r!=Answer::resource,"public counts exact");}}
 std::cout<<"checks="<<tests<<" radix_compressions="<<radix_hits<<" radix_rejections="<<radix_nos<<" congruence_peels="<<peels<<" mismatches=0\n";
}
