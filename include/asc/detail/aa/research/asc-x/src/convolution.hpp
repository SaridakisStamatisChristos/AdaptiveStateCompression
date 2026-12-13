#pragma once
#include "algebra.hpp"
#include <numeric>
namespace ascx {
// Exact NTT over 998244353; valid for lengths <= 2^23. This is a known
// convolution mechanism, not a novelty claim. Coefficients count pairs of
// distinct input values and are < modulus, so modular zero is exact zero.
namespace ntt {
using Z=std::uint32_t;
inline constexpr Z P=998244353, G=3;
inline Z mul(Z a,Z b){return static_cast<Z>(U(a)*b%P);}
inline Z power(Z a,Z n){Z r=1;while(n){if(n&1)r=mul(r,a);a=mul(a,a);n>>=1;}return r;}
inline void transform(std::vector<Z>& a,bool inverse){
    const std::size_t n=a.size();if(!n||!std::has_single_bit(n)||n>(std::size_t(1)<<23))throw std::invalid_argument("NTT length");
    for(std::size_t i=1,j=0;i<n;++i){std::size_t bit=n>>1;for(;j&bit;bit>>=1)j^=bit;j^=bit;if(i<j)std::swap(a[i],a[j]);}
    for(std::size_t len=2;len<=n;len*=2){Z wlen=power(G,(P-1)/static_cast<Z>(len));if(inverse)wlen=power(wlen,P-2);
        for(std::size_t i=0;i<n;i+=len){Z w=1;for(std::size_t j=0;j<len/2;++j){Z x=a[i+j],y=mul(a[i+j+len/2],w);a[i+j]=x+y>=P?x+y-P:x+y;a[i+j+len/2]=x>=y?x-y:x+P-y;w=mul(w,wlen);}}
    }
    if(inverse){Z inv=power(static_cast<Z>(n),P-2);for(auto& x:a)x=mul(x,inv);}
}
}
struct ConvLimits {std::size_t points=1<<20;std::size_t output=262144;};
struct ConvPlan {U base=0,step=1,span=0;std::size_t points=1;};
inline std::optional<ConvPlan> convolution_plan(std::span<const U>a,std::span<const U>b,ConvLimits lim={}){
    validate_values(a);validate_values(b);if(a.empty()||b.empty()||a.front()>MAX-b.front())return {};
    if(std::min(a.size(),b.size())>=ntt::P)return {};
    U g=0;for(U x:a)g=std::gcd(g,x-a.front());for(U x:b)g=std::gcd(g,x-b.front());if(!g)g=1;
    U as=(a.back()-a.front())/g,bs=(b.back()-b.front())/g;
    U cap=std::min<std::size_t>(lim.points,std::size_t(1)<<23);if(!cap||as>=cap||bs>=cap-as)return {};
    U span=as+bs;std::size_t points=std::bit_ceil(static_cast<std::size_t>(span+1));if(points>cap)return {};
    return ConvPlan{a.front()+b.front(),g,span,points};
}
inline std::vector<U> convolution(std::span<const U>a,std::span<const U>b,ConvLimits lim={}){
    if(a.empty()||b.empty())return {};
    validate_values(a);validate_values(b);if(a.front()>MAX-b.front())return {};
    auto plan=convolution_plan(a,b,lim);if(!plan)throw AlgebraResource{};auto p=*plan;
    std::vector<ntt::Z>x(p.points),y(p.points);for(U v:a)x[(v-a.front())/p.step]=1;for(U v:b)y[(v-b.front())/p.step]=1;
    ntt::transform(x,false);ntt::transform(y,false);for(std::size_t i=0;i<x.size();++i)x[i]=ntt::mul(x[i],y[i]);ntt::transform(x,true);
    std::vector<U> out;U bound=std::min(p.span,(MAX-p.base)/p.step);for(U i=0;i<=bound;++i)if(x[i]){if(out.size()==lim.output)throw AlgebraResource{};out.push_back(p.base+i*p.step);}return out;
}
inline std::vector<U> sumset_dispatch(std::span<const U>a,std::span<const U>b,AlgebraLimits lim={},std::size_t points=1<<20){
    if(a.empty()||b.empty())return {};
    auto plan=convolution_plan(a,b,{points,lim.output});
    // Coarse structural cost model. No benchmark names or measured oracle.
    if(plan){U transform_cost=U(plan->points)*std::bit_width(plan->points)*4;bool large=a.size()>transform_cost/b.size();bool exceeds=a.size()>lim.pair_visits/b.size();if(large||exceeds)return convolution(a,b,{points,lim.output});}
    return algebra(a,b,Op::minkowski,lim);
}
}
