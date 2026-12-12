#pragma once
namespace asc {
struct Bits {
    Array<U> d;
    U t,hi=0;
    bool growing=false;
    Bits(Budget& b,U target,bool grow=false):d(b),t(target),growing(grow){
    }
    void init(){
        d.reserve(growing?1:t/64+1);
        std::fill_n(d.p.get(),d.capacity,0);
        d[0]=1;
    }
    void grow_to(U words){
        if(words<=d.capacity)return;
        U want=std::min(t/64+1,std::max(words,2*d.capacity));
        if(!d.b.fits(want,sizeof(U)))want=words;
        Array<U> next(d.b);
        next.reserve(want);
        std::copy_n(d.p.get(),d.capacity,next.p.get());
        std::fill(next.p.get()+d.capacity,next.p.get()+want,0);
        d.swap(next);
        ++d.b.s.growths;
    }
    bool step(U x){
        U newhi=hi+std::min(x,t-hi);
        if(growing)grow_to(newhi/64+1);
        U q=x/64,r=x%64,last=std::min(hi,t-x)/64;
        for(U j=last+1;j--;){
            U v=d[j];
            if(r && j+q+1<d.capacity) d[j+q+1]|=v>>(64-r);
            d[j+q]|=v<<r;
        }
        hi=newhi;
        if(hi<t)return false;
        d[t/64]&=~U(0)>>(63-t%64);
        return (d[t/64]>>(t%64))&1;
    }
};
inline U left(U a){
    return a;
}
inline U right(U a){
    return a;
}
inline U left(Run a){
    return a.lo;
}
inline U right(Run a){
    return a.hi;
}
template<class T> struct List {
    Array<T> a,tmp;
    U n=1,t;
    List(Budget& b,U target):a(b),tmp(b),t(target){
        a.reserve(1);
        a[0]=T{};
    }
    // If a merge cannot allocate, decide directly when this hit is
    // sufficient or when all subsequent items are identities.
    bool finish(Input tail) {
        U key=t-tail.front();
        auto end=a.p.get()+n;
        auto it=std::lower_bound(a.p.get(),end,key,
            [](T v,U k){
            return right(v)<k;
        });
        if(it!=end && left(*it)<=key) return true;
        for(U x:tail.subspan(1)) if(x && x<=t) throw Limit{};
        return false;
    }
    bool advance(U x,Input tail){
        try {
            return step(x);
        }
        catch(Limit&){
            return finish(tail);
        }
        catch(std::bad_alloc&){
            return finish(tail);
        }
    }
    bool step(U x){
        if constexpr(std::is_same_v<T,Run>){
            if(n==1 && x<=a[0].hi+1){
                if(x>=t-a[0].hi) return true;
                a[0].hi+=x;
                return false;
            }
        }
        tmp.reserve(2*n);
        U i=0,j=0,m=0;
        while(i<n || (j<n && left(a[j])<=t-x)){
            bool shift=i==n || (j<n && left(a[j])<=t-x && left(a[j])+x<left(a[i]));
            T v=shift?a[j++]:a[i++];
            U l=left(v),h=right(v);
            if(shift){
                l+=x;
                h=std::min(h,t-x)+x;
            }
            if(h==t) return true;
            if constexpr(std::is_same_v<T,U>){
                if(!m || tmp[m-1]!=l) tmp[m++]=l;
            }
            else {
                if(m && l<=tmp[m-1].hi+1) tmp[m-1].hi=std::max(tmp[m-1].hi,h);
                else tmp[m++]={l,h};
            }
        }
        a.swap(tmp);
        n=m;
        return false;
    }
};
// Word-sparse representation: each block stores exactly 64 reachable states.
// Three monotone streams (original, shifted low, shifted high) are OR-merged.
struct Block {
    U index=0, mask=0;
};
struct Blocks {
    Array<Block> a,tmp;
    U n=1,t;
    Blocks(Budget& b,U target):a(b),tmp(b),t(target){
        a.reserve(1);
        a[0]={0,1};
    }
    bool contains(U x){
        auto end=a.p.get()+n;
        auto it=std::lower_bound(a.p.get(),end,x/64,[](Block v,U k){
            return v.index<k;
        });
        return it!=end && it->index==x/64 && ((it->mask>>(x%64))&1);
    }
    bool step(U x){
        if(contains(t-x))return true;
        U maxword=t/64,q=x/64,r=x%64;
        tmp.reserve(std::min(maxword+1,n*(r?3:2)));
        U i=0,j=0,k=r?0:n,m=0;
        constexpr U end=~U(0);
        for(;;){
            U u=i<n?a[i].index:end;
            U v=j<n?a[j].index+q:end;
            U w=k<n?a[k].index+q+1:end;
            U id=std::min({u,v,w});
            if(id>maxword)break;
            U mask=0;
            if(u==id)mask|=a[i++].mask;
            if(v==id)mask|=a[j++].mask<<r;
            if(w==id)mask|=a[k++].mask>>(64-r);
            if(id==maxword)mask&=~U(0)>>(63-t%64);
            if(mask)tmp[m++]={id,mask};
        }
        a.swap(tmp);
        n=m;
        ++a.b.s.block_steps;
        return false;
    }
};
// Meet-in-the-middle: one half stored, other half streamed. All sums are
// clipped before addition, so no unsigned wraparound. n <= 42 by contract.
}
