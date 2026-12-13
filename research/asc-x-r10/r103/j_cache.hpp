#pragma once
#include "i_combined.hpp"
namespace ascx::r103j {
// Complete the variant alternatives before instantiating the variant.
// GCC 13 evaluates default-constructibility while the enclosing class is incomplete.
namespace cache_detail {
struct Entry {U key=0;size_t id_plus_one=0;};
struct Dense {std::array<uint32_t,128> original{};std::array<Entry,32> derived{};};
using Full=std::array<Entry,64>;
}
class PortfolioCache {
    using Entry=cache_detail::Entry;
    using Dense=cache_detail::Dense;
    using Full=cache_detail::Full;
    static_assert(sizeof(Dense)<=1024 && sizeof(Full)<=1024);
    size_t n_;std::variant<Full,Dense> data_;
    template<size_t N,class F>static size_t hashed(std::array<Entry,N>& table,size_t a,size_t b,unsigned o,F&& f){U key=(U(a)<<32)|(U(b)<<2)|o;auto& e=table[(a*0x9e3779b9ULL+b*0x85ebca6bULL+o)&(N-1)];if(e.id_plus_one&&e.key==key)return e.id_plus_one-1;size_t id=f();if(id==SIZE_MAX)throw AlgebraResource{};e={key,id+1};return id;}
public:
    explicit PortfolioCache(size_t n):n_(n),data_(Full{}){if(n_>0&&n_<=6)data_.emplace<Dense>();}
    template<class F>size_t get(size_t a,size_t b,Op op,F&& f){unsigned o=unsigned(op);if(o>3||a>UINT32_MAX||b>UINT32_MAX)throw std::invalid_argument("cache key");if(op!=Op::difference&&b<a)std::swap(a,b);if(a>=(size_t(1)<<30)||b>=(size_t(1)<<30))throw AlgebraResource{};
      if(auto d=std::get_if<Dense>(&data_)){if(a<n_&&b<n_){size_t tri=n_*(n_+1)/2;size_t slot=op==Op::difference?3*tri+a*n_+b:(o-(o>unsigned(Op::difference)))*tri+b*(b+1)/2+a;auto& e=d->original.at(slot);if(e)return e-1;size_t id=f();if(id>=UINT32_MAX)throw AlgebraResource{};e=uint32_t(id+1);return id;}return hashed(d->derived,a,b,o,std::forward<F>(f));}return hashed(std::get<Full>(data_),a,b,o,std::forward<F>(f));}
    void clear(){if(auto d=std::get_if<Dense>(&data_)){d->original.fill(0);for(auto&e:d->derived)e.id_plus_one=0;}else for(auto&e:std::get<Full>(data_))e.id_plus_one=0;}
};
}
