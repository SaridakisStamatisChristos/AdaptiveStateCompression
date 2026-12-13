#pragma once
#include "../r104/lifecycle.hpp"
#include "../../asc-x-r9/adaptive/plans.hpp"
namespace ascx::r104q {
// Conservative structural routing: preserve the historical small-set lookup
// strategy, use the new certificate for large separable recipes, and recognize
// equal-weight same-step arithmetic progressions without sorting or enumeration.
class SplitPlan {
    std::optional<r104::SplitPlan> certified_;std::optional<r9::SplitPlan> historical_;
    struct AP {U step,last_a,last_b;};std::optional<AP> ap_;
    static std::optional<std::pair<U,U>> constant(std::span<const U> w){U step=0,n=0;for(U x:w)if(x){if(step&&x!=step)return {};step=x;++n;}if(!step)return std::pair<U,U>{0,0};return std::pair{step,std::min(n,MAX/step)*step};}
public:
    SplitPlan(const std::vector<U>& a,const std::vector<U>& b){if(a.size()>4096||b.size()>4096)throw AlgebraResource{};auto x=constant(a),y=constant(b);if(x&&y&&(!x->first||!y->first||x->first==y->first)){ap_=AP{std::max<U>(1,std::max(x->first,y->first)),x->second,y->second};return;}
        if(a.size()<=64&&b.size()<=64-a.size()&&(a.size()>18||b.size()>18))certified_.emplace(a,b);else historical_.emplace(a,b);}
    std::optional<std::pair<U,U>> split(U t)const{if(ap_){auto [g,a,b]=*ap_;if(t%g)return {};U x=t>b?t-b:0;if(x>a)return {};return std::pair{x,t-x};}if(certified_)return certified_->split(t);return historical_->split(t);}
};
// Single-recipe conversion avoids allocating a session result bank when the
// operation's public contract requires only a compiled recipe and its values.
class Materialization {
    r104::DirectEngine engine_;
public:
    explicit Materialization(std::span<const U> w):engine_(r104::DirectEngine::build(w,r104::Sparse::Mode::automatic,256)){}
    std::vector<U> values(size_t cap=262144)const{return engine_.values(cap);}
    Count count()const{return engine_.count();}bool query(U v)const{return engine_.query(v);}
};
}
