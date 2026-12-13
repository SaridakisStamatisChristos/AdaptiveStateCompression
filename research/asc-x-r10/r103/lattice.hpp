#pragma once
#include "inplace.hpp"
namespace ascx::r103d {
using r102::Sparse;using r102::P;using r102::build_sparse;using r102::boolean_sorted;
class Engine {
    using Rep=std::variant<r8::AP,r8::Dense,Sparse,P>;Rep rep_;
    explicit Engine(Rep r):rep_(std::move(r)){}
public:
    static Engine build(std::span<const U> w,Sparse::Mode mode=Sparse::Mode::automatic,size_t expected=8192){
        if(w.size()>4096)throw AlgebraResource{};U g=0,total=0;bool overflow=false;size_t n=0;for(U x:w)if(x){++n;if(g!=1)g=std::gcd(g,x);if(!overflow){if(x>MAX-total)overflow=true;else total+=x;}}
        if(!n)return Engine(r8::AP{});U span=overflow?MAX:total/g;bool dense=span<1048576&&(n>18||span/64+1<=(U(1)<<n)/2);if(dense){if(auto a=r8::complete(w))return Engine(*a);return Engine(r8::Dense::build(w,g,span));}
        if(n<=18)return Engine(Sparse(build_sparse(w),mode,expected));return Engine(P::build(w));
    }
    bool query(U x)const{return std::visit([&](auto const& r){return r.query(x);},rep_);}Count count()const{return std::visit([](auto const& r){return r.count();},rep_);}
    const char* kind()const{if(auto s=std::get_if<Sparse>(&rep_))return s->hashed()?"direct_hash":"fast_radix";if(std::holds_alternative<r8::Dense>(rep_))return "dense";if(std::holds_alternative<r8::AP>(rep_))return "ap";return std::get<P>(rep_).kind();}
    static Engine from_portfolio(P p){return Engine(std::move(p));}
    P numeric()const{if(auto p=std::get_if<P>(&rep_))return *p;if(auto s=std::get_if<Sparse>(&rep_))return P::from_values(s->values());if(auto a=std::get_if<r8::AP>(&rep_)){std::vector<uint8_t> v{'A','S','C','X','A','P','0','1'};for(U x:{a->step,a->first,a->last})for(unsigned i=0;i<8;++i)v.push_back(static_cast<uint8_t>(x>>(8*i)));return P::restore(v);}const auto& d=std::get<r8::Dense>(rep_);std::vector<U> v;for(size_t i=0;i<d.bits.size();++i){U z=d.bits[i];while(z){unsigned b=std::countr_zero(z);z&=z-1;v.push_back((U(i)*64+b)*d.step);}}return P::from_values(std::move(v));}
    static Engine compose(const Engine& a,const Engine& b,Op op){
        if(unsigned(op)>3)throw std::invalid_argument("op");
        if(auto l=std::get_if<r8::Dense>(&a.rep_))if(auto r=std::get_if<r8::Dense>(&b.rep_))if(l->step==r->step&&op!=Op::minkowski){size_t n=op==Op::unite?std::max(l->bits.size(),r->bits.size()):op==Op::intersect?std::min(l->bits.size(),r->bits.size()):l->bits.size();r8::Dense z{l->step,std::vector<U>(n),0};for(size_t i=0;i<n;++i){U x=i<l->bits.size()?l->bits[i]:0,y=i<r->bits.size()?r->bits[i]:0;z.bits[i]=op==Op::unite?x|y:op==Op::intersect?x&y:x&~y;z.count_+=std::popcount(z.bits[i]);}return Engine(std::move(z));}
        if(auto l=std::get_if<r8::Dense>(&a.rep_))if(auto r=std::get_if<r8::Dense>(&b.rep_))if(l->step!=r->step&&op!=Op::minkowski){
            // Every occupied coordinate i encodes i*step without overflow.
            // Intersection and difference retain an input lattice; union uses gcd.
            auto each=[](const r8::Dense& d,auto emit){for(size_t i=0;i<d.bits.size();++i){U bits=d.bits[i];while(bits){unsigned k=std::countr_zero(bits);bits&=bits-1;U n=U(i)*64+k;if(n>MAX/d.step)throw std::logic_error("dense coordinate overflow");emit(n,n*d.step);}}};
            if(op!=Op::unite){const r8::Dense* x=l;const r8::Dense* y=r;if(op==Op::intersect&&r->count_<l->count_)std::swap(x,y);r8::Dense z{x->step,std::vector<U>(x->bits.size()),0};each(*x,[&](U n,U v){if(y->query(v)==(op==Op::intersect)){z.bits[n/64]|=U(1)<<(n%64);++z.count_;}});return Engine(std::move(z));}
            U g=std::gcd(l->step,r->step);auto high=[](const r8::Dense& d)->U{for(size_t i=d.bits.size();i--;){U bits=d.bits[i];if(bits){U n=U(i)*64+std::bit_width(bits)-1;if(n>MAX/d.step)throw std::logic_error("dense coordinate overflow");return n*d.step;}}return 0;};
            U top=std::max(high(*l),high(*r))/g;if(top<1048576){r8::Dense z{g,std::vector<U>(size_t(top/64+1)),0};auto add=[&](U,U v){U n=v/g;z.bits[n/64]|=U(1)<<(n%64);};each(*l,add);each(*r,add);for(U v:z.bits)z.count_+=std::popcount(v);return Engine(std::move(z));}
        }
        if(auto l=std::get_if<Sparse>(&a.rep_))if(auto r=std::get_if<Sparse>(&b.rep_))try{return Engine(Sparse(op==Op::minkowski?sumset_dispatch(l->values(),r->values()):boolean_sorted(l->values(),r->values(),op),Sparse::Mode::automatic,256));}catch(const AlgebraResource&){}
        if(auto l=std::get_if<P>(&a.rep_))if(auto r=std::get_if<P>(&b.rep_))return Engine(P::compose(*l,*r,op));return Engine(P::compose(a.numeric(),b.numeric(),op));
    }
};
using PackedCache=r101::PackedCache;
class Session {
    using View=r9::ViewPlan;using Result=std::variant<Engine,View::Result>;static inline std::atomic<U> sequence{1};U owner_;size_t limit_,expected_;std::vector<std::vector<U>> recipes_;std::vector<Result> results_;std::optional<View> view_;PackedCache cache_;
    static U issue(){U n=sequence.load(std::memory_order_relaxed);for(;;){if(n==MAX)throw AlgebraResource{};if(sequence.compare_exchange_weak(n,n+1,std::memory_order_relaxed))return n;}}
    static bool plan(const std::vector<std::vector<U>>& w){size_t n=0,large=0;for(auto& v:w){if(v.size()>64-n)return false;n+=v.size();large=std::max(large,v.size());}return large>18;}
public:
    struct Handle{U owner;size_t id;};
    explicit Session(std::vector<std::vector<U>> w,size_t limit=1024,size_t expected=256):owner_(issue()),limit_(limit),expected_(expected),recipes_(std::move(w)){if(recipes_.size()>limit||limit>=(size_t(1)<<30))throw AlgebraResource{};results_.reserve(std::min<size_t>(limit,64));if(plan(recipes_)){view_.emplace(recipes_);if(!view_->symbolic())view_.reset();}for(size_t i=0;i<recipes_.size();++i){if(view_)results_.emplace_back(view_->compose(i,i,Op::intersect));else results_.emplace_back(Engine::build(recipes_[i],Sparse::Mode::automatic,expected_));}}
    Session(const Session&)=delete;Session& operator=(const Session&)=delete;
    Handle operand(size_t i)const{if(i>=recipes_.size())throw std::out_of_range("operand");return {owner_,i};}
    const Result& get(Handle h)const{if(h.owner!=owner_||h.id>=results_.size())throw std::invalid_argument("foreign or invalid handle");return results_[h.id];}
    Handle compose(Handle a,Handle b,Op op){(void)get(a);(void)get(b);if(unsigned(op)>3)throw std::invalid_argument("op");if(a.id==b.id&&(op==Op::unite||op==Op::intersect))return a;auto i=cache_.get(a.id,b.id,op,[&]{if(results_.size()>=limit_)throw AlgebraResource{};
        auto make=[&]()->Result{bool recipes=a.id<recipes_.size()&&b.id<recipes_.size();if(recipes&&view_)return view_->compose(a.id,b.id,op);
            // Every pair of subset sums corresponds to a subset of the concatenated
            // recipe and conversely. Nonnegative weights make overflow clipping exact.
            if(recipes&&op==Op::minkowski&&recipes_[a.id].size()<=4096&&recipes_[b.id].size()<=4096-recipes_[a.id].size()){auto w=recipes_[a.id];w.insert(w.end(),recipes_[b.id].begin(),recipes_[b.id].end());try{return Engine::build(w,Sparse::Mode::automatic,expected_);}catch(const od8::Resource&){}catch(const AlgebraResource&){} }
            if(auto l=std::get_if<Engine>(&get(a)))if(auto r=std::get_if<Engine>(&get(b)))return Engine::compose(*l,*r,op);
            auto convert=[&](Handle h){const auto& z=get(h);if(auto p=std::get_if<Engine>(&z))return p->numeric();const auto& v=std::get<View::Result>(z);if(auto p=std::get_if<P>(&v.value))return *p;auto product=v.materialize();if(!product)throw std::logic_error("view conversion");od8::Arena ar;auto root=product->graph(ar);return P::restore(ar.snapshot(root));};return Engine::from_portfolio(P::compose(convert(a),convert(b),op));};auto r=make();size_t k=results_.size();results_.push_back(std::move(r));return k;});return {owner_,i};}
    bool query(Handle h,U x)const{return std::visit([&](auto const& r){return r.query(x);},get(h));}Count count(Handle h)const{return std::visit([](auto const& r){return r.count();},get(h));}void clear_cache(){cache_.clear();}
};
}
