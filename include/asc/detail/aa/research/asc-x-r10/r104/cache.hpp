#pragma once
#include "../r103/j_cache.hpp"
#include <array>
#include <cstdint>
#include <variant>
namespace ascx::r104 {
namespace detail {
// No fingerprints. All three identifiers and the operation are stored exactly.
inline constexpr uint64_t id_mask=(uint64_t{1}<<20)-1;
struct WideEntry { uint64_t key=0; size_t result=0; };
struct WideDense { std::array<uint32_t,128> original{}; std::array<WideEntry,32> derived{}; };
using WideFull=std::array<WideEntry,64>;
struct Compact { std::array<uint32_t,128> original{}; std::array<uint64_t,64> derived{}; };
struct Ordered { std::array<uint16_t,144> original{}; std::array<uint64_t,64> derived{}; };
static_assert(sizeof(Compact)==1024 && sizeof(Ordered)<=1024 && sizeof(WideDense)<=1024 && sizeof(WideFull)<=1024);
inline size_t triangular_slot(size_t n,size_t a,size_t b,unsigned o) noexcept {
    const size_t tri=n*(n+1)/2;
    return o==unsigned(Op::difference)?3*tri+a*n+b:(o-(o>unsigned(Op::difference)))*tri+b*(b+1)/2+a;
}
inline size_t ordered_slot(size_t a,size_t b,unsigned o) noexcept { return o*36+a*6+b; }
inline uint64_t packed_key(size_t a,size_t b,unsigned o) noexcept {return (uint64_t(a)<<22)|(uint64_t(b)<<2)|o;}
inline size_t slot_hash(size_t a,size_t b,unsigned o) noexcept {return size_t(a*0x9e3779b9ULL+b*0x85ebca6bULL+o);}
}
// K: capacity isolation. L: exact ordered original table, no canonicalization on
// original hits. Both retain J's full supported Session limit via wide fallback.
template<bool FastOriginal=false> class Cache {
    uint32_t n_,limit_;
    std::variant<detail::Compact,detail::Ordered,detail::WideDense,detail::WideFull> data_;
    template<class F> size_t checked_result(F&& f) const {size_t id=f();if(id>=limit_)throw AlgebraResource{};return id;}
    template<class F> size_t compact(std::array<uint64_t,64>& table,size_t a,size_t b,unsigned o,F&& f) {
        const uint64_t key=detail::packed_key(a,b,o)<<20;
        auto& e=table[detail::slot_hash(a,b,o)&63];const uint64_t old=e;
        if((old&~detail::id_mask)==key && (old&detail::id_mask))return size_t((old&detail::id_mask)-1);
        size_t id=checked_result(std::forward<F>(f));e=key|uint64_t(id+1);return id;
    }
    template<size_t N,class F> size_t wide(std::array<detail::WideEntry,N>& table,size_t a,size_t b,unsigned o,F&& f) {
        const uint64_t key=(uint64_t(a)<<32)|(uint64_t(b)<<2)|o;
        auto& e=table[detail::slot_hash(a,b,o)&(N-1)];
        if(e.result&&e.key==key)return e.result-1;
        size_t id=checked_result(std::forward<F>(f));e={key,id+1};return id;
    }
    template<class D,class F> size_t dense(D& d,size_t a,size_t b,unsigned o,F&& f){
        if(a<n_&&b<n_){auto& e=d.original[detail::triangular_slot(n_,a,b,o)];if(e)return e-1;size_t id=checked_result(std::forward<F>(f));e=uint32_t(id+1);return id;}
        if constexpr(std::is_same_v<D,detail::Compact>)return compact(d.derived,a,b,o,std::forward<F>(f));
        else return wide(d.derived,a,b,o,std::forward<F>(f));
    }
public:
    explicit Cache(size_t n,size_t limit):n_(0),limit_(0),data_(detail::Compact{}) {
        if(n>limit||limit>=(size_t{1}<<30))throw AlgebraResource{};
        n_=uint32_t(n);limit_=uint32_t(limit);
        if constexpr(FastOriginal)if(n>0&&n<=6&&limit<=UINT16_MAX){data_.template emplace<detail::Ordered>();return;}
        if(limit>detail::id_mask){if(n>0&&n<=6)data_.template emplace<detail::WideDense>();else data_.template emplace<detail::WideFull>();}
    }
    template<class F> size_t get(size_t a,size_t b,Op op,F&& f){
        const unsigned o=unsigned(op);
        if(o>3||a>=limit_||b>=limit_)throw std::invalid_argument("cache key");
        if constexpr(FastOriginal)if(auto d=std::get_if<detail::Ordered>(&data_)){
            if(a<n_&&b<n_){auto& e=d->original[detail::ordered_slot(a,b,o)];if(e)return e-1;size_t id=checked_result(std::forward<F>(f));e=uint16_t(id+1);if(op!=Op::difference)d->original[detail::ordered_slot(b,a,o)]=e;return id;}
            if(op!=Op::difference&&b<a)std::swap(a,b);return compact(d->derived,a,b,o,std::forward<F>(f));
        }
        if(op!=Op::difference&&b<a)std::swap(a,b);
        if(auto d=std::get_if<detail::Compact>(&data_)){if(n_>0&&n_<=6)return dense(*d,a,b,o,std::forward<F>(f));return compact(d->derived,a,b,o,std::forward<F>(f));}
        if(auto d=std::get_if<detail::WideDense>(&data_))return dense(*d,a,b,o,std::forward<F>(f));
        return wide(std::get<detail::WideFull>(data_),a,b,o,std::forward<F>(f));
    }
    void clear() noexcept {std::visit([](auto& d){d=std::decay_t<decltype(d)>{};},data_);}
    size_t derived_capacity() const noexcept {return std::holds_alternative<detail::WideDense>(data_)?32:64;}
};
static_assert(sizeof(Cache<false>)<=1040 && sizeof(Cache<true>)<=1040);
}
