#pragma once
#include "../r104-bank/descriptor_view.hpp"
namespace ascx::r104ae {
// Uniform nonoverlapping radix fields. The certificate is based only on recipe
// contents, and never on the workload name, query distribution or timing.
class Uniform {
    unsigned width_,base_,n_; U lanes_,high_,span_,digit_mask_; Count sum3_{};
    std::array<U,64> coefficients_{};
    static U mask(unsigned n){return n==64?MAX:(U(1)<<n)-1;}
    U equal_lanes(U x,U digit)const noexcept {U d=x^(lanes_*digit);return ~(((d|high_)-lanes_)|d)&high_;}
    bool original(U x,U c)const noexcept {U chosen=(x>>std::countr_zero(c))&lanes_;return chosen*c==x;}
    std::array<U,4> digits(size_t a,size_t b)const noexcept {U c=coefficients_[a],d=coefficients_[b];return {0,std::min(c,d),std::max(c,d),c+d};}
    Count power(unsigned k)const {Count c{1,false};for(unsigned i=0;i<n_;++i)c=multiply(c,k);return c;}
    std::vector<U> enumerate(const U* d,size_t k,bool skip_zero=false)const {
        std::vector<U> v{0};for(unsigned j=0;j<n_;++j){size_t m=v.size();v.reserve(m*k);for(size_t i=1;i<k;++i){U add=d[i]<<(base_+j*width_);for(size_t h=0;h<m;++h)v.push_back(v[h]+add);}}if(skip_zero)v.erase(v.begin());return v;
    }
public:
    static std::optional<Uniform> certify(const std::vector<std::vector<U>>& w){
        if(w.empty()||w.size()>64||w.front().size()<2||w.front().size()>64)return {};
        unsigned n=unsigned(w.front().size());if(n>64/w.size())return {};
        unsigned base=64,lo=64,hi=0;U total=0;
        for(size_t j=0;j<w.size();++j){if(w[j].size()!=n)return {};for(U x:w[j]){if(!x||x>MAX-total)return {};total+=x;unsigned k=std::countr_zero(x);base=std::min(base,k);if(j==0){lo=std::min(lo,k);hi=std::max(hi,k);}}}
        if(hi==lo||(hi-lo)%(n-1))return {};unsigned width=(hi-lo)/(n-1);if(!width||width>8||n>(64-base)/width)return {};
        Uniform u{};u.n_=n;u.base_=base;u.width_=width;u.digit_mask_=mask(width);u.span_=mask(n*width);u.lanes_=0;
        for(unsigned i=0;i<n;++i)u.lanes_|=U(1)<<(i*width);u.high_=u.lanes_<<(width-1);
        for(size_t j=0;j<w.size();++j){U minv=*std::min_element(w[j].begin(),w[j].end());U c=minv>>base;if(!c||c>u.digit_mask_||(c<<base)!=minv)return {};unsigned cb=std::countr_zero(c);U seen=0;for(U x:w[j]){unsigned k=std::countr_zero(x);if(k<base+cb||(k-base-cb)%width)return {};unsigned i=(k-base-cb)/width;if(i>=n||x!=(c<<(base+i*width))||(seen&(U(1)<<i)))return {};seen|=U(1)<<i;}if(seen!=mask(n))return {};u.coefficients_[j]=c;}
        U combined=0;for(size_t j=0;j<w.size();++j){combined+=u.coefficients_[j];if(combined>u.digit_mask_)return {};}
        if(width>=2)u.sum3_=u.power(3);
        return u;
    }
    bool supports(size_t a,size_t b,Op op)const noexcept{return op!=Op::minkowski||coefficients_[a]+coefficients_[b]<=digit_mask_;}
    Count count(size_t a,size_t b,Op op)const {bool same=coefficients_[a]==coefficients_[b];Count c=n_==64?Count{0,true}:Count{U(1)<<n_,false};switch(op){case Op::intersect:return same?c:Count{1,false};case Op::difference:return same?Count{}:Count{c.low-1,false};case Op::unite:if(same)return c;return {c.low*2-1,false};case Op::minkowski:return same?sum3_:(n_==32?Count{0,true}:Count{U(1)<<(2*n_),false});}throw std::invalid_argument("op");}
    bool query(size_t a,size_t b,Op op,U target)const noexcept {
        if((target>>base_)>span_||(base_&&(target&mask(base_))))return false;U x=target>>base_;U c=coefficients_[a],d=coefficients_[b];
        switch(op){case Op::intersect:return c==d?original(x,c):x==0;case Op::unite:return original(x,c)||original(x,d);case Op::difference:return c!=d&&x!=0&&original(x,c);case Op::minkowski:if((c&d)==0){U l=((x>>std::countr_zero(c))&lanes_)*c,r=((x>>std::countr_zero(d))&lanes_)*d;return (l|r)==x;}return (equal_lanes(x,0)|equal_lanes(x,c)|equal_lanes(x,d)|equal_lanes(x,c+d))==high_;}return false;
    }
    std::vector<U> values(size_t a,size_t b,Op op,size_t cap)const {
        auto c=count(a,b,op);if(c.full||c.low>cap||c.low>std::vector<U>{}.max_size())throw AlgebraResource{};U l=coefficients_[a],r=coefficients_[b];U x[]{0,l},y[]{0,r};
        if(op==Op::intersect)return l==r?enumerate(x,2):std::vector<U>{0};if(op==Op::difference)return l==r?std::vector<U>{}:enumerate(x,2,true);
        if(op==Op::unite){auto v=enumerate(x,2);if(l==r)return v;auto w=enumerate(y,2,true);v.insert(v.end(),w.begin(),w.end());std::sort(v.begin(),v.end());return v;}
        auto d=digits(a,b);if(l==r){U z[]{0,l,l+r};return enumerate(z,3);}return enumerate(d.data(),4);
    }
};
}
