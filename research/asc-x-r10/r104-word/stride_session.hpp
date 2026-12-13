#pragma once
#include "../r104/direct_engine.hpp"
#include "../r104-repair/fast_engine.hpp"
#include "stride_engine.hpp"
#include "../r104/lifecycle.hpp"
#include "../r103/i_view.hpp"
#include "../r104/hot_cache.hpp"
namespace ascx::r104aa {
using r104repair::FastEngine;using P=r8::Portfolio;using r103d::Sparse;using r103d::PackedCache;
template<bool Fast,bool Tiny=false,bool Stack=false> class Session {
    using Engine=std::conditional_t<Tiny,StrideEngine,std::conditional_t<Fast,FastEngine,r104::DirectEngine>>;
    using View=r103i::ViewPlan;struct Result {
        std::variant<Engine,View::Boolean,std::unique_ptr<View::SumBox>> value;
        Count cardinality;
        explicit Result(Engine e):value(std::move(e)),cardinality(std::get<Engine>(value).count()){}
        explicit Result(View::Result v):value(convert(std::move(v))),cardinality(std::visit([](auto const& x)->Count{if constexpr(std::is_same_v<std::decay_t<decltype(x)>,std::unique_ptr<View::SumBox>>)return x->count();else return x.count();},value)){}
        using Storage=decltype(value);
        static Storage convert(View::Result v){if(auto p=std::get_if<P>(&v.value))return Engine::from_portfolio(std::move(*p));if(auto b=std::get_if<View::Boolean>(&v.value))return std::move(*b);return std::make_unique<View::SumBox>(std::move(std::get<View::SumBox>(v.value)));}
        bool query(U x)const{return std::visit([&](auto const& r){if constexpr(std::is_same_v<std::decay_t<decltype(r)>,std::unique_ptr<View::SumBox>>)return r->query(x);else return r.query(x);},value);}
        Count count()const noexcept{return cardinality;}
        Engine numeric()const{if(auto e=std::get_if<Engine>(&value))return Engine::from_portfolio(e->numeric());auto product=std::visit([](auto const& r)->r103i::ProductSet {using T=std::decay_t<decltype(r)>;if constexpr(std::is_same_v<T,Engine>)throw std::logic_error("engine conversion");else if constexpr(std::is_same_v<T,View::Boolean>)return r.materialize();else return r->materialize();},value);od8::Arena ar;auto root=product.graph(ar);return Engine::from_portfolio(P::restore(ar.snapshot(root)));}
    };static inline std::atomic<U> sequence{1};U owner_;uint32_t limit_,live_=0;size_t expected_;std::vector<std::vector<U>> recipes_;std::vector<Result> results_;std::optional<View> view_;r104::HotCache<true> cache_;
    static U issue(){U n=sequence.load(std::memory_order_relaxed);for(;;){if(n==MAX)throw AlgebraResource{};if(sequence.compare_exchange_weak(n,n+1,std::memory_order_relaxed))return n;}}
    static bool plan(const std::vector<std::vector<U>>& w){size_t n=0,large=0;for(auto& v:w){if(v.size()>64-n)return false;n+=v.size();large=std::max(large,v.size());}return large>18;}
public:
    struct Handle{U owner;size_t id;};
    explicit Session(std::vector<std::vector<U>> w,size_t limit=1024,size_t expected=256):owner_(issue()),limit_(uint32_t(limit)),expected_(expected),recipes_(std::move(w)),cache_(recipes_.size(),limit){if(recipes_.size()>limit||limit>=(size_t(1)<<30))throw AlgebraResource{};results_.reserve(std::min<size_t>(limit,std::max<size_t>(8,recipes_.size())));if(plan(recipes_)){view_.emplace(recipes_);if(!view_->symbolic())view_.reset();}for(size_t i=0;i<recipes_.size();++i){if(view_)results_.emplace_back(view_->compose(i,i,Op::intersect));else results_.emplace_back(Engine::build(recipes_[i],Sparse::Mode::automatic,expected_));}live_=uint32_t(results_.size());}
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
        auto make=[&]()->Result{bool recipes=a.id<recipes_.size()&&b.id<recipes_.size();if(recipes&&view_)return Result(view_->compose(a.id,b.id,op));
            // Every pair of subset sums corresponds to a subset of the concatenated
            // recipe and conversely. Nonnegative weights make overflow clipping exact.
            if(recipes&&op==Op::minkowski&&recipes_[a.id].size()<=4096&&recipes_[b.id].size()<=4096-recipes_[a.id].size()){try{auto& x=recipes_[a.id];auto& y=recipes_[b.id];if constexpr(Stack){if(x.size()+y.size()<=64){std::array<U,64> w;std::copy(x.begin(),x.end(),w.begin());std::copy(y.begin(),y.end(),w.begin()+x.size());return Result(Engine::build(std::span<const U>(w.data(),x.size()+y.size()),Sparse::Mode::automatic,expected_));}}auto w=x;w.insert(w.end(),y.begin(),y.end());return Result(Engine::build(w,Sparse::Mode::automatic,expected_));}catch(const od8::Resource&){}catch(const AlgebraResource&){} }
            if(auto l=std::get_if<Engine>(&get(a).value))if(auto r=std::get_if<Engine>(&get(b).value))return Result(Engine::compose(*l,*r,op));
            auto l=get(a).numeric(),r=get(b).numeric();return Result(Engine::compose(l,r,op));};auto r=make();size_t k=results_.size();results_.push_back(std::move(r));live_=uint32_t(results_.size());return k;});return {owner_,i};}
public:
    std::vector<U> values(Handle h,size_t cap=262144) const {
        const auto& z=get(h);auto c=z.count();if(c.full||c.low>cap)throw AlgebraResource{};
        return std::visit([&](auto const& r)->std::vector<U>{using T=std::decay_t<decltype(r)>;
            if constexpr(std::is_same_v<T,Engine>)return r.values(cap);
            else if constexpr(std::is_same_v<T,View::Boolean>)return r.materialize().values(cap);
            else return r->materialize().values(cap);
        },z.value);
    }
    // Only original recipes have a constructive subset provenance.
    r104::WitnessPlan witness_plan(Handle h) const { (void)get(h); if(h.id>=recipes_.size())throw std::invalid_argument("derived handle has no recipe provenance");return r104::WitnessPlan(recipes_[h.id]); }
    r104::SplitPlan split_plan(Handle a,Handle b) const { (void)get(a);(void)get(b);if(a.id>=recipes_.size()||b.id>=recipes_.size())throw std::invalid_argument("derived handle has no recipe provenance");return r104::SplitPlan(recipes_[a.id],recipes_[b.id]); }
    Session appended(Handle h,U w) const { (void)get(h);if(h.id>=recipes_.size())throw std::invalid_argument("derived handle has no recipe provenance");auto v=recipes_[h.id];if(v.size()>=4096)throw AlgebraResource{};v.push_back(w);return Session({std::move(v)},limit_,expected_); }
    bool query(Handle h,U x)const{return get(h).query(x);}Count count(Handle h)const{return get(h).count();}void clear_cache(){cache_.clear();}
};
}
