#pragma once
#include "../r104/sparse.hpp"
namespace ascx::r104an {
class Sparse {
    std::vector<U> values_,hash_;std::vector<uint32_t> dir_;unsigned shift_=0;
    unsigned width_bits()const{return std::bit_width(values_.back()-values_.front());}
    unsigned bucket_bits()const{return std::min({16u,width_bits(),unsigned(std::bit_width(values_.size())-2)});}
    bool skewed(size_t expected)const{size_t n=values_.size();if(n<16)return false;if(n<64)return expected>=4*n;if(expected<n/4)return false;unsigned shift=width_bits()-bucket_bits();U last=0,sq=0,run=0;for(U x:values_){U b=(x-values_.front())>>shift;if(run&&b!=last){sq+=run*run;run=0;}++run;last=b;}sq+=run*run;return sq>=8*n||(expected>=4*n&&sq>=4*n);}
    void radix(){if(values_.size()<16)return;unsigned width=width_bits(),k=bucket_bits();shift_=width-k;size_t n=size_t(1)<<k;dir_.resize(n+1);const U base=values_.front();size_t next=0;for(size_t pos=0;pos<values_.size();++pos){size_t b=size_t((values_[pos]-base)>>shift_);while(next<=b)dir_[next++]=uint32_t(pos);}std::fill(dir_.begin()+next,dir_.end(),uint32_t(values_.size()));}
public:
    enum class Mode{radix,hash,automatic};
    // Internal sorted-unique input contract; Engine constructs these values.
    explicit Sparse(std::vector<U> v,Mode mode=Mode::automatic,size_t expected=8192):values_(std::move(v)){
        if(values_.size()>262144)throw AlgebraResource{};
        bool use=values_.size()>=16&&(mode==Mode::hash||(mode==Mode::automatic&&skewed(expected)));
        if(use){hash_.resize(std::bit_ceil(values_.size()*2));size_t mask=hash_.size()-1;for(U x:values_){if(!x)continue;size_t j=od8::mix(x)&mask;unsigned probes=0;while(hash_[j]&&probes<64){j=(j+1)&mask;++probes;}if(probes==64){hash_.clear();break;}hash_[j]=x;}if(!hash_.empty())return;}
        radix();
    }
    bool query(U x)const{if(values_.empty())return false;const U delta=x-values_.front();if(delta>values_.back()-values_.front())return false;if(!hash_.empty()){if(!x)return values_.front()==0;size_t mask=hash_.size()-1,j=od8::mix(x)&mask;while(U y=hash_[j]){if(y==x)return true;j=(j+1)&mask;}return false;}if(dir_.empty())return std::binary_search(values_.begin(),values_.end(),x);size_t b=delta>>shift_;auto l=dir_[b],h=dir_[b+1];if(h-l<=8){for(auto i=l;i<h;++i)if(values_[i]==x)return true;return false;}return std::binary_search(values_.begin()+l,values_.begin()+h,x);}
    Count count()const{return {static_cast<U>(values_.size()),false};}const std::vector<U>& values()const{return values_;}bool hashed()const{return !hash_.empty();}
};
}
