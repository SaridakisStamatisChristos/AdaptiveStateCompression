#include "asc-v10.0.hpp"
#include <vector>
#include <random>
#include <iostream>
using namespace asc;
using V=std::vector<U>;
// Independent 2D boolean grid, not the packed solver. All generated weights
// are explicitly known to be B*q + D*r. Descending row/column iteration
// gives 0/1 semantics, including zero-coordinate items.
bool oracle(const std::vector<std::pair<U,U>>& a,U B,U D,U t){
    U Q=0,R=0;for(auto [q,r]:a){Q+=q;R+=r;}
    std::vector<unsigned char> d((Q+1)*(R+1));d[0]=1;
    for(auto [q,r]:a)for(U i=Q+1;i-->q;)for(U j=R+1;j-->r;)d[i*(R+1)+j]|=d[(i-q)*(R+1)+j-r];
    for(U q=0;q<=Q;++q)if(q<=t/B){U rem=t-q*B;if(rem%D==0 && rem/D<=R && d[q*(R+1)+rem/D])return true;}
    return false;
}
int main(int argc,char**){std::mt19937_64 rng(1205202713);U total=0,resource=0,yes=0,no=0,plans=0,transforms=0,multi=0,rejections=0,zero=0;
for(int it=0;it<(argc>1?60:600);++it){U B,D;switch(it%4){case 0:B=1000000000039ULL;D=1000000007ULL;break;case 1:B=700000000003ULL;D=1;break;case 2:B=64*1000000007ULL;D=32*1000000007ULL;break;default:B=(1ULL<<48)+59;D=(1ULL<<28)+3;}
    V a;std::vector<std::pair<U,U>> p;U n=24+rng()%25,t=0;
    for(U i=0;i<n;++i){U q=i<12?1+i:20+rng()%12;U r=i<12?0:rng()%std::min<U>(9,1+(B-1)/D);p.emplace_back(q,r);a.push_back(B*q+D*r);if(it%3==0 && rng()%2)t+=a.back();}
    if(it%3!=0)t=B*(rng()%250)+D*(rng()%55)+(it%3==1?1:0);
    bool expected=oracle(p,B,D,t);std::shuffle(a.begin(),a.end(),rng);
    for(U cap:{U(0),U(1024),U(1<<20)}){Stats z;auto got=evaluate(a,t,cap,"auto",z);++total;plans+=z.digit_plans;transforms+=z.digit_transforms;multi+=z.digit_certificates;rejections+=z.digit_rejections;
        if(z.live || z.peak>cap || got==Answer::invalid || (got!=Answer::resource && bool(got==Answer::yes)!=expected)){std::cerr<<"mismatch it="<<it<<" cap="<<cap<<" target="<<t<<"\n";return 1;}
        if(got==Answer::resource)++resource;else{if(!cap)++zero;if(got==Answer::yes)++yes;else ++no;}}
}
std::cout<<"holdout_checks="<<total<<" yes="<<yes<<" no="<<no<<" resource="<<resource<<" zero_heap_decisions="<<zero<<" digit_plans="<<plans<<" transforms="<<transforms<<" multi_decisions="<<multi<<" digit_rejections="<<rejections<<" mismatches=0\n";
}
