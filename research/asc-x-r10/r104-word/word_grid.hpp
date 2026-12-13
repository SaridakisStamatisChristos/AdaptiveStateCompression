#pragma once
#include <cstdint>
#include <bit>
#include <cstddef>
#include <stdexcept>
namespace ascx::r104x {
using Word=std::uint64_t;
// Exact deposit/extract into even bit positions. All operations unsigned.
constexpr Word spread2(Word x) noexcept {
    x &= 0xffffffffULL;
    x=(x|(x<<16))&0x0000ffff0000ffffULL;
    x=(x|(x<<8))&0x00ff00ff00ff00ffULL;
    x=(x|(x<<4))&0x0f0f0f0f0f0f0f0fULL;
    x=(x|(x<<2))&0x3333333333333333ULL;
    return (x|(x<<1))&0x5555555555555555ULL;
}
constexpr Word gather2(Word x) noexcept {
    x&=0x5555555555555555ULL;
    x=(x|(x>>1))&0x3333333333333333ULL;
    x=(x|(x>>2))&0x0f0f0f0f0f0f0f0fULL;
    x=(x|(x>>4))&0x00ff00ff00ff00ffULL;
    x=(x|(x>>8))&0x0000ffff0000ffffULL;
    return (x|(x>>16))&0xffffffffULL;
}
// ratio in {1,2,4,8,16,32,64}. Caller supplies a zero-extending word accessor.
// Output coordinate i represents the same numeric value as source coordinate
// i/ratio for dilation (if divisible) or i*ratio for gathering.
template<class Get> Word rescale_word(Get get,std::size_t i,unsigned ratio,bool dilate) {
    if(ratio==1)return get(i);
    if(ratio>64||!std::has_single_bit(ratio))throw std::invalid_argument("grid ratio");
    const unsigned lanes=64/ratio, stages=std::countr_zero(ratio);
    if(dilate){Word v=get(i/ratio)>>((i%ratio)*lanes);v&=(Word(1)<<lanes)-1;for(unsigned s=0;s<stages;++s)v=spread2(v);return v;}
    Word out=0;for(unsigned j=0;j<ratio;++j){Word v=get(i*ratio+j);for(unsigned s=0;s<stages;++s)v=gather2(v);out|=v<<(j*lanes);}return out;
}
}
