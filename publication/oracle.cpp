#include <asc/aa.hpp>
#include <random>
#include <set>
#include <iostream>
#include <cassert>
using namespace asc::aa;
using Set=std::set<U>;
using V=std::vector<U>;
Set brute(const V&w){
 Set s;
 for(unsigned b=0;b<(1u<<w.size());++b){
  __uint128_t t=0;for(unsigned i=0;i<w.size();++i)if(b>>i&1)t+=w[i];
  if(t<=UINT64_MAX)s.insert(U(t));
 }
 return s;
}
Set op(const Set&a,const Set&b,int o){
 Set r;
 for(auto x:a){
  if(o==3){for(auto y:b)if(__uint128_t(x)+y<=UINT64_MAX)r.insert(x+y);}
  else if(o==0||b.contains(x)==(o==1))r.insert(x);
 }
 if(!o)r.insert(b.begin(),b.end());
 return r;
}
int main(){
 std::cerr<<"family,seed,kind,gcd_or_view_sentinel\n";
 std::cout<<"family,seed,op,side,count\n";
 for(unsigned seed:{48600,48601,48607,48611,69200,69203,69209,69217})
 for(unsigned f=0;f<7;++f){
  std::mt19937_64 g(0x523900ULL+1009ULL*seed+f);
  std::vector<V>w(3);unsigned d=19+seed%3;
  for(unsigned s=0;s<3;++s){
   for(unsigned i=0;i<(f==6?d:9);++i){
    U x=0;
    switch(f){
     case 0:x=1+g()%128;break;
     case 1:x=g()% (U(1)<<60);break;
     case 2:x=g();break;
     case 3:x=(1u<<i)+(1u<<(18-i))+(i>=5?s:0);break;
     case 4:x=(i%3==2?3:1)<<(3*(i/3)+s);break;
     case 5:x=i%3?1+g()%64:UINT64_MAX-g()%128;break;
     case 6:x=U(!s?1:s==1?2+seed%2:3-seed%2)<<(3*i);
    }w[s].push_back(x);
   }std::shuffle(w[s].begin(),w[s].end(),g);
  }
  if(f==6){
   ascx::r103i::ViewPlan view(w);assert(view.symbolic());
   for(auto &v:w)std::cerr<<f<<','<<seed<<",view,0\n";
  }else for(auto &v:w){
   auto rep=ascx::r104aa::StrideEngine::build(v,ascx::r103d::Sparse::Mode::automatic,256);
   U step=0;for(U y:v)step=std::gcd(step,y);
   std::cerr<<f<<','<<seed<<','<<rep.kind()<<','<<step<<'\n';
  }
  Session a(w);
  for(unsigned s:{1,2})for(int o=0;o<4;++o){
   auto h=a.compose(a.operand(0),a.operand(s),Op(o));
   U n;
   if(f!=6){
    auto r=op(brute(w[0]),brute(w[s]),o);n=r.size();
    assert(a.values(h)==V(r.begin(),r.end()));
    for(U v:r)assert(a.query(h,v));
   }else{
    U z=U(1)<<d;n=o==0?2*z-1:o==1?1:o==2?z-1:z*z;
    for(int k=0;k<1024;++k){
     U l=0,r=0;for(unsigned i=0;i<d;++i){if(g()%2)l+=w[0][i];if(g()%2)r+=w[s][i];}
     assert(a.query(h,l)==(o==0||o==3||(o==1&&!l)||(o==2&&l)));
     assert(a.query(h,r)==(o==0||o==3||(o==1&&!r)));
     assert(a.query(h,l+r)==(o==3||(o==0&&(!l||!r))||(o==1&&!l&&!r)||(o==2&&l&&!r)));
    }
   }
   assert(!a.count(h).full&&a.count(h).low==n);
   std::cout<<f<<','<<seed<<','<<o<<','<<s<<','<<n<<'\n';
  }
 }
}
