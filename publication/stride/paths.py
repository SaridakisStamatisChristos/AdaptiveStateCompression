# Reuse the pilot generator and exactly its PRNG consumption. Remove timed calls.
from pathlib import Path
import subprocess as sp,tempfile
p=Path('research/asc-x-r10/r104-word')
s=(p/'bench_stride.cpp').read_text().split('int main(){')[1]
s=s[s.index('for(unsigned seed'):s.index('for(int p:order)')]
s=s.replace('std::array<T,3> ts;', '''if(f==5){for(auto &v:w){U h=0;for(auto u:v)h=std::gcd(h,u);
auto e=ascx::r104aa::StrideEngine::build(v,ascx::r103d::Sparse::Mode::automatic,256);
std::cout<<seed<<","<<h<<","<<e.kind()<<"\\n";}}std::array<T,3> ts;''')
t=(p/'bench_stride.cpp').read_text()
s='#include <chrono>\n#include <asc/aa.hpp>\n#include <iostream>\n#include <set>\n#include <random>\n'+t[t.index('using namespace ascx;'):t.index('template<class S>void bench')]+'int main(){'+s+'}}}}}'
with tempfile.TemporaryDirectory() as d:
 sp.run(['g++','-std=c++20','-O1',__import__('os').environ.get('AA_INCLUDE','-I../repo/include'),'-x','c++','-','-o',d+'/paths'],input=s,text=True,check=True)
 sp.run([d+'/paths'],check=True)
