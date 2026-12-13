#pragma once
#include "direct_engine.hpp"
#include "../r103/i_basis.hpp"
#include "../../asc-x-r9/src/r9.hpp"
namespace ascx::r104 {
// Reusable, immutable witness index. Numeric duplicates retain a valid original
// index mask; nonnegative weights make overflow pruning exact at every prefix.
class WitnessPlan {
    struct Row {U sum,mask;};
    std::vector<U> weights_;std::vector<Row> rows_;std::optional<r103i::BlockIndex> cert_;std::optional<P> fallback_;
    static std::vector<Row> build_rows(std::span<const U> w,size_t cap){
        if(w.size()>64||!cap)throw AlgebraResource{};
        std::vector<Row> v{{0,0}};
        for(size_t i=0;i<w.size();++i){U x=w[i];if(!x)continue;size_t end=size_t(std::upper_bound(v.begin(),v.end(),MAX-x,[](U z,const Row& r){return z<r.sum;})-v.begin());
            if(!end)continue;std::vector<Row> out;out.reserve(std::min(cap,v.size()+end));size_t a=0,b=0;
            auto emit=[&](Row r){if(!out.empty()&&out.back().sum==r.sum)return;if(out.size()==cap)throw AlgebraResource{};out.push_back(r);};
            while(a<v.size()||b<end){if(b==end||(a<v.size()&&v[a].sum<=v[b].sum+x))emit(v[a++]);else{emit({v[b].sum+x,v[b].mask|(U(1)<<i)});++b;}}v.swap(out);
        }return v;
    }
public:
    explicit WitnessPlan(std::vector<U> w,size_t row_cap=262144):weights_(std::move(w)){
        if(weights_.size()>4096||row_cap>262144)throw AlgebraResource{};
        // Bounded precomputation based only on recipe cardinality, not timings.
        if(weights_.size()<=18&&row_cap>=(size_t(1)<<weights_.size()))rows_=build_rows(weights_,row_cap);
        else if(weights_.size()<=64)cert_=r103i::BlockIndex::build(weights_,{64,262144});
        if(rows_.empty()&&!cert_)fallback_=P::build(weights_);
    }
    std::optional<std::vector<size_t>> witness(U target)const{
        if(fallback_)return fallback_->witness(target);
        U mask=0;if(cert_){auto x=cert_->decode(target);if(!x)return {};mask=*x;}
        else {auto it=std::lower_bound(rows_.begin(),rows_.end(),target,[](const Row& r,U x){return r.sum<x;});if(it==rows_.end()||it->sum!=target)return {};mask=it->mask;}
        std::vector<size_t> out;out.reserve(std::popcount(mask));while(mask){unsigned i=std::countr_zero(mask);mask&=mask-1;out.push_back(i);}return out;
    }
    size_t row_payload_bytes()const noexcept {return rows_.capacity()*sizeof(Row);}
    const char* kind()const noexcept{return cert_?"certificate":fallback_?"bounded_rebuild":"exact_mask_index";}
};
// The concatenated recipe certificate is a constructive Minkowski witness:
// partition the decoded mask by input provenance, with no arbitrary Boolean
// provenance invented. For small explicit sets, monotone two-pointer search.
class SplitPlan {
    std::vector<U> weights_,left_,right_;size_t nleft_=0;
    std::optional<r103i::BlockIndex> cert_;std::optional<P> large_;std::optional<r9::SplitGraph> ga_,gb_;bool reverse_=false;
public:
    explicit SplitPlan(const std::vector<U>& a,const std::vector<U>& b,size_t cap=4096):nleft_(a.size()){
        if(a.size()>4096||b.size()>4096||cap>262144)throw AlgebraResource{};
        // Avoid a speculative large certificate for ordinary small explicit
        // recipes; larger separated products can be decoded in one pass.
        if(a.size()<=64&&b.size()<=64-a.size()&&(a.size()>18||b.size()>18)){
            weights_=a;weights_.insert(weights_.end(),b.begin(),b.end());cert_=r103i::BlockIndex::build(weights_,{64,262144});if(cert_)return;weights_.clear();
        }
        auto x=P::build(a),y=P::build(b);auto cx=x.count(),cy=y.count();
        bool small_x=!cx.full&&cx.low<=cap,small_y=!cy.full&&cy.low<=cap;
        if(small_x&&small_y){left_=x.values(cap);right_=y.values(cap);return;}
        if(small_x||small_y){reverse_=!small_x;left_=(reverse_?y:x).values(cap);large_.emplace(reverse_?std::move(x):std::move(y));return;}
        ga_.emplace(a);gb_.emplace(b);
    }
    std::optional<std::pair<U,U>> split(U target)const{
        if(cert_){auto m=cert_->decode(target);if(!m)return {};U mask=*m,a=0,b=0;while(mask){unsigned i=std::countr_zero(mask);mask&=mask-1;U& z=i<nleft_?a:b;if(weights_[i]>MAX-z)throw std::logic_error("split certificate overflow");z+=weights_[i];}if(a>target||b!=target-a)throw std::logic_error("split certificate invariant");return std::pair{a,b};}
        if(ga_)return ga_->split(*gb_,target);
        if(large_){for(U x:left_){if(x>target)break;if(large_->query(target-x))return reverse_?std::pair{target-x,x}:std::pair{x,target-x};}return {};}
        size_t i=0,j=right_.size();while(i<left_.size()&&j){U x=left_[i];if(x>target)break;U y=right_[j-1],need=target-x;if(y==need)return std::pair{x,y};if(y>need)--j;else ++i;}return {};
    }
    size_t explicit_payload_bytes()const noexcept{return (left_.capacity()+right_.capacity()+weights_.capacity())*sizeof(U);}
};
}
