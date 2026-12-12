#include "asc-v14.0.hpp"
#include <iostream>
using namespace asc;
int main(){constexpr U cap=4ULL<<20;AdaptiveSet a(cap),b(cap),c(cap);Run r{7,1000000000000ULL};if(!a.from_ranges({&r,1},6)||!a.to_symbolic(b)||!b.to_intervals(c,0))return 1;U n=0;bool full=false;if(!c.cardinality(n,full)||full||n!=999999999994ULL||c.stride()!=6||c.intervals()!=1)return 2;std::cout<<"exact_values="<<n<<" graph_heap="<<b.live_heap()<<" recovered_heap="<<c.live_heap()<<" recovery_peak="<<c.peak_heap()<<" stride="<<c.stride()<<" intervals="<<c.intervals()<<" enumeration_limit=0\n";}
