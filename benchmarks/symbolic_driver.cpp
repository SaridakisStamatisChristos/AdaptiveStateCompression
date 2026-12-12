// Text protocol for reproducible cross-library comparison; caller buffers are not in ASC's cap.
#include <asc/diagram.hpp>
#include <iostream>
#include <vector>
int main(){
    using namespace asc;
    std::size_t n=0,q=0;U cap=0;
    if(!(std::cin>>n>>q>>cap)||n>100000||q>100000)return 2;
    std::vector<U> weights(n),targets(q);
    for(auto& weight:weights)if(!(std::cin>>weight))return 2;
    for(auto& target:targets)if(!(std::cin>>target))return 2;
    using Clock=std::chrono::steady_clock;
    DecisionIndex index(cap);
    auto start=Clock::now();bool ready=index.build(weights);
    auto built=Clock::now();std::string answers;answers.reserve(q);
    for(auto target:targets)answers+=!ready?'?':index.query(target)==Answer::yes?'1':'0';
    auto end=Clock::now();
    auto ns=[](auto a,auto b){return std::chrono::duration_cast<std::chrono::nanoseconds>(b-a).count();};
    std::cout<<"{\"status\":\""<<(ready?"exact":"resource")<<"\",\"build_ns\":"<<ns(start,built)
             <<",\"query_ns\":"<<ns(built,end)<<",\"nodes\":"<<index.nodes()
             <<",\"peak_heap\":"<<index.peak_heap()<<",\"answers\":\""<<answers<<"\"}\n";
}
