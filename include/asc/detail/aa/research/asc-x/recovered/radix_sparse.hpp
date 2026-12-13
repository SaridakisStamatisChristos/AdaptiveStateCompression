#pragma once
#include <algorithm>
#include <bit>
#include <cstdint>
#include <vector>
#include <stdexcept>
namespace rs {
using U=uint64_t;
class Index {
 std::vector<U> v_;std::vector<uint32_t> start_;unsigned shift_=0;
public:
 explicit Index(std::vector<U> v):v_(std::move(v)){
  if(v_.size()>UINT32_MAX)throw std::length_error("index limit");
  if(v_.size()<32)return;
  unsigned w=std::bit_width(v_.back()-v_.front());
  unsigned k=std::min({16u,w,unsigned(std::bit_width(v_.size())-3)});
  shift_=w-k;size_t n=size_t(1)<<k;start_.resize(n+1);size_t pos=0;
  for(size_t i=0;i<n;++i){start_[i]=uint32_t(pos);while(pos<v_.size()&&((v_[pos]-v_.front())>>shift_)==i)++pos;}
  start_[n]=uint32_t(pos);
 }
 bool query(U x)const{if(v_.empty()||x<v_.front()||x>v_.back())return false;if(start_.empty())return std::binary_search(v_.begin(),v_.end(),x);size_t bucket=(x-v_.front())>>shift_;auto l=start_[bucket],h=start_[bucket+1];if(h-l<=8){for(auto i=l;i<h;++i)if(v_[i]==x)return true;return false;}return std::binary_search(v_.begin()+l,v_.begin()+h,x);}
 const std::vector<U>& values()const{return v_;}size_t bytes()const{return v_.capacity()*sizeof(U)+start_.capacity()*sizeof(uint32_t);}
};
}
