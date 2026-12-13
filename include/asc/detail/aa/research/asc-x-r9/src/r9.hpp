#pragma once
#include "portfolio_r8.hpp"
#include <map>
#include <set>
#include <tuple>
namespace ascx::r9 {
using P=r8::Portfolio;
// Exact application-level result cache: immutable handles, manager-local ownership.
// Retains bounded numbers of operands/results, not a byte-accounting allocator.
class Session {
    struct State { std::vector<std::shared_ptr<const P>> sets; std::map<std::tuple<std::size_t,std::size_t,unsigned>,std::size_t> cache; std::size_t limit; explicit State(std::size_t n):limit(n){} };
    std::shared_ptr<State> state_;
public:
    class Handle {
        std::shared_ptr<State> owner_; std::size_t id_;
        friend class Session;
        Handle(std::shared_ptr<State> s,std::size_t i):owner_(std::move(s)),id_(i){}
    public:
        const P& get()const{if(!owner_)throw std::invalid_argument("invalid handle");return *owner_->sets.at(id_);}
        bool same(const Handle& h)const{return owner_==h.owner_&&id_==h.id_;}
    };
    explicit Session(std::size_t limit=1024):state_(std::make_shared<State>(limit)){}
    Handle insert(P p){if(state_->sets.size()>=state_->limit)throw AlgebraResource{};auto i=state_->sets.size();state_->sets.push_back(std::make_shared<const P>(std::move(p)));return Handle(state_,i);}
    Handle compile(const std::vector<U>& w){return insert(P::build(w));}
    Handle compose(const Handle& a,const Handle& b,Op op){
        if(a.owner_!=state_||b.owner_!=state_)throw std::invalid_argument("foreign handle");
        unsigned o=static_cast<unsigned>(op);if(o>3)throw std::invalid_argument("operation");
        auto x=a.id_,y=b.id_;if(op!=Op::difference&&y<x)std::swap(x,y);
        auto k=std::tuple{x,y,o};if(auto i=state_->cache.find(k);i!=state_->cache.end())return Handle(state_,i->second);
        if(state_->sets.size()>=state_->limit)throw AlgebraResource{};
        auto result=P::compose(a.get(),b.get(),op);auto i=state_->sets.size();
        auto [it,ok]=state_->cache.emplace(k,i);
        try{return insert(std::move(result));}catch(...){state_->cache.erase(it);throw;}
    }
    void clear_cache(){state_->cache.clear();} // Does not release handles; R12 addresses reclamation.
    std::size_t size()const{return state_->sets.size();}
};
// Bounded exact split over a shared normalized radix DAG, by parity recursion.
// Uses wire-format child references rather than accessing private R8 arena state.
class SplitGraph {
    struct R{U off,id; bool operator==(const R&)const=default;};
    struct N{R l,h;};std::vector<N> nodes_;R root_{};
    static R shift(R r,U v){if(r.id){if(r.off>MAX-v)throw std::logic_error("shift overflow");r.off+=v;}return r;}
    std::array<R,2> parts(R r)const{if(!r.id)return {};U q=r.off/2,p=r.off%2;if(r.id==1){std::array<R,2> a{};a[p]={q,1};return a;}auto n=nodes_.at(r.id);auto l=shift(n.l,q),h=shift(n.h,q+p);return p?std::array<R,2>{h,l}:std::array<R,2>{l,h};}
    bool query(R r,U t)const{while(r.id){if(t<r.off)return false;t-=r.off;if(r.id==1)return t==0;auto n=nodes_.at(r.id);r=t%2?n.h:n.l;t/=2;}return false;}
public:
    explicit SplitGraph(const std::vector<U>& weights){od8::Arena a;auto r=a.build(weights);auto bytes=a.snapshot(r);auto get=[&](size_t pos){U x=0;for(unsigned i=0;i<8;++i)x|=U(bytes[pos+i])<<(8*i);return x;};root_={get(16),get(24)};nodes_.resize(get(8)+2);for(size_t i=2;i<nodes_.size();++i){size_t p=32+32*(i-2);nodes_[i]={{get(p),get(p+8)},{get(p+16),get(p+24)}};}}
    std::optional<std::pair<U,U>> split(const SplitGraph& b,U target,std::size_t budget=1000000)const{
        std::set<std::tuple<U,U,U,U,U>> dead;
        auto go=[&](auto&& self,R x,R y,U t)->std::optional<std::pair<U,U>>{
            if(!budget)throw AlgebraResource{};--budget;
            if(!x.id||!y.id||x.off>t||y.off>t-x.off)return {};
            if(x.id==1){U z=t-x.off;if(b.query(y,z))return std::pair{x.off,z};return {};}
            if(y.id==1){U z=t-y.off;if(query(x,z))return std::pair{z,y.off};return {};}
            auto k=std::tuple{x.off,x.id,y.off,y.id,t};if(dead.contains(k))return {};
            auto l=parts(x),r=b.parts(y);for(unsigned i=0;i<2;++i)for(unsigned j=0;j<2;++j){U s=i+j;if(s>t||((t-s)&1))continue;if(auto z=self(self,l[i],r[j],(t-s)/2))return std::pair{2*z->first+i,2*z->second+j};}dead.insert(k);return {};
        };return go(go,root_,b.root_,target);
    }
};
// Reusable common-basis plan for a known group of subset-sum operands. Certificate
// must cover the entire group, and each local coordinate must fit a 64-bit mask.
// This is an optional preplanned algebra mode, not a timing-oracle selector.
class ProductPlan {
public:
    using Product=r8::ProductSet;
    struct Result {
        std::variant<P,Product> value;
        bool query(U x)const{return std::visit([&](auto const& r){return r.query(x);},value);}
        Count count()const{return std::visit([](auto const& r){return r.count();},value);}
        const char* kind()const{return std::holds_alternative<Product>(value)?"product":"numeric";}
    };
private:
    std::vector<std::vector<U>> inputs_;
    std::vector<Product> products_;
    std::vector<P> fallback_;
public:
    explicit ProductPlan(std::vector<std::vector<U>> inputs):inputs_(std::move(inputs)){
        std::vector<U> w;bool eligible=true;
        for(auto& v:inputs_){if(v.size()>64-w.size()){eligible=false;break;}w.insert(w.end(),v.begin(),v.end());}
        if(eligible)if(auto b=BlockIndex::build(w)){
            eligible=b->blocks()>1;for(size_t i=0;i<b->blocks();++i)eligible&=b->local_size(i)<=64;
            if(eligible){auto basis=std::make_shared<const BlockIndex>(std::move(*b));size_t offset=0;
                for(auto& v:inputs_){U mask=0;for(size_t i=0;i<v.size();++i)mask|=U(1)<<(offset+i);offset+=v.size();products_.push_back(Product::from_weights(basis,mask));}return;}
        }
        for(auto& v:inputs_)fallback_.push_back(P::build(v));
    }
    bool symbolic()const{return !products_.empty();}
    Result compose(size_t a,size_t b,Op op)const{
        if(unsigned(op)>3)throw std::invalid_argument("operation");
        if(symbolic())try{auto& x=products_.at(a);auto& y=products_.at(b);switch(op){case Op::unite:return {x.unite(y)};case Op::intersect:return {x.intersection(y)};case Op::difference:return {x.difference(y)};case Op::minkowski:return {x.minkowski(y)};}}catch(const r8::ProductFallback&){}catch(const r8::ProductResource&){}
        if(symbolic())return {P::compose(P::build(inputs_.at(a)),P::build(inputs_.at(b)),op)};
        return {P::compose(fallback_.at(a),fallback_.at(b),op)};
    }
};

}
