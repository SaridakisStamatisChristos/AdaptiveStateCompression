#pragma once
#include <numeric>
#include <algorithm>
#include <new>
#include <utility>
#include <type_traits>
#include <cstdint>
#include <cstddef>
#include <memory>
#include <span>
#include <stdexcept>
#include <chrono>
#include <string_view>
#include <limits>
namespace asc {
using U=std::uint64_t;
using Input=std::span<const U>;
using Mode=std::string_view;
struct Limit {};
struct Stats {
    U live=0, peak=0, steps=0, switches=0, controller=0, conversion=0;
    U pre=0, absorbed=0, offsets=0, span=0, reduced=0, retries=0;
};
struct Budget {
    U cap;
    Stats& s;
    bool fits(U n,U stride) const {
        return s.live<=cap && n<=(cap-s.live)/stride && n<=std::numeric_limits<std::ptrdiff_t>::max()/stride;
    }
};
template<class T> struct Array {
    Budget& b;
    std::unique_ptr<T[]> p;
    U capacity=0;
    explicit Array(Budget& budget):b(budget){}
    void clear(){
        p.reset(); b.s.live-=capacity*sizeof(T); capacity=0;
    }
    ~Array(){clear();}
    void reserve(U n){
        if(capacity>=n) return;
        clear(); // discardable scratch only
        if(!b.fits(n,sizeof(T))) throw Limit{};
        p.reset(new T[n]);
        capacity=n; b.s.live+=n*sizeof(T);
        b.s.peak=std::max(b.s.peak,b.s.live);
    }
    T& operator[](U i){return p[i];}
    void swap(Array& q){p.swap(q.p);std::swap(capacity,q.capacity);}
};
struct Bits {
    Array<U> d;
    U t,hi=0;
    Bits(Budget& b,U target):d(b),t(target){}
    void init(){
        d.reserve(t/64+1);
        std::fill_n(d.p.get(),d.capacity,0);
        d[0]=1;
    }
    bool step(U x){
        U q=x/64,r=x%64,last=std::min(hi,t-x)/64;
        for(U j=last+1;j--;){
            U v=d[j];
            if(r && j+q<t/64) d[j+q+1]|=v>>(64-r);
            d[j+q]|=v<<r;
        }
        hi+=std::min(x,t-hi);
        d[t/64]&=~U(0)>>(63-t%64);
        return (d[t/64]>>(t%64))&1;
    }
};
struct Run{U lo,hi;};
inline U left(U a){return a;}
inline U right(U a){return a;}
inline U left(Run a){return a.lo;}
inline U right(Run a){return a.hi;}
template<class T> struct List {
    Array<T> a,tmp;
    U n=1,t;
    List(Budget& b,U target):a(b),tmp(b),t(target){
        a.reserve(1); a[0]=T{};
    }
    // If a merge cannot allocate, decide directly when this hit is
    // sufficient or when all subsequent items are identities.
    bool finish(Input tail) {
        U key=t-tail.front();
        auto end=a.p.get()+n;
        auto it=std::lower_bound(a.p.get(),end,key,
            [](T v,U k){return right(v)<k;});
        if(it!=end && left(*it)<=key) return true;
        for(U x:tail.subspan(1)) if(x && x<=t) throw Limit{};
        return false;
    }
    bool advance(U x,Input tail){
        try {return step(x);}
        catch(Limit&){return finish(tail);}
        catch(std::bad_alloc&){return finish(tail);}
    }
    bool step(U x){
        if constexpr(std::is_same_v<T,Run>){
            if(n==1 && x<=a[0].hi+1){
                if(x>=t-a[0].hi) return true;
                a[0].hi+=x; return false;
            }
        }
        tmp.reserve(2*n);
        U i=0,j=0,m=0;
        while(i<n || (j<n && left(a[j])<=t-x)){
            bool shift=i==n || (j<n && left(a[j])<=t-x && left(a[j])+x<left(a[i]));
            T v=shift?a[j++]:a[i++];
            U l=left(v),h=right(v);
            if(shift){l+=x;h=std::min(h,t-x)+x;}
            if(h==t) return true;
            if constexpr(std::is_same_v<T,U>){
                if(!m || tmp[m-1]!=l) tmp[m++]=l;
            }
            else {
                if(m && l<=tmp[m-1].hi+1) tmp[m-1].hi=std::max(tmp[m-1].hi,h);
                else tmp[m++]={l,h};
            }
        }
        a.swap(tmp); n=m;
        return false;
    }
};
struct Policy {
    double credit=0;
    bool vote=false;
    bool select(Mode mode,List<Run>& s,Input rest,U pos,U force){
        U r=s.n,t=s.t,w=t/64+1,h=s.a[r-1].hi;
        auto& b=s.a.b;
        // Exclude the reduction buffer from backend availability.
        U cap=b.cap-b.s.live+(s.a.capacity+s.tmp.capacity)*sizeof(Run);
        if(mode=="schedule") return pos==force;
        if(w>std::numeric_limits<std::ptrdiff_t>::max()/sizeof(U)
           || w>(cap-s.a.capacity*sizeof(Run))/sizeof(U)) return false;
        // Keep the option to paint after the next buffer swap.
        if(std::max(s.tmp.capacity,2*r)>(cap-8*w)/sizeof(Run)) return true;
        if(2*r>(cap-s.a.capacity*sizeof(Run))/sizeof(Run)) return true;
        if(mode=="threshold") return r>w/6;
        if(mode=="local") return r>(1+std::min(h,t-rest.front())/64)/6 && r>w/48;
        if(r==1 && rest.front()<=h+1){vote=false; credit=0; return false;}
        double cost=2.0*w+3.0*r, gain=0;
        for(U x:rest.first(std::min<std::size_t>(rest.size(),mode=="credit"?1:8))){
            if(!x || x>t) continue;
            gain+=6.0*r-(1+std::min(h,t-x)/64);
            h+=std::min(x,t-h);
        }
        if(mode=="credit"){
            credit=std::max(0.,credit+gain);
            return credit>cost;
        }
        if(mode=="free") return gain>0;
        bool v=gain>(mode=="nomargin"?1.:1.5)*cost;
        bool go=v && (mode!="full" || vote);
        vote=v;
        return go;
    }
};
inline void paint(Bits& bits,List<Run>& s){
    s.tmp.clear();
    bits.init();
    bits.hi=s.a[s.n-1].hi;
    for(U i=0;i<s.n;++i){
        auto [l,h]=s.a[i];
        U a=l/64,b=h/64,low=~U(0)<<(l%64),high=~U(0)>>(63-h%64);
        if(a==b) bits.d[a]|=low&high;
        else {
            bits.d[a]|=low;
            std::fill(bits.d.p.get()+a+1,bits.d.p.get()+b,~U(0));
            bits.d[b]|=high;
        }
    }
    s.a.clear();
}
using Clock=std::chrono::steady_clock;
inline U elapsed(Clock::time_point start){
    return std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-start).count();
}
template<bool Profile=false>
inline bool solve(Input a,U t,Mode mode,Budget& b,U force=~U(0)){
    if(!t) return true;
    U reach=0;
    for(U x:a) if(x<=t){
        if(x==t) return true;
        reach+=std::min(x,t-reach);
    }
    if(reach<t) return false;
    auto scan=[&](auto& state,Input tail){
        for(U i=0;i<tail.size();++i){
            U x=tail[i];
            if(!x || x>t) continue;
            ++b.s.steps;
            if constexpr(std::is_same_v<std::remove_reference_t<decltype(state)>,Bits>){
                if(state.step(x)) return true;
            }else if(state.advance(x,tail.subspan(i))) return true;
        }
        return false;
    };
    if(mode=="sparse"){List<U> s(b,t);return scan(s,a);}
    Bits bits(b,t);
    if((mode=="static" || mode=="direct") && !a.empty()){
        bool pack=a.front()>1 && (t/64+1)/256<a.size();
        mode=pack?"dense":(mode=="static"?"runs":"threshold");
    }
    if(mode=="dense"){bits.init();return scan(bits,a);}
    if(mode!="runs" && mode!="schedule" && b.fits(t/64+1,8) &&
       b.cap-b.s.live-8*(t/64+1)<sizeof(Run)){bits.init();return scan(bits,a);}
    List<Run> runs(b,t);
    if(mode=="runs") return scan(runs,a);
    Policy p;
    for(U i=0;i<a.size();++i){
        U x=a[i];
        if(!x || x>t) continue;
        Clock::time_point start;
        if constexpr(Profile) start=Clock::now();
        bool go=p.select(mode,runs,a.subspan(i),i,force);
        if constexpr(Profile) b.s.controller+=elapsed(start);
        if(go){
            if constexpr(Profile) start=Clock::now();
            try {paint(bits,runs);}
            catch(Limit&){return runs.finish(a.subspan(i));}
            catch(std::bad_alloc&){return runs.finish(a.subspan(i));}
            if constexpr(Profile) b.s.conversion+=elapsed(start);
            ++b.s.switches;
            return scan(bits,a.subspan(i));
        }
        ++b.s.steps;
        if(runs.advance(x,a.subspan(i))) return true;
    }
    return false;
}
enum class Answer { no, yes, resource, invalid };
struct Window {
    U* a;
    U n,lo,hi;
    Stats& stats;
    void trim(){
        while(n && !*a){++a;--n;}
        while(n && a[n-1]>hi)--n;
    }
    // Return 1 or 0 for a certificate, -1 if more work is needed.
    int offset(bool shift){
        U k=0,small=0;
        while(k<n && a[k]<=hi-small)small+=a[k++];
        if(small>=lo)return 1;
        if(!k || k==n)return 0;
        U large=0;
        for(U j=1;j<k;++j){
            if(a[n-j]>=lo-large)return -1; // count may not be unique
            large+=a[n-j];
        }
        if(a[n-k]<lo-large)return 0;
        U d=std::min({a[0],lo-large-1,a[k]-(hi-small)-1});
        if(d && shift){
            for(U i=0;i<n;++i)a[i]-=d;
            // k*d <= small < lo, so the product and subtraction fit.
            lo-=k*d;hi-=k*d;++stats.offsets;
        }
        return -1;
    }
    int reduce(Mode m){
        U total=0;
        bool overflow=false;
        for(U i=0;i<n;++i){
            if(a[i]>~U(0)-total){overflow=true;break;}
            total+=a[i];
        }
        if(!overflow){
            if(total<hi)return 0;
            lo=hi=std::min(hi,total-hi);
        }
        if(!hi)return 1;
        for(int pass=0;pass<4;++pass){
            trim();
            if(!n)return 0;
            if(m!="basic" && m!="noband"){
                while(n && *a<=hi-lo+1){
                    if(*a>=lo)return 1;
                    lo-=*a++;--n;++stats.absorbed;
                }
                if(!n)return 0;
            }
            U g=a[0];
            for(U i=1;i<n && g>1;++i)g=std::gcd(g,a[i]);
            if(g>1){
                lo=1+(lo-1)/g;hi/=g;
                if(lo>hi)return 0;
                for(U i=0;i<n;++i)a[i]/=g;
            }
            if(m=="basic")break;
            U prior=stats.offsets;
            if(m!="nooffset"){
                int result=offset(m!="noshift");
                if(result>=0)return result;
            }
            if(prior==stats.offsets && g==1)break;
        }
        trim();
        if(!n)return 0;
        return -1;
    }
    Input expand(U* start){
        U* suffix=a;
        U width=hi-lo,covered=0;
        while(covered<width){
            U x=std::min(covered+1,width-covered);
            if(a==start)throw Limit{};
            *--a=x;++n;covered+=x;
        }
        std::reverse(a,suffix);
        return {a,static_cast<std::size_t>(n)};
    }
};
template<bool Profile=false>
inline bool reduced_solve(Input in,U t,Mode m,Budget& b){
    auto& z=b.s;
    Clock::time_point start;
    if constexpr(Profile)start=Clock::now();
    auto done=[&](){if constexpr(Profile)z.pre+=elapsed(start);};
    if(!t){done();return true;}
    U n=0,reach=0;
    for(U x:in)if(x && x<=t){
        if(x==t){done();return true;}
        ++n;reach+=std::min(t-reach,x);
    }
    if(reach<t){done();return false;}
    Array<U> work(b);
    work.reserve(n);
    U j=0;
    for(U x:in)if(x && x<=t)work[j++]=x;
    U* p=work.p.get();
    std::sort(p,p+n);
    Window w{p,n,t,t,z};
    int cert=w.reduce(m);
    if(cert>=0){done();return cert!=0;}
    Input a=w.expand(p);
    if(m=="trained")m=t/in.size()<=1389?"dense":"runs";
    z.span=w.hi;z.reduced=a.size();
    done();
    if(m=="noshift" || m=="basic" || m=="nooffset" || m=="noband" || m=="auto")m="local";
    return solve<Profile>(a,w.hi,m,b);
}
inline bool valid(Mode m){
    return m=="trained" || m=="noshift" || m=="auto" || m=="threshold" || m=="dense" || m=="runs" ||
        m=="sparse" || m=="local" || m=="direct" || m=="static" ||
        m=="basic" || m=="nooffset" || m=="noband" || m=="full" ||
        m=="credit" || m=="free" || m=="nomargin" || m=="predict";
}
template<bool Profile=false>
inline Answer evaluate(Input a,U t,U cap,Mode m,Stats& z){
    z={};
    if(!valid(m))return Answer::invalid;
    Budget b{cap,z};
    try{
        try{return reduced_solve<Profile>(a,t,m,b)?Answer::yes:Answer::no;}
        catch(Limit&){}catch(std::bad_alloc&){}
        // Reclaim the sort buffer and use the exact original path.
        ++z.retries;
        Mode retry=(m=="dense" || m=="runs" || m=="sparse")?m:"threshold";
        return solve<Profile>(a,t,retry,b)?Answer::yes:Answer::no;
    }catch(Limit&){return Answer::resource;}
    catch(std::bad_alloc&){return Answer::resource;}
}
inline Answer decide(Input a,U t,U cap=64ULL<<20,Mode m="auto"){
    Stats stats;
    return evaluate(a,t,cap,m,stats);
}
}
