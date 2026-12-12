#include <asc/asc.hpp>
#include <array>
#include <iostream>
int main(){using namespace asc;std::array<U,6> w{3,5,11,2,7,13};std::array<std::uint8_t,6> mask{};auto r=recover_witness(w,18,mask);if(r!=Answer::yes)return 1;for(unsigned i=0;i<w.size();++i)if(mask[i])std::cout<<w[i]<<' ';std::cout<<'\n';AdaptiveSet s;return !s.build(w)||s.query(18)!=Answer::yes;}
