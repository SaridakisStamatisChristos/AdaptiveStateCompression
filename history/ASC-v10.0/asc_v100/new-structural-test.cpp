#include "asc-v10.0.hpp"
#include <vector>
#include <random>
#include <iostream>
#include <cstdlib>
using namespace asc;using V=std::vector<U>;
U checks=0;
void req(bool ok,const char* name){++checks;if(!ok){std::cerr<<"FAIL "<<name<<" check "<<checks<<'\n';std::exit(1);}}
bool brute(const V&a,U t,U i=0){if(!t)return true;if(i==a.size())return false;return (a[i]<=t && brute(a,t-a[i],i+1)) || brute(a,t,i+1);}
int main(){std::mt19937_64 rng(3102026); U aff=0,modforced=0,modno=0,card=0,counts=0,rec=0; int runs=std::getenv("QUICK")?1000:12000;
for(int it=0;it<runs;++it){V a;U g=it%3==0?100000000003ULL:it%3==1?1000000007ULL:(1ULL<<57)+31;U base=1+rng()%(g/2);for(int i=0,n=4+rng()%11;i<n;++i)a.push_back(base+(1+rng()%15)*g);std::sort(a.begin(),a.end());U t=0;for(U x:a)if(rng()%2&&x<=~U(0)-t)t+=x;if(it%2 && t<~U(0)-1000)t+=1+rng()%1000;V cp;for(U x:a)if(x<=t)cp.push_back(x);bool e=brute(a,t);U nt=t;Stats z;int r=affine(cp.data(),cp.size(),nt,z);aff+=z.affine_compressions;req(r<0?brute(cp,nt)==e:bool(r)==e,"affine");req(std::is_sorted(cp.begin(),cp.end()),"affine order");for(U cap:{U(0),U(64),U(4096),U(1<<20)}){Stats st;auto res=evaluate(a,t,cap,"auto",st);rec+=st.recursive_passes;req(st.live==0 && st.peak<=cap && (res==Answer::resource || (res==Answer::yes)==e),"affine public");}}
for(int it=0;it<runs;++it){V a;U m=2+rng()%63;for(int i=0,n=3+rng()%12;i<n;++i){U r=it%3==0?0:it%3==1?(i%4?0:1):rng()%m;a.push_back((1+rng()%100)*m*1000000+r);}std::sort(a.begin(),a.end());U t=0;for(U x:a)if(rng()%2)t+=x;if(it%2)t+=rng()%m;bool e=brute(a,t);V cp=a;U n=cp.size(),nt=t;Stats z;int r=modular_peel(cp.data(),n,nt,z,m);cp.resize(n);modforced+=z.modular_forced;modno+=z.modular_rejections;req(r<0?brute(cp,nt)==e:bool(r)==e,"modular");req(r>=0||std::is_sorted(cp.begin(),cp.end()),"modular order");}
for(int it=0;it<runs;++it){V a;U t=1+rng()%1000000;for(int i=0,n=2+rng()%18;i<n;++i)a.push_back(1+t/(2+rng()%4)+rng()%t);if(it%2)t=a[0]+a[1];a.erase(std::remove_if(a.begin(),a.end(),[&](U x){return x>t;}),a.end());std::sort(a.begin(),a.end());bool e=brute(a,t);Stats z;int r=small_cardinality(a,t,z);card+=z.cardinality_certificates;req(r<0||bool(r)==e,"cardinality");for(U limit:{U(0),U(10),U(100000)}){Stats q;int b=bounded_search(a,t,q,limit);req(b<0||bool(b)==e,"bounded search");req(q.bounded_nodes<=limit,"node limit");}}
for(int it=0;it<runs;++it){V a;U n=4+rng()%3;std::array<U,6> v{},c{};for(U i=0;i<n;++i){v[i]=it%2?1+rng()%1000000000:(rng()|1);c[i]=1+rng()%5;for(U j=0;j<c[i];++j)a.push_back(v[i]);}U t=rng();if(it%2)t%=5000000000ULL;if(it%3==0){t=0;for(U x:a)if(rng()%2 && x<=~U(0)-t)t+=x;}auto ref=[&](auto&&self,U i,U rem)->bool{if(i==n)return rem==0;for(U j=0;;++j){if(self(self,i+1,rem))return true;if(j==c[i]||v[i]>rem)break;rem-=v[i];}return false;};bool e=ref(ref,0,t);int r=small_alphabet(a,t);counts+=r>=0;req(r<0||bool(r)==e,"extended count");}
// A zero-heap-budget auto call cannot allocate even the work array.
{V a{1000000007,1000000009,1000000033,1000000087};U t=a[0]+a[2];Stats z;
 auto r=evaluate(a,t,0,"auto",z);req(r==Answer::yes && z.peak==0 && z.live==0 && z.bounded_certificates>0,"zero heap fallback");
 t+=1;r=evaluate(a,t,0,"auto",z);req(r==Answer::no && z.peak==0 && z.live==0,"zero heap negative");}
std::cout<<"checks="<<checks<<" affine_compressions="<<aff<<" modular_forced="<<modforced<<" modular_rejections="<<modno<<" cardinality_certificates="<<card<<" extended_counts="<<counts<<" recursive_passes="<<rec<<" mismatches=0\n";
}
