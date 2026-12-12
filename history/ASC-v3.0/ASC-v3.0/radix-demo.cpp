#include "asc-v3.0.hpp"
#include <array>
#include <iostream>
#include <iomanip>
int main(){using namespace asc;constexpr U B=1ULL<<60;std::array<U,7>a{B-1,B+2,2*B-3,2*B+4,3*B+7,4*B-5,5*B+9};U t=7*B+1,original=t;Stats z;auto orig=a;int r=radix(a.data(),a.size(),t,z);if(r>=0 || !z.radix_compressions)return 1;auto x=decide(orig,original),y=decide(a,t);if(x!=Answer::yes || x!=y)return 2;std::cout<<"original_target="<<original<<" compressed_target="<<t<<" target_span_ratio="<<std::setprecision(17)<<static_cast<long double>(original)/t<<" exact_answer=yes\n";}
