#include "word_grid.hpp"
#include <array>
#include <random>
#include <cassert>
#include <iostream>
using namespace ascx::r104x;
int main(){std::mt19937_64 g(0x10448301);std::size_t checks=0;
for(unsigned ratio:{1u,2u,4u,8u,16u,32u,64u})for(unsigned rep=0;rep<1000;++rep){std::array<Word,8> src{};for(auto& x:src)x=rep<64?Word(1)<<rep:g();auto get=[&](size_t i){return i<src.size()?src[i]:Word(0);};auto bit=[&](size_t i){return (get(i/64)>>(i%64))&1;};for(bool dilate:{false,true})for(size_t i=0;i<8*ratio+1;++i){Word truth=0;for(unsigned j=0;j<64;++j){size_t k=i*64+j;if(dilate){if(k%ratio==0)truth|=bit(k/ratio)<<j;}else truth|=bit(k*ratio)<<j;}assert(rescale_word(get,i,ratio,dilate)==truth);++checks;}}
std::cout<<checks<<" exact word rescaling comparisons PASS\n";}
