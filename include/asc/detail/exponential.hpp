#pragma once
namespace asc {
inline bool mitm(Input in,U t,Budget& b){
    std::array<U,42> a{};
    U n=0;
    for(U x:in)if(x && x<=t){
        if(x==t)return true;
        if(n==a.size())throw Limit{LimitReason::item_limit};
        a[n++]=x;
    }
    U k=n/2, count=1;
    Array<U> sums(b);
    sums.reserve(U(1)<<k);
    sums[0]=0;
    ++b.s.mitm_calls;
    for(U i=0;i<k;++i){
        U old=count;
        for(U j=0;j<old;++j)if(a[i]<=t-sums[j])sums[count++]=sums[j]+a[i];
    }
    std::sort(sums.p.get(),sums.p.get()+count);
    auto visit=[&](auto&& self,U i,U rem)->bool{
        if(!rem)return true;
        if(i==n)return std::binary_search(sums.p.get(),sums.p.get()+count,rem);
        return (a[i]<=rem && self(self,i+1,rem-a[i])) || self(self,i+1,rem);
    };
    return visit(visit,k,t);
}
// Sorted half-sums by linear merges, deduplicated and clipped. The
// two sorted halves can be joined in linear time rather than binary searching.
inline bool mitm_sorted(Input in,U t,Budget& b){
    std::array<U,42> a{};
    U n=0;
    for(U x:in)if(x && x<=t){
        if(x==t)return true;
        if(n==a.size())throw Limit{LimitReason::item_limit};
        a[n++]=x;
    }
    U k=n/2, l=n-k, leftcap=U(1)<<k,rightcap=U(1)<<l;
    if(n<12 || !b.fits(leftcap+2*rightcap,8))return mitm(in,t,b);
    Array<U> left(b),right(b),scratch(b);
    left.reserve(leftcap);
    right.reserve(rightcap);
    scratch.reserve(rightcap);
    auto generate=[&](Array<U>& out,U from,U to){
        U count=1;
        out[0]=0;
        for(U i=from;i<to;++i){
            U x=a[i],j=0,k0=0,m=0;
            while(j<count || (k0<count && out[k0]<=t-x)){
                bool shifted=j==count || (k0<count && out[k0]<=t-x && out[k0]+x<out[j]);
                U v=shifted?out[k0++]+x:out[j++];
                if(!m || scratch[m-1]!=v)scratch[m++]=v;
            }
            // Scratch and output may have unequal capacities: copy only when
            // swapping would leave scratch too small for the other half.
            std::copy_n(scratch.p.get(),m,out.p.get());
            count=m;
        }
        return count;
    };
    ++b.s.mitm_calls;
    ++b.s.sorted_mitm;
    U nl=generate(left,0,k),nr=generate(right,k,n),i=0,j=nr;
    while(i<nl && j){
        U need=t-left[i],v=right[j-1];
        if(v==need)return true;
        if(v>need)--j;
        else ++i;
    }
    return false;
}
// Four-list MITM: monotone Cartesian-product rows merged lazily.
inline bool quarter_mitm(Input in,U t,Budget& b,U limit){
    if(!t)return true;
    std::array<U,48> a{};
    U n=0;
    for(U x:in)if(x && x<=t){
        if(x==t)return true;
        if(n==a.size())throw Limit{LimitReason::item_limit};
        a[n++]=x;
    }
    std::array<U,5> cut{0,n/4,n/2,3*n/4,n};
    Array<U> A(b),B(b),C(b),D(b);
    auto generate=[&](Array<U>& out,U from,U to){
        out.reserve(U(1)<<(to-from));
        U count=1;
        out[0]=0;
        for(U i=from;i<to;++i){
            U old=count;
            for(U j=0;j<old;++j)if(a[i]<=t-out[j])out[count++]=out[j]+a[i];
        }
        std::sort(out.p.get(),out.p.get()+count);
        return U(std::unique(out.p.get(),out.p.get()+count)-out.p.get());
    };
    U na=generate(A,cut[0],cut[1]),nb=generate(B,cut[1],cut[2]);
    U nc=generate(C,cut[2],cut[3]),nd=generate(D,cut[3],cut[4]);
    struct Node{
        U sum;
        std::uint32_t row,col;
    };
    Array<Node> low(b),high(b);
    low.reserve(na);
    high.reserve(nc);
    auto mincmp=[](const Node& x,const Node& y){
        return x.sum>y.sum;
    };
    auto maxcmp=[](const Node& x,const Node& y){
        return x.sum<y.sum;
    };
    U nl=0,nh=0;
    for(U i=0;i<na;++i)low[nl++]={A[i]+B[0],static_cast<std::uint32_t>(i),0};
    for(U i=0;i<nc;++i){
        U j=U(std::upper_bound(D.p.get(),D.p.get()+nd,t-C[i])-D.p.get());
        if(j)high[nh++]={C[i]+D[j-1],static_cast<std::uint32_t>(i),static_cast<std::uint32_t>(j-1)};
    }
    std::make_heap(low.p.get(),low.p.get()+nl,mincmp);
    std::make_heap(high.p.get(),high.p.get()+nh,maxcmp);
    // The replacement root only moves down, so a single sift is enough.
    auto replace_root=[](Array<Node>& h,U& size,Node v,bool keep,auto cmp){
        if(!keep){
            --size;
            if(!size)return;
            v=h[size];
        }
        U i=0;
        while(2*i+1<size){
            U j=2*i+1;
            if(j+1<size && cmp(h[j],h[j+1]))++j;
            if(!cmp(v,h[j]))break;
            h[i]=h[j];
            i=j;
        }
        h[i]=v;
    };
    ++b.s.quarter_calls;
    while(nl && nh){
        U x=low[0].sum,y=high[0].sum;
        if(x==t-y)return true;
        if(!limit)throw Limit{LimitReason::work_limit};
        --limit;
        ++b.s.quarter_pops;
        if(x<t-y){
            Node v=low[0];
            bool keep=++v.col<nb && B[v.col]<=t-A[v.row];
            if(keep)v.sum=A[v.row]+B[v.col];
            replace_root(low,nl,v,keep,mincmp);
        }else{
            Node v=high[0];
            bool keep=v.col!=0;
            if(keep){
                --v.col;
                v.sum=C[v.row]+D[v.col];
            }
            replace_root(high,nh,v,keep,maxcmp);
        }
    }
    return false;
}
inline bool quarter_mitm(Input in,U t,Budget& b){
    return quarter_mitm(in,t,b,b.work_limit);
}

}
