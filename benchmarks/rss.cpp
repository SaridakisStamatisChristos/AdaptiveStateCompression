#define main frozen_main
#include "frozen.cpp"
#undef main
#include <sstream>
int main(int argc,char**argv){if(argc!=4)return 2;std::ifstream f(argv[1]);unsigned alg=std::stoul(argv[2]),wanted=std::stoul(argv[3]);if(alg>=8)return 2;std::string line;for(unsigned i=0;i<=wanted;++i)if(!std::getline(f,line))return 2;std::istringstream ss(line);std::string field;Case c;std::getline(ss,c.name,',');std::getline(ss,field,',');c.t=std::stoull(field);std::getline(ss,field,',');c.cap=std::stoull(field);std::getline(ss,field,',');c.expected=std::stoi(field);while(std::getline(ss,field,','))c.a.push_back(std::stoull(field));auto r=call(alg,c);if(r.answer!=2&&r.answer!=c.expected)return 3;std::cout<<r.answer<<','<<r.peak<<'\n';}
