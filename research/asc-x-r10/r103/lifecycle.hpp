#pragma once
#include "cert_combined.hpp"
namespace ascx::r103l {
// An immutable recipe index and bounded materialization adapter for F. No
// implicit witness provenance for arbitrary Boolean results; refusal is explicit.
using P=r8::Portfolio;
class Recipe {
    P set_;
    std::shared_ptr<const std::vector<U>> source_;
    r8::Limits limits_;
    Recipe(P p,std::vector<U> w,r8::Limits lim):set_(std::move(p)),source_(std::make_shared<const std::vector<U>>(std::move(w))),limits_(lim){}
public:
    static Recipe build(std::vector<U> w,r8::Limits lim={}){auto p=P::build(w,lim);return Recipe(std::move(p),std::move(w),lim);}
    bool query(U x)const{return set_.query(x);}
    Count count()const{return set_.count();}
    std::vector<U> values(size_t cap=262144)const{return set_.values(cap);}
    Recipe append(U weight)const{auto p=set_.append(weight,limits_);auto w=*source_;w.push_back(weight);return Recipe(std::move(p),std::move(w),limits_);}
    std::optional<std::vector<size_t>> witness(U target,size_t rebuilds=64)const{return set_.witness(target,limits_,rebuilds);}
    std::optional<std::pair<U,U>> split(const Recipe& right,U target,size_t cap=4096,size_t graph_budget=1000000)const{
        auto a=count(),b=right.count();bool reverse=a.full||(!b.full&&b.low<a.low);auto small=reverse?b:a;
        if(!small.full&&small.low<=cap)return set_.split(right.set_,target,cap);
        r9::SplitGraph l(*source_),r(*right.source_);return l.split(r,target,graph_budget);
    }
};
// Count before conversion, then use an existing bounded materializer. F's
// operand and result lifetimes are not changed. This does not claim a byte cap.
inline std::vector<U> values(const r103f::Session& s,r103f::Session::Handle h,size_t cap=262144){
    const auto& result=s.get(h);auto c=s.count(h);if(c.full||c.low>cap)throw AlgebraResource{};
    return std::visit([&](auto const& x)->std::vector<U>{using T=std::decay_t<decltype(x)>;
        if constexpr(std::is_same_v<T,r103d::Engine>)return x.numeric().values(cap);
        else if(auto p=std::get_if<P>(&x.value))return p->values(cap);
        else {auto product=x.materialize();if(!product)throw std::logic_error("materialization invariant");return product->values(cap);}
    },result);
}
}
