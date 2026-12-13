#pragma once
#include "direct_engine.hpp"
#include "lifecycle.hpp"
#include "../r103/i_view.hpp"
#include "hot_cache.hpp"
namespace ascx::r104p {
using P=r8::Portfolio;using Engine=r104::DirectEngine;using r103d::Sparse;using r103d::PackedCache;
class Session {
    using View=r103i::ViewPlan;using Result=std::variant<Engine,View::Result>;static inline std::atomic<U> sequence{1};U owner_;uint32_t limit_,live_=0;size_t expected_;std::vector<std::vector<U>> recipes_;std::vector<Result> results_;std::optional<View> view_;r104::HotCache<true> cache_;
    static U issue(){U n=sequence.load(std::memory_order_relaxed);for(;;){if(n==MAX)throw AlgebraResource{};if(sequence.compare_exchange_weak(n,n+1,std::memory_order_relaxed))return n;}}
    static bool plan(const std::vector<std::vector<U>>& w){size_t n=0,large=0;for(auto& v:w){if(v.size()>64-n)return false;n+=v.size();large=std::max(large,v.size());}return large>18;}
public:
    struct Handle{U owner;size_t id;};
    explicit Session(std::vector<std::vector<U>> w,size_t limit=1024,size_t expected=256):owner_(issue()),limit_(uint32_t(limit)),expected_(expected),recipes_(std::move(w)),cache_(recipes_.size(),limit){if(recipes_.size()>limit||limit>=(size_t(1)<<30))throw AlgebraResource{};results_.reserve(std::min<size_t>(limit,64));if(plan(recipes_)){view_.emplace(recipes_);if(!view_->symbolic())view_.reset();}for(size_t i=0;i<recipes_.size();++i){if(view_)results_.emplace_back(view_->compose(i,i,Op::intersect));else results_.emplace_back(Engine::build(recipes_[i],Sparse::Mode::automatic,expected_));}live_=uint32_t(results_.size());}
    Session(const Session&)=delete;Session& operator=(const Session&)=delete;
    Handle operand(size_t i)const{if(i>=recipes_.size())throw std::out_of_range("operand");return {owner_,i};}
    const Result& get(Handle h)const{if(h.owner!=owner_||h.id>=live_)throw std::invalid_argument("foreign or invalid handle");return results_[h.id];}
    Handle compose(Handle a,Handle b,Op op){if(a.owner!=owner_||b.owner!=owner_||a.id>=live_||b.id>=live_||unsigned(op)>3)throw std::invalid_argument("invalid operation or handle");if(a.id==b.id&&(op==Op::unite||op==Op::intersect))return a;if(auto p=cache_.probe_valid(a.id,b.id,op))return {owner_,p-1};return miss(a,b,op);}
private:
#if defined(_MSC_VER)
    __declspec(noinline)
#else
    __attribute__((noinline))
#endif
    Handle miss(Handle a,Handle b,Op op){auto i=cache_.get(a.id,b.id,op,[&]{if(results_.size()>=limit_)throw AlgebraResource{};
        auto make=[&]()->Result{bool recipes=a.id<recipes_.size()&&b.id<recipes_.size();if(recipes&&view_)return view_->compose(a.id,b.id,op);
            // Every pair of subset sums corresponds to a subset of the concatenated
            // recipe and conversely. Nonnegative weights make overflow clipping exact.
            if(recipes&&op==Op::minkowski&&recipes_[a.id].size()<=4096&&recipes_[b.id].size()<=4096-recipes_[a.id].size()){auto w=recipes_[a.id];w.insert(w.end(),recipes_[b.id].begin(),recipes_[b.id].end());try{return Engine::build(w,Sparse::Mode::automatic,expected_);}catch(const od8::Resource&){}catch(const AlgebraResource&){} }
            if(auto l=std::get_if<Engine>(&get(a)))if(auto r=std::get_if<Engine>(&get(b)))return Engine::compose(*l,*r,op);
            auto convert=[&](Handle h){const auto& z=get(h);if(auto p=std::get_if<Engine>(&z))return p->numeric();const auto& v=std::get<View::Result>(z);if(auto p=std::get_if<P>(&v.value))return *p;auto product=v.materialize();if(!product)throw std::logic_error("view conversion");od8::Arena ar;auto root=product->graph(ar);return P::restore(ar.snapshot(root));};return Engine::from_portfolio(P::compose(convert(a),convert(b),op));};auto r=make();size_t k=results_.size();results_.push_back(std::move(r));live_=uint32_t(results_.size());return k;});return {owner_,i};}
public:
    std::vector<U> values(Handle h,size_t cap=262144) const {
        return std::visit([&](auto const& r)->std::vector<U>{using T=std::decay_t<decltype(r)>;
            if constexpr(std::is_same_v<T,Engine>)return r.values(cap);
            else {auto c=r.count();if(c.full||c.low>cap)throw AlgebraResource{};if(auto p=std::get_if<P>(&r.value))return p->values(cap);auto product=r.materialize();if(!product)throw std::logic_error("view materialization");return product->values(cap);}
        },get(h));
    }
    // Only original recipes have a constructive subset provenance.
    r104::WitnessPlan witness_plan(Handle h) const { (void)get(h); if(h.id>=recipes_.size())throw std::invalid_argument("derived handle has no recipe provenance");return r104::WitnessPlan(recipes_[h.id]); }
    r104::SplitPlan split_plan(Handle a,Handle b) const { (void)get(a);(void)get(b);if(a.id>=recipes_.size()||b.id>=recipes_.size())throw std::invalid_argument("derived handle has no recipe provenance");return r104::SplitPlan(recipes_[a.id],recipes_[b.id]); }
    Session appended(Handle h,U w) const { (void)get(h);if(h.id>=recipes_.size())throw std::invalid_argument("derived handle has no recipe provenance");auto v=recipes_[h.id];if(v.size()>=4096)throw AlgebraResource{};v.push_back(w);return Session({std::move(v)},limit_,expected_); }
    bool query(Handle h,U x)const{return std::visit([&](auto const& r){return r.query(x);},get(h));}Count count(Handle h)const{return std::visit([](auto const& r){return r.count();},get(h));}void clear_cache(){cache_.clear();}
};
}
