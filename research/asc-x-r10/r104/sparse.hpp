#pragma once
#include "../r103/lattice.hpp"
namespace ascx::r104 {
inline std::vector<U> build_sparse_fast(std::span<const U> input){
    std::array<U,18> storage{};size_t n=0;for(U x:input)if(x){if(n==storage.size())throw AlgebraResource{};storage[n++]=x;}
    std::sort(storage.begin(),storage.begin()+n);size_t bundled=0;
    for(size_t i=0;i<n;){size_t j=i+1;while(j<n&&storage[j]==storage[i])++j;U value=storage[i],left=std::min<U>(j-i,MAX/value),k=1;while(left){U take=std::min(k,left);storage[bundled++]=take*value;left-=take;if(left)k=std::min(k*2,left);}i=j;}
    auto w=std::span<U>(storage).first(bundled);if(!std::is_sorted(w.begin(),w.end()))std::sort(w.begin(),w.end());U total=0;bool overflow=false;for(U x:w){if(x>MAX-total){overflow=true;break;}total+=x;}if(overflow)std::reverse(w.begin(),w.end());
    size_t cap=size_t(1)<<bundled;std::vector<U> v{0};if(bundled>5)v.reserve(overflow?std::min<size_t>(cap,64):cap);
    for(U x:w){size_t m=v.size(),end=overflow?static_cast<size_t>(std::upper_bound(v.begin(),v.end(),MAX-x)-v.begin()):m;if(end>cap-m)throw AlgebraResource{};if(!end)continue;
        bool disjoint=x>v.back();size_t len=m+end;v.resize(len);
        if(disjoint){for(size_t j=0;j<end;++j)v[m+j]=v[j]+x;continue;}
        size_t i=m,j=end,k=len;while(i&&j){U l=v[i-1],r=v[j-1]+x;if(l>=r){v[--k]=l;--i;if(l==r)--j;}else{v[--k]=r;--j;}}
        while(j){U r=v[--j]+x;v[--k]=r;}
        if(i){k-=i;if(k)std::memmove(v.data()+k,v.data(),i*sizeof(U));}
        if(k){std::memmove(v.data(),v.data()+k,(len-k)*sizeof(U));v.resize(len-k);}
    }return v;
}
}
