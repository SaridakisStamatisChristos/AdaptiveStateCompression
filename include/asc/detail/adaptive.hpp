#pragma once
namespace asc {
// Adaptive exact set algebra. A range [lo,hi] denotes every integer
// coordinate in that range, scaled by a positive lattice stride. No wrapping.
// External immutable operands and caller buffers are not charged to destination.
class AdaptiveSet {
    public:
    enum class Kind {
        unavailable, empty, arithmetic, sparse, intervals, symbolic
    };
    struct Policy {
        U max_runs=4096, max_pairs=65536, fuel=12000000;
        bool symbolic_fallback=true;
    };
    struct Metrics {
        U interval_steps=0, symbolic_attempts=0, conversions=0, pair_count=0;
    };
    private:
    U cap_;
    SymbolicLimits limits_;
    Stats st_{};
    Budget b_;
    Array<Run> runs_;
    DecisionIndex diagram_;
    U n_=0, stride_=1, peak_=0;
    Kind kind_=Kind::unavailable;
    Metrics metrics_{};
    static constexpr U M=~U(0);
    static bool touches(Run a,Run b){
        return b.lo<=a.hi || b.lo-a.hi==1;
    }
    static void emit(Array<Run>& dst,U& n,Run r){
        if(n&&touches(dst[n-1],r))dst[n-1].hi=std::max(dst[n-1].hi,r.hi);
        else dst[n++]=r;
    }
    void finish(U n,U stride){
        st_.limit_reason=LimitReason::none;
        n_=n;
        stride_=stride;
        kind_=!n?Kind::empty:n==1?Kind::arithmetic:Kind::sparse;
        for(U i=0;i<n&&kind_==Kind::sparse;++i)if(runs_[i].lo!=runs_[i].hi)kind_=Kind::intervals;
    }
    void observe(U extra=0){
        peak_=std::max({peak_,st_.peak,st_.live+extra});
    }
    void invalidate(){
        observe(diagram_.live_heap());
        runs_.clear();
        diagram_.clear();
        n_=0;
        kind_=Kind::unavailable;
        stride_=1;
    }
    bool symbolic_build(Input a,const Policy& p){
        ++metrics_.symbolic_attempts;
        diagram_.budget_.cap=cap_;
        bool ok=diagram_.build(a,p.fuel);
        observe(diagram_.peak_heap());
        if(ok){kind_=Kind::symbolic;st_.limit_reason=LimitReason::none;}
        else st_.limit_reason=failure_reason(diagram_.limit_reason());
        return ok;
    }
    bool build_runs(Input a,const Policy& p){
        if(!p.max_runs){st_.limit_reason=LimitReason::work_limit;return false;}
        U g=0;
        for(U x:a)g=std::gcd(g,x);
        if(!g)g=1;
        U bound=M/g;
        SortedScratch sorted(b_,a.size());
        std::copy(a.begin(),a.end(),sorted.data());
        std::sort(sorted.data(),sorted.data()+a.size());
        runs_.reserve(1);
        runs_[0]={0,0};
        U n=1,fuel=p.fuel;
        Array<Run> tmp(b_);
        auto step=[&](U x){
            if(!x)return;
            if(!fuel)throw Limit{LimitReason::fuel};
            --fuel;
            if(n==1&&runs_[0].lo==0&&x-1<=runs_[0].hi){
                runs_[0].hi+=std::min(x,bound-runs_[0].hi);
                ++metrics_.interval_steps;
                return;
            }
            if(n>p.max_runs)throw Limit{LimitReason::work_limit};
            if(n>fuel/2)throw Limit{LimitReason::fuel};
            fuel-=2*n;
            tmp.reserve(2*n);
            U i=0,j=0,m=0;
            while(i<n||(j<n&&runs_[j].lo<=bound-x)){
                bool shifted=i==n||(j<n&&runs_[j].lo<=bound-x&&runs_[j].lo+x<runs_[i].lo);
                Run r=shifted?runs_[j++]:runs_[i++];
                if(shifted){
                    r.lo+=x;
                    r.hi=std::min(r.hi,bound-x)+x;
                }
                emit(tmp,m,r);
            }
            if(m>p.max_runs)throw Limit{LimitReason::work_limit};
            runs_.swap(tmp);
            n=m;
            ++metrics_.interval_steps;
        };
        for(U i=0;i<a.size();){
            U x=sorted[i]/g,j=i+1;
            while(j<a.size()&&sorted[j]==sorted[i])++j;
            if(x){
                U left=std::min(j-i,bound/x),k=1;
                while(left){
                    U take=std::min(k,left);
                    step(x*take);
                    left-=take;
                    k*=2;
                }
            }
            i=j;
        }
        finish(n,g);
        return true;
    }
    bool as_graph(DecisionIndex& out,U fuel)const{
        if(kind_==Kind::symbolic)return false;
        // caller can borrow diagram directly
        return ready()&&out.build_lattice_ranges({runs_.p.get(),static_cast<std::size_t>(n_)},
            stride_,fuel);
    }
    bool cross_lattice(const AdaptiveSet& a,const AdaptiveSet& b,SetOp op,const Policy& p){
        if(op==SetOp::intersect){
            U g=std::gcd(a.stride_,b.stride_),q=a.stride_/g;
            if(q>M/b.stride_){
                if(a.query(0)==Answer::yes&&b.query(0)==Answer::yes){
                    if(!p.max_runs){st_.limit_reason=LimitReason::work_limit;return false;}
                    runs_.reserve(1);
                    runs_[0]={0,0};
                    finish(1,1);
                }else finish(0,1);
                return true;
            }
            U lcm=q*b.stride_,i=0,j=0,n=0;
            if(a.n_+b.n_>p.fuel){st_.limit_reason=LimitReason::fuel;return false;}
            if(a.n_&&b.n_)runs_.reserve(a.n_+b.n_);
            while(i<a.n_&&j<b.n_){
                Run x=a.runs_.p[i],y=b.runs_.p[j];
                U lo=std::max(x.lo*a.stride_,y.lo*b.stride_),hi=std::min(x.hi*a.stride_,
                    y.hi*b.stride_);
                if(lo<=hi){
                    U l=lo/lcm+(lo%lcm!=0),h=hi/lcm;
                    if(l<=h)emit(runs_,n,{l,h});
                }
                if(x.hi*a.stride_<y.hi*b.stride_)++i;
                else ++j;
            }
            if(n>p.max_runs){st_.limit_reason=LimitReason::work_limit;return false;}
            finish(n,lcm);
            return true;
        }
        if(op!=SetOp::minkowski)return false;
        if(!a.n_||!b.n_){
            finish(0,1);
            return true;
        }
        if(!p.max_runs){st_.limit_reason=LimitReason::work_limit;return false;}
        if(!p.fuel){st_.limit_reason=LimitReason::fuel;return false;}
        if(a.n_!=1||b.n_!=1)return false;
        const AdaptiveSet *fine=&a,*coarse=&b;
        if(fine->stride_>coarse->stride_)std::swap(fine,coarse);
        if(coarse->stride_%fine->stride_)return false;
        U ratio=coarse->stride_/fine->stride_,bound=M/fine->stride_;
        Run x=fine->runs_.p[0],y=coarse->runs_.p[0];
        if(y.lo!=y.hi&&x.hi-x.lo<ratio-1)return false;
        U low=y.lo*ratio,high=y.hi*ratio;
        if(x.lo>bound-low){
            finish(0,fine->stride_);
            return true;
        }
        runs_.reserve(1);
        runs_[0]={x.lo+low,x.hi+std::min(high,bound-x.hi)};
        finish(1,fine->stride_);
        return true;
    }
    bool algebra_runs(const AdaptiveSet& a,const AdaptiveSet& b,SetOp op,const Policy& p){
        U an=a.n_,bn=b.n_,n=0;
        const Run* x=a.runs_.p.get();
        const Run* y=b.runs_.p.get();
        if(op==SetOp::minkowski){
            if(!an||!bn){
                finish(0,a.stride_);
                return true;
            }
            if(an>p.max_pairs/bn){st_.limit_reason=LimitReason::work_limit;return false;}
            if(an*bn>p.fuel){st_.limit_reason=LimitReason::fuel;return false;}
            U bound=M/a.stride_,pairs=an*bn;
            metrics_.pair_count=pairs;
            runs_.reserve(pairs);
            for(U i=0;i<an;++i)for(U j=0;j<bn;++j)if(x[i].lo<=bound-y[j].lo){
                runs_[n++]={x[i].lo+y[j].lo,x[i].hi+std::min(y[j].hi,bound-x[i].hi)};
            }
            if(n)std::sort(runs_.p.get(),runs_.p.get()+n,[](Run l,Run r){
                return l.lo<r.lo;
            });
            U m=0;
            for(U i=0;i<n;++i){
                Run r=runs_[i];
                emit(runs_,m,r);
            }
            n=m;
        }else{
            if(an+bn>p.fuel){st_.limit_reason=LimitReason::fuel;return false;}
            if(an+bn)runs_.reserve(an+bn);
            U i=0,j=0;
            if(op==SetOp::unite){
                while(i<an||j<bn){
                    bool take=i<an&&(j==bn||x[i].lo<=y[j].lo);
                    emit(runs_,n,take?x[i++]:y[j++]);
                }
            }
            else if(op==SetOp::intersect){
                while(i<an&&j<bn){
                    U lo=std::max(x[i].lo,y[j].lo),hi=std::min(x[i].hi,y[j].hi);
                    if(lo<=hi)emit(runs_,n,{lo,hi});
                    if(x[i].hi<y[j].hi)++i;
                    else ++j;
                }
            }
            else {
                for(;i<an;++i){
                    U lo=x[i].lo,hi=x[i].hi;
                    while(j<bn&&y[j].hi<lo)++j;
                    bool done=false;
                    while(j<bn&&y[j].lo<=hi){
                        if(y[j].lo>lo)emit(runs_,n,{lo,y[j].lo-1});
                        if(y[j].hi>=hi){
                            done=true;
                            break;
                        }
                        lo=std::max(lo,y[j].hi+1);
                        ++j;
                    }
                    if(!done)emit(runs_,n,{lo,hi});
                }
            }
        }
        if(n>p.max_runs){st_.limit_reason=LimitReason::work_limit;return false;}
        finish(n,a.stride_);
        return true;
    }
    public:
    explicit AdaptiveSet(U cap=64ULL<<20,SymbolicLimits limits={}):cap_(cap),limits_(limits),b_{cap,
        st_},runs_(b_),diagram_(cap,limits){
    }
    AdaptiveSet(const AdaptiveSet&)=delete;
    AdaptiveSet& operator=(const AdaptiveSet&)=delete;
    void clear(){
        runs_.clear();
        diagram_.clear();
        st_={};
        metrics_={};
        n_=0;
        stride_=1;
        peak_=0;
        kind_=Kind::unavailable;
    }
    SymbolicLimits symbolic_limits()const noexcept{return limits_;}
    LimitReason limit_reason()const noexcept{return st_.limit_reason;}
    bool ready()const{
        return kind_!=Kind::unavailable;
    }
    Kind kind()const{
        return kind_;
    }
    U stride()const{
        return stride_;
    }
    U intervals()const{
        return n_;
    }
    U live_heap()const{
        return st_.live+diagram_.live_heap();
    }
    U peak_heap()const{
        return std::max({peak_,st_.peak,live_heap()});
    }
    Metrics metrics()const{
        return metrics_;
    }
    bool build(Input a){
        return build(a,Policy{});
    }
    bool build(Input a,const Policy& p){
        clear();
        if(a.size()>limits_.max_items){st_.limit_reason=LimitReason::item_limit;return false;}
        // Bypass an expensive interval probe for known binary bridge shapes.
        if(p.symbolic_fallback&&diagram_hint(a)&&symbolic_build(a,p))return true;
        try{
            if(build_runs(a,p))return true;
        }catch(const Limit& e){
            st_.limit_reason=e.reason;
        }catch(const std::bad_alloc&){
            st_.limit_reason=LimitReason::memory;
        }
        runs_.clear();
        n_=0;
        if(p.symbolic_fallback&&symbolic_build(a,p))return true;
        invalidate();
        st_.limit_reason=failure_reason(st_.limit_reason);
        return false;
    }
    // Import explicit normalized maximal disjoint intervals. Empty is valid.
    bool from_ranges(std::span<const Run> ranges,U stride=1){
        clear();
        if(!stride){st_.limit_reason=LimitReason::unspecified;return false;}
        U bound=M/stride;
        for(U i=0;i<ranges.size();++i){
            auto r=ranges[i];
            if(r.lo>r.hi||r.hi>bound||(i&&touches(ranges[i-1],r))){
                st_.limit_reason=LimitReason::unspecified;return false;
            }
        }
        try{
            if(!ranges.empty()){
                runs_.reserve(ranges.size());
                std::copy(ranges.begin(),ranges.end(),runs_.p.get());
            }
            finish(ranges.size(),stride);
            return true;
        }catch(const Limit&){
        }catch(const std::bad_alloc&){
        }
        return false;
    }
    Answer query(U t)const{
        if(!ready())return Answer::resource;
        if(kind_==Kind::symbolic)return diagram_.query(t);
        if(!n_||t%stride_)return Answer::no;
        t/=stride_;
        const Run* a=runs_.p.get();
        auto it=std::lower_bound(a,a+n_,t,[](Run r,U k){
            return r.hi<k;
        });
        return it!=a+n_&&it->lo<=t?Answer::yes:Answer::no;
    }
    bool cardinality(U& value,bool& full){
        value=0;
        full=false;
        st_.limit_reason=LimitReason::none;
        if(!ready()){st_.limit_reason=LimitReason::unspecified;return false;}
        if(kind_==Kind::symbolic){
            bool ok=diagram_.cardinality(value,full);
            observe(diagram_.peak_heap());
            if(!ok)st_.limit_reason=failure_reason(diagram_.limit_reason());
            return ok;
        }
        for(U i=0;i<n_;++i){
            U d=runs_[i].hi-runs_[i].lo;
            if(d==M||d>=M-value){
                full=true;
                value=0;
                return true;
            }
            value+=d+1;
        }
        return true;
    }
    // Conversion is non-destructive: caller supplies a distinct destination.
    bool to_symbolic(AdaptiveSet& dst,U fuel=12000000)const{
        if(this==&dst)return false;
        dst.clear();
        if(!ready()){dst.st_.limit_reason=LimitReason::unspecified;return false;}
        bool ok=kind_==Kind::symbolic?dst.diagram_.copy_graph(diagram_,fuel):as_graph(dst.diagram_,
            fuel);
        dst.observe(dst.diagram_.peak_heap());
        if(ok){
            dst.kind_=Kind::symbolic;
            ++dst.metrics_.conversions;
        }else dst.st_.limit_reason=failure_reason(dst.diagram_.limit_reason());
        return ok;
    }
    // Bounded expansion enumerates accepted assignments, never scans holes.
    // Full-domain and empty terminals are handled without expansion.
    bool to_intervals(AdaptiveSet& dst,U max_values=65536,U fuel=12000000)const{
        if(this==&dst)return false;
        dst.clear();
        if(!ready()){dst.st_.limit_reason=LimitReason::unspecified;return false;}
        if(kind_!=Kind::symbolic)return dst.from_ranges({runs_.p.get(),static_cast<std::size_t>(n_)}
            ,stride_);
        try{
            auto& d=diagram_;
            if(d.root_<2){
                Run r{0,M};
                return dst.from_ranges({&r,d.root_?1U:0U});
            }
            // Recover complete lattice bands in O(nodes), even if the set
            // contains trillions of values. Summary holds exact minimum,
            // maximum, count and GCD of pairwise differences.
            if(d.used_<=fuel){
                Run band{};
                U stride=1;
                bool recognized=false;
                try{
                    struct Summary{
                        U count=0,lo=0,hi=0,diff=0;
                    };
                    Array<Summary> summary(dst.b_);
                    summary.reserve(d.used_);
                    auto mask=[](unsigned start,unsigned end)->U{
                        if(start==end)return 0;
                        U upper=end==64?M:(U(1)<<end)-1;
                        return upper^((U(1)<<start)-1);
                    };
                    auto extend=[&](DecisionIndex::Id id,unsigned start)->Summary{
                        if(!id)return {};
                        if(id==1){
                            if(start==64)return {1,0,0,0};
                            return {U(1)<<(64-start),0,mask(start,64),U(1)<<start};
                        }
                        Summary r=summary[id];
                        unsigned lev=d.level(id);
                        if(lev>start){
                            r.count<<=lev-start;
                            r.hi|=mask(start,lev);
                            r.diff=std::gcd(r.diff,U(1)<<start);
                        }
                        return r;
                    };
                    fuel-=d.used_;
                    for(DecisionIndex::Id id=2;id<d.used_;++id){
                        auto v=d.nodes_.p[id];
                        Summary a=extend(v.lo,v.level+1),b=extend(v.hi,v.level+1);
                        if(b.count){
                            b.lo|=U(1)<<v.level;
                            b.hi|=U(1)<<v.level;
                        }
                        if(!a.count)summary[id]=b;
                        else if(!b.count)summary[id]=a;
                        else summary[id]={a.count+b.count,std::min(a.lo,b.lo),std::max(a.hi,b.hi),
                            std::gcd(std::gcd(a.diff,b.diff),std::max(a.lo,b.lo)-std::min(a.lo,
                            b.lo))};
                    }
                    Summary r=extend(d.root_,0);
                    stride=std::gcd(r.lo,r.diff);
                    if(!stride)stride=1;
                    U width=(r.hi-r.lo)/stride;
                    if(r.count&&width!=M&&r.count==width+1){
                        band={r.lo/stride,r.hi/stride};
                        recognized=true;
                    }
                }catch(const Limit&){
                }catch(const std::bad_alloc&){
                }
                if(recognized){
                    dst.runs_.reserve(1);
                    dst.runs_[0]=band;
                    dst.finish(1,stride);
                    ++dst.metrics_.conversions;
                    return true;
                }
            }
            Array<U> vals(dst.b_);
            U limit=std::min(max_values,dst.cap_/sizeof(U));
            if(!limit){
                dst.st_.limit_reason=max_values?LimitReason::memory:LimitReason::work_limit;
                return false;
            }
            U count=0;
            auto visit=[&](auto&& self,DecisionIndex::Id id,unsigned level,U prefix)->void{
                if(!fuel)throw Limit{LimitReason::fuel};
                --fuel;
                if(!id)return;
                if(level==64){
                    if(count==limit)throw Limit{limit==max_values?LimitReason::work_limit
                        :LimitReason::memory};
                    if(count==vals.capacity){
                        Array<U> more(dst.b_);
                        more.reserve(std::min(limit,std::max<U>(1,2*vals.capacity)));
                        if(count)std::copy_n(vals.p.get(),count,more.p.get());
                        vals.swap(more);
                    }
                    vals[count++]=prefix;
                    return;
                }
                self(self,d.child(id,0,level),level+1,prefix);
                self(self,d.child(id,1,level),level+1,prefix|(U(1)<<level));
            };
            visit(visit,d.root_,0,0);
            if(count)std::sort(vals.p.get(),vals.p.get()+count);
            U g=0;
            for(U i=0;i<count;++i)g=std::gcd(g,vals[i]);
            if(!g)g=1;
            U n=0;
            if(count)dst.runs_.reserve(count);
            for(U i=0;i<count;++i)emit(dst.runs_,n,{vals[i]/g,vals[i]/g});
            dst.finish(n,g);
            ++dst.metrics_.conversions;
            return true;
        }catch(const Limit& e){
            dst.st_.limit_reason=e.reason;
        }catch(const std::bad_alloc&){
            dst.st_.limit_reason=LimitReason::memory;
        }
        dst.invalidate();
        return false;
    }
    bool compose(const AdaptiveSet& a,const AdaptiveSet& b,SetOp op){
        return compose(a,b,op,Policy{});
    }
    bool compose(const AdaptiveSet& a,const AdaptiveSet& b,SetOp op,const Policy& p){
        if(this==&a||this==&b)return false;
        clear();
        if(!a.ready()||!b.ready()||!detail::valid_set_op(op)){
            st_.limit_reason=LimitReason::unspecified;return false;
        }
        if(a.kind_!=Kind::symbolic&&b.kind_!=Kind::symbolic){
            try{
                if(a.stride_==b.stride_?algebra_runs(a,b,op,p):cross_lattice(a,b,op,p))return true;
            }catch(const Limit& e){
                st_.limit_reason=e.reason;
            }catch(const std::bad_alloc&){
                st_.limit_reason=LimitReason::memory;
            }
            runs_.clear();
            n_=0;
        }
        if(!p.symbolic_fallback){st_.limit_reason=failure_reason(st_.limit_reason);return false;}
        ++metrics_.symbolic_attempts;
        DecisionIndex x(cap_,limits_),y(cap_,limits_);
        const DecisionIndex* ax=&a.diagram_,*by=&b.diagram_;
        if(a.kind_!=Kind::symbolic){
            if(!a.as_graph(x,p.fuel)){
                observe(x.peak_heap());
                st_.limit_reason=failure_reason(x.limit_reason());
                return false;
            }
            ax=&x;
            observe(x.peak_heap());
            ++metrics_.conversions;
        }
        if(&a==&b)by=ax;
        else if(b.kind_!=Kind::symbolic){
            y.budget_.cap=cap_-x.live_heap();
            if(!b.as_graph(y,p.fuel)){
                observe(x.live_heap()+y.peak_heap());
                st_.limit_reason=failure_reason(y.limit_reason());
                return false;
            }
            by=&y;
            observe(x.live_heap()+y.peak_heap());
            ++metrics_.conversions;
        }
        U held=x.live_heap()+y.live_heap();
        diagram_.budget_.cap=cap_-held;
        bool ok=diagram_.compose(*ax,*by,op,p.fuel);
        observe(held+diagram_.peak_heap());
        diagram_.budget_.cap=cap_;
        if(ok){kind_=Kind::symbolic;st_.limit_reason=LimitReason::none;}
        else st_.limit_reason=failure_reason(diagram_.limit_reason());
        return ok;
    }
    struct ComposeJob {
        const AdaptiveSet* left;
        const AdaptiveSet* right;
        AdaptiveSet* destination;
        SetOp op;
    };
    // Distinct independent destination objects; all inputs immutable for the
    // duration. Aggregate destination payload cap includes conversion scratch.
    // Source storage, caller buffers and thread runtime overhead are external.
    static bool compose_batch(std::span<const ComposeJob> jobs,std::span<std::uint8_t> success,
        U aggregate_cap,unsigned workers=1){
        if(jobs.size()!=success.size()||jobs.size()>256)return false;
        U total=0;
        for(U i=0;i<jobs.size();++i){
            auto j=jobs[i];
            if(!j.left||!j.right||!j.destination||j.destination->cap_>aggregate_cap
                -total)return false;
            total+=j.destination->cap_;
            for(U k=0;k<jobs.size();++k)if(j.destination==jobs[k].left||j.destination==jobs[k].right
                ||(k!=i&&j.destination==jobs[k].destination))return false;
        }
        if(jobs.empty())return true;
        workers=std::min<unsigned>({8,std::max(1U,workers),static_cast<unsigned>(jobs.size())});
        std::array<std::jthread,7> threads;
        auto work=[&](unsigned i){
            for(U k=i;k<jobs.size();k+=workers){
                auto j=jobs[k];
                success[k]=j.destination->compose(*j.left,*j.right,j.op);
            }
        };
        unsigned launched=1;
        try{
            for(;launched<workers;++launched)threads[launched-1]=std::jthread(work,launched);
        }catch(const std::system_error&){
        }catch(const std::bad_alloc&){
        }
        work(0);
        for(unsigned i=launched;i<workers;++i)work(i);
        return true;
    }
    // Immutable parallel query batch, bounded to eight workers. Worker stack
    // and std::thread runtime allocations are outside tracked payload budget.
    bool query_batch(Input targets,std::span<Answer> out,unsigned workers=1)const{
        if(targets.size()!=out.size()||!ready())return false;
        workers=std::min<unsigned>(8,std::max(1U,workers));
        if(targets.size()<1024)workers=1;
        std::array<std::jthread,7> jobs;
        auto work=[&](unsigned i){
            U begin=targets.size()/workers*i+std::min<U>(i,targets.size()%workers);
            U end=begin+targets.size()/workers+(i<targets.size()%workers);
            for(U j=begin;j<end;++j)out[j]=query(targets[j]);
        };
        unsigned launched=1;
        try{
            for(;launched<workers;++launched)jobs[launched-1]=std::jthread(work,launched);
        }catch(const std::system_error&){
        }catch(const std::bad_alloc&){
        }
        work(0);
        for(unsigned i=launched;i<workers;++i)work(i);
        return true;
    }
};

}
