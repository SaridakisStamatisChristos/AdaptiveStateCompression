#pragma once
#include "r9.hpp"
namespace ascx::r9 {
class SplitPlan {
    P a_,b_; bool reverse_=false;std::vector<U> small_;std::optional<SplitGraph> ga_,gb_;
public:
    SplitPlan(const std::vector<U>& a,const std::vector<U>& b,size_t cap=4096):a_(P::build(a)),b_(P::build(b)){
        auto x=a_.count(),y=b_.count();reverse_=x.full||(!y.full&&y.low<x.low);auto c=reverse_?y:x;
        if(!c.full&&c.low<=cap)small_=(reverse_?b_:a_).values(cap);else{ga_.emplace(a);gb_.emplace(b);}
    }
    std::optional<std::pair<U,U>> split(U target)const{if(ga_)return ga_->split(*gb_,target);auto& large=reverse_?a_:b_;for(U x:small_){if(x>target)break;if(large.query(target-x))return reverse_?std::pair{target-x,x}:std::pair{x,target-x};}return {};}
};
class WitnessPlan {
    P full_;std::vector<P> prefix_;std::vector<U> weights_;
public:
    explicit WitnessPlan(std::vector<U> w):full_(P::build(w)),weights_(std::move(w)){
        std::string kind=full_.kind();if(kind=="ap"||kind=="block")return;
        prefix_.push_back(P::build(std::vector<U>{}));for(U x:weights_)prefix_.push_back(prefix_.back().append(x));
    }
    std::optional<std::vector<size_t>> witness(U target)const{if(prefix_.empty())return full_.witness(target);if(!full_.query(target))return {};std::vector<size_t> out;for(size_t n=weights_.size();n&&target;--n){if(prefix_[n-1].query(target))continue;U x=weights_[n-1];if(x>target)throw std::logic_error("prefix witness invariant");target-=x;out.push_back(n-1);}if(target)throw std::logic_error("prefix witness invariant");return out;}
};
}
