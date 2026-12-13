#pragma once
#include "cache.hpp"
namespace ascx::r104 {
template<bool FastOriginal=false> class HotCache {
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
    explicit HotCache(size_t n,size_t limit):n_(0),limit_(0),data_(detail::Compact{}) {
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
    size_t probe_valid(size_t a,size_t b,Op op) const noexcept {
        unsigned o=unsigned(op);
        if constexpr(FastOriginal)if(auto d=std::get_if<detail::Ordered>(&data_))if(a<n_&&b<n_)return d->original[detail::ordered_slot(a,b,o)];
        if(op!=Op::difference&&b<a)std::swap(a,b);
        if(auto d=std::get_if<detail::Compact>(&data_)){if(n_>0&&n_<=6&&a<n_&&b<n_)return d->original[detail::triangular_slot(n_,a,b,o)];return probe_compact(d->derived,a,b,o);}
        if(auto d=std::get_if<detail::Ordered>(&data_))return probe_compact(d->derived,a,b,o);
        if(auto d=std::get_if<detail::WideDense>(&data_)){if(a<n_&&b<n_)return d->original[detail::triangular_slot(n_,a,b,o)];return probe_wide(d->derived,a,b,o);}
        return probe_wide(std::get<detail::WideFull>(data_),a,b,o);
    }
private:
    static size_t probe_compact(const std::array<uint64_t,64>& table,size_t a,size_t b,unsigned o) noexcept {auto e=table[detail::slot_hash(a,b,o)&63];return (e&~detail::id_mask)==(detail::packed_key(a,b,o)<<20)?size_t(e&detail::id_mask):0;}
    template<size_t N>static size_t probe_wide(const std::array<detail::WideEntry,N>& table,size_t a,size_t b,unsigned o) noexcept {auto& e=table[detail::slot_hash(a,b,o)&(N-1)];return e.key==((uint64_t(a)<<32)|(uint64_t(b)<<2)|o)?e.result:0;}
public:
    void clear() noexcept {std::visit([](auto& d){d=std::decay_t<decltype(d)>{};},data_);}
    size_t derived_capacity() const noexcept {return std::holds_alternative<detail::WideDense>(data_)?32:64;}
};
}
