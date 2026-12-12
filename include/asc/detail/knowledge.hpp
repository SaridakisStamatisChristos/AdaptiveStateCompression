#pragma once
namespace asc {
// A bounded, process-local knowledge store. Canonical roots are semantic
// identities inside one store; handles are valid only during its lifetime.
// Snapshots use DecisionIndex's portable canonical format. No hash match is
// ever accepted without exact key equality. Single-threaded by contract.
class KnowledgeStore {
    friend struct detail::SymbolicKernel;
    friend class ManagedKnowledgeStore;
    using Id=std::uint32_t;
    struct Node {
        Id lo,hi;
        unsigned level;
    };
    struct Memo {
        U key;
        Id value,epoch;
    };
    struct Key {
        U hash,offset,length;
        Id root;
        bool occupied;
    };
    struct OpEntry {
        Id a,b,result;
        SetOp op;
        bool occupied;
    };
    public:
    class Handle {
        friend class KnowledgeStore;
        friend class ManagedKnowledgeStore;
        const KnowledgeStore* owner_=nullptr;
        Id id_=0;
        Handle(const KnowledgeStore* owner,Id id):owner_(owner),id_(id){
        }
        public: Handle()=default;
    };
    struct Config {
        U nodes=16384,keys=16384,entries=256,memo=4096,operations=512;
        SymbolicLimits symbolic{};
    };
    struct Metrics {
        U builds=0,weight_hits=0,operation_hits=0,intern_hits=0,imports=0,rollbacks=0,
            discarded_nodes=0,extension_hits=0,extension_steps=0,planned_merges=0,scratch_retries=0;
    };
    private:
    Stats st_{};
    SymbolicLimits limits_;
    Budget budget_;
    Array<Node> nodes_;
    Array<Id> unique_,slots_,scratch_;
    Array<Memo> memo_;
    Array<U> keys_;
    Array<Key> entries_;
    Array<OpEntry> ops_;
    Id used_=2,epoch_=0;
    U key_used_=0,fuel_=0;
    bool ready_=false;
    Metrics metrics_{};
    static U hash(U x){
        return DecisionIndex::hash(x);
    }
    bool valid(Handle h)const{
        return ready_&&h.owner_==this&&h.id_<used_;
    }
    void spend(){
        if(!fuel_){
            st_.limit_reason=LimitReason::fuel;
            throw Limit{LimitReason::fuel};
        }
        --fuel_;
    }
    unsigned level(Id i)const{
        return i<2?64:nodes_.p[i].level;
    }
    Id child(Id i,unsigned bit,unsigned lev)const{
        return level(i)==lev?(bit?nodes_.p[i].hi:nodes_.p[i].lo):i;
    }
    U slot_for(unsigned lev,Id lo,Id hi)const{
        return hash((U(lo)<<32)^hi^U(lev)*0x9e3779b97f4a7c15ULL)&(unique_.capacity-1);
    }
    Id intern(unsigned lev,Id lo,Id hi){
        if(lo==hi)return lo;
        U j=slot_for(lev,lo,hi);
        while(unique_[j]){
            spend();
            Id id=unique_[j];
            const auto& n=nodes_[id];
            if(n.level==lev&&n.lo==lo&&n.hi==hi){
                ++metrics_.intern_hits;
                return id;
            }
            j=(j+1)&(unique_.capacity-1);
        }
        if(used_==nodes_.capacity){
            st_.limit_reason=LimitReason::node_limit;
            throw Limit{LimitReason::node_limit};
        }
        Id id=used_++;
        nodes_[id]={lo,hi,lev};
        unique_[j]=id;
        slots_[id]=Id(j);
        return id;
    }
    void next_epoch(){
        if(++epoch_==0){
            std::fill_n(memo_.p.get(),memo_.capacity,Memo{});
            epoch_=1;
        }
    }
    void rollback(Id start){
        while(used_>start){
            --used_;
            unique_[slots_[used_]]=0;
        }
        next_epoch();
        ++metrics_.rollbacks;
    }
    // Reclaim only transient nodes from this operation. Existing IDs and
    // all published handles remain unchanged. Reverse deletion preserves
    // the open-addressing probe invariant for every pre-transaction node.
    Id commit(Id start,Id root){
        std::fill(scratch_.p.get()+start,scratch_.p.get()+used_,Id(0));
        auto mark=[&](auto&& self,Id i)->void{
            if(i<start||scratch_[i])return;
            scratch_[i]=1;
            self(self,nodes_[i].lo);
            self(self,nodes_[i].hi);
        };
        mark(mark,root);
        Id end=used_;
        for(Id i=end;i>start;)unique_[slots_[--i]]=0;
        Id next=start;
        auto remap=[&](Id i){
            return i<start?i:scratch_[i];
        };
        for(Id i=start;i<end;++i)if(scratch_[i]){
            auto n=nodes_[i];
            n.lo=remap(n.lo);
            n.hi=remap(n.hi);
            U j=slot_for(n.level,n.lo,n.hi);
            while(unique_[j])j=(j+1)&(unique_.capacity-1);
            nodes_[next]=n;
            slots_[next]=Id(j);
            unique_[j]=next;
            scratch_[i]=next++;
        }
        root=remap(root);
        used_=next;
        metrics_.discarded_nodes+=end-next;
        next_epoch();
        return root;
    }
    Id apply(Id a,Id b,SetOp op){
        return detail::SymbolicKernel::apply(*this,a,b,op);
    }
    Id sum(Id a,Id b,unsigned lev,unsigned carry){
        return detail::SymbolicKernel::sum(*this,a,b,lev,carry);
    }
    Id shifted(Id id,unsigned lev,unsigned carry,U x){
        return detail::SymbolicKernel::shift(*this,id,lev,carry,x);
    }
    Handle extend_cached(Id root,Input missing,U fuel){
        Id start=used_;
        fuel_=fuel;
        U steps=0;
        try{
            for(U x:missing){
                if(!x||root==1)continue;
                next_epoch();
                Id shift=shifted(root,0,0,x);
                next_epoch();
                root=apply(root,shift,SetOp::unite);
                ++steps;
            }
            root=commit(start,root);
            ++metrics_.extension_hits;
            metrics_.extension_steps+=steps;
            return Handle(this,root);
        }catch(const Limit&){
            rollback(start);
            return {};
        }
    }
    U operation_slot(Id x,Id y,SetOp op)const{
        return hash((U(x)<<32)^y^U(op)*0x9e3779b97f4a7c15ULL)&(ops_.capacity-1);
    }
    bool cached_operation(Id x,Id y,SetOp op)const{
        if(op!=SetOp::difference&&x>y)std::swap(x,y);
        const auto& e=ops_.p[operation_slot(x,y,op)];
        return e.occupied&&e.a==x&&e.b==y&&e.op==op;
    }
    U node_count(Id root){
        std::fill_n(scratch_.p.get(),used_,Id(0));
        U n=0;
        auto walk=[&](auto&& self,Id i)->void{
            if(i<2||scratch_[i])return;
            scratch_[i]=1;
            ++n;
            self(self,nodes_[i].lo);
            self(self,nodes_[i].hi);
        };
        walk(walk,root);
        return n;
    }
    void observe(const DecisionIndex& d){
        st_.peak=std::max(st_.peak,st_.live+d.peak_heap());
    }
    void release(){
        nodes_.clear();
        unique_.clear();
        slots_.clear();
        scratch_.clear();
        memo_.clear();
        keys_.clear();
        entries_.clear();
        ops_.clear();
        ready_=false;
    }
    void remember_verified(Input a,Handle result){
        if(!valid(result)||a.size()>limits_.max_items)return;
        try{
            SortedScratch sorted(budget_,a.size());
            U n=0,h=0x9e3779b97f4a7c15ULL;
            for(U x:a)if(x)sorted[n++]=x;
            std::sort(sorted.data(),sorted.data()+n);
            for(U i=0;i<n;++i)h=hash(h^sorted[i]);
            U slot=hash(h^n)&(entries_.capacity-1);
            for(U j=0;j<entries_.capacity;++j){
                auto& e=entries_[slot];
                if(!e.occupied){
                    if(n<=keys_.capacity-key_used_){
                        if(n)std::copy_n(sorted.data(),n,keys_.p.get()+key_used_);
                        e={h,key_used_,n,result.id_,true};
                        key_used_+=n;
                    }
                    return;
                }
                if(e.hash==h&&e.length==n&&(!n||std::equal(sorted.data(),sorted.data()+n,
                    keys_.p.get()+e.offset)))return;
                slot=(slot+1)&(entries_.capacity-1);
            }
        }catch(const Limit&){
        }catch(const std::bad_alloc&){
        }
    }
    static bool valid_op(SetOp op){
        return detail::valid_set_op(op);
    }
    public:
    static constexpr Config compact_config(){
        return {512,1024,64,512,64};
    }
    explicit KnowledgeStore(U cap=64ULL<<20):KnowledgeStore(cap,cap>=(1ULL<<20)?Config{}
        :compact_config()){
    }
    KnowledgeStore(U cap,Config c):limits_(c.symbolic),budget_{cap,st_},nodes_(budget_),
        unique_(budget_),slots_(budget_),scratch_(budget_),memo_(budget_),keys_(budget_),
        entries_(budget_),ops_(budget_){
        if(c.nodes<2||c.nodes>max_symbolic_nodes){
            st_.limit_reason=LimitReason::node_limit;
            return;
        }
        if(!c.memo||!std::has_single_bit(c.memo)||!c.entries||!std::has_single_bit(c.entries)
            ||!c.operations||!std::has_single_bit(c.operations)){
            st_.limit_reason=LimitReason::unspecified;
            return;
        }
        try{
            nodes_.reserve(c.nodes);
            unique_.reserve(2*std::bit_ceil(c.nodes));
            slots_.reserve(c.nodes);
            scratch_.reserve(c.nodes);
            memo_.reserve(c.memo);
            keys_.reserve(c.keys);
            entries_.reserve(c.entries);
            ops_.reserve(c.operations);
            std::fill_n(unique_.p.get(),unique_.capacity,Id(0));
            std::fill_n(memo_.p.get(),memo_.capacity,Memo{});
            std::fill_n(entries_.p.get(),entries_.capacity,Key{});
            std::fill_n(ops_.p.get(),ops_.capacity,OpEntry{});
            ready_=true;
        }catch(const Limit&){
            release();
        }catch(const std::bad_alloc&){
            release();
        }
    }
    KnowledgeStore(const KnowledgeStore&)=delete;
    KnowledgeStore& operator=(const KnowledgeStore&)=delete;
    SymbolicLimits symbolic_limits()const noexcept{return limits_;}
    LimitReason limit_reason()const noexcept{return st_.limit_reason;}
    bool ready()const{
        return ready_;
    }
    U live_heap()const{
        return st_.live;
    }
    U peak_heap()const{
        return st_.peak;
    }
    U nodes()const{
        return ready_?used_-2:0;
    }
    const Metrics& metrics()const{
        return metrics_;
    }
    bool contains(Handle h)const{
        return valid(h);
    }
    Answer query(Handle h,U t)const{
        if(!valid(h))return Answer::resource;
        Id i=h.id_;
        while(i>=2){
            const auto& n=nodes_.p[i];
            i=((t>>n.level)&1)?n.hi:n.lo;
        }
        return i?Answer::yes:Answer::no;
    }
    Answer equivalent(Handle a,Handle b)const{
        return !valid(a)||!valid(b)?Answer::resource:(a.id_==b.id_?Answer::yes:Answer::no);
    }
    // Existing graph is caller-owned; its memory is excluded from store cap.
    Handle import_graph(const DecisionIndex& src,U fuel=12000000){
        if(!ready_)return {};
        st_.limit_reason=LimitReason::none;
        if(!src.ready_){st_.limit_reason=LimitReason::unspecified;return {};}
        if(src.used_>nodes_.capacity){st_.limit_reason=LimitReason::node_limit;return {};}
        Id start=used_;
        fuel_=fuel;
        try{
            scratch_[0]=0;
            scratch_[1]=1;
            for(Id i=2;i<src.used_;++i){
                spend();
                const auto& n=src.nodes_.p[i];
                scratch_[i]=intern(n.level,scratch_[n.lo],scratch_[n.hi]);
            }
            ++metrics_.imports;
            return Handle(this,scratch_[src.root_]);
        }
        catch(const Limit&){
            rollback(start);
            return {};
        }
    }
    // Exact canonical multiset cache. Zero weights have no effect. Hashes
    // accelerate lookup only; full sorted keys are compared on every hit.
    Handle compile(Input a,U fuel=12000000){
        if(!ready_)return {};
        st_.limit_reason=LimitReason::none;
        if(a.size()>limits_.max_items){st_.limit_reason=LimitReason::item_limit;return {};}
        try{
            SortedScratch sorted(budget_,a.size());
            U n=0,h=0x9e3779b97f4a7c15ULL;
            for(U x:a)if(x)sorted[n++]=x;
            std::sort(sorted.data(),sorted.data()+n);
            for(U i=0;i<n;++i)h=hash(h^sorted[i]);
            U slot=hash(h^n)&(entries_.capacity-1),free=entries_.capacity;
            for(U j=0;j<entries_.capacity;++j){
                const auto& e=entries_[slot];
                if(!e.occupied){
                    free=slot;
                    break;
                }
                if(e.hash==h&&e.length==n&&(!n||std::equal(sorted.data(),sorted.data()+n,
                    keys_.p.get()+e.offset))){
                    ++metrics_.weight_hits;
                    return Handle(this,e.root);
                }
                slot=(slot+1)&(entries_.capacity-1);
            }
            Handle result;
            // Bounded exact submultiset reuse: only try near matches, with at
            // most eight missing weights. Candidate selection cannot affect truth.
            if(n>=16){
                const Key* best=nullptr;
                U best_n=n>8?n-9:0;
                for(U j=0;j<std::min<U>(entries_.capacity,256);++j){
                    const auto& e=entries_[j];
                    if(!e.occupied||e.length<=best_n||e.length>=n)continue;
                    U i=0,k=0;
                    while(i<n&&k<e.length){
                        U x=keys_.p[e.offset+k];
                        if(sorted[i]<x)++i;
                        else if(sorted[i]==x){
                            ++i;
                            ++k;
                        }else break;
                    }
                    if(k==e.length){
                        best=&e;
                        best_n=e.length;
                        if(best_n==n-1)break;
                    }
                }
                if(best){
                    std::array<U,8> missing{};
                    U k=0,m=0;
                    for(U i=0;i<n;++i){
                        if(k<best->length&&sorted[i]==keys_.p[best->offset+k])++k;
                        else missing[m++]=sorted[i];
                    }
                    result=extend_cached(best->root,{
                        missing.data(),std::size_t(m)
                    },fuel);
                }
            }
            if(!valid(result)){
                ++metrics_.builds;
                DecisionIndex d(budget_.cap-st_.live,limits_);
                bool ok=d.build({sorted.data(),std::size_t(n)},fuel);
                observe(d);
                if(!ok){st_.limit_reason=failure_reason(d.limit_reason());return {};}
                result=import_graph(d,fuel);
            }
            if(valid(result)&&free<entries_.capacity&&n<=keys_.capacity-key_used_){
                if(n)std::copy_n(sorted.data(),n,keys_.p.get()+key_used_);
                entries_[free]={h,key_used_,n,result.id_,true};
                key_used_+=n;
            }
            if(valid(result))st_.limit_reason=LimitReason::none;
            return result;
        }catch(const Limit&){
            return {};
        }catch(const std::bad_alloc&){
            return {};
        }
    }
    // Shared-pool algebra. Result cache keys contain exact canonical roots.
    // On failure, old handles and committed nodes survive unchanged.
    Handle compose(Handle a,Handle b,SetOp op,U fuel=12000000){
        if(!ready_)return {};
        st_.limit_reason=LimitReason::none;
        if(!valid(a)||!valid(b)||!valid_op(op)){
            st_.limit_reason=LimitReason::unspecified;
            return {};
        }
        Id x=a.id_,y=b.id_;
        if(op!=SetOp::difference&&x>y)std::swap(x,y);
        U slot=operation_slot(x,y,op);
        auto& e=ops_[slot];
        if(e.occupied&&e.a==x&&e.b==y&&e.op==op){
            ++metrics_.operation_hits;
            return Handle(this,e.result);
        }
        Id start=used_;
        fuel_=fuel;
        next_epoch();
        try{
            Id r=op==SetOp::minkowski?sum(x,y,0,0):apply(x,y,op);
            r=commit(start,r);
            e={x,y,r,op,true};
            return Handle(this,r);
        }
        catch(const Limit& failure){
            rollback(start);
            if(op!=SetOp::minkowski || failure.reason!=LimitReason::node_limit || !fuel_)return {};
            // Scratch graphs share the remaining cap. Use remaining fuel, not a fresh
            // allowance. Only the canonical result is imported into the store.
            const U remaining=fuel_;
            const U available=budget_.cap-st_.live;
            DecisionIndex left(available,limits_);
            if(!export_graph(Handle(this,x),left)){
                observe(left);
                st_.limit_reason=failure_reason(left.limit_reason());
                return {};
            }
            observe(left);
            DecisionIndex right(available-left.live_heap(),limits_);
            bool ok=export_graph(Handle(this,y),right);
            st_.peak=std::max(st_.peak,st_.live+left.live_heap()+right.peak_heap());
            if(!ok){st_.limit_reason=failure_reason(right.limit_reason());return {};}
            DecisionIndex result(available-left.live_heap()-right.live_heap(),limits_);
            ok=result.compose(left,right,op,remaining);
            st_.peak=std::max(st_.peak,st_.live+left.live_heap()+right.live_heap()
                +result.peak_heap());
            if(!ok){st_.limit_reason=failure_reason(result.limit_reason());return {};}
            left.clear();
            right.clear();
            auto h=import_graph(result,result.fuel_);
            if(valid(h)){
                e={x,y,h.id_,op,true};
                ++metrics_.scratch_retries;
            }
            return h;
        }
    }
    // Bounded greedy execution graph: cached operations first, then the
    // smallest graph-size product (sum for Boolean set operations). This is
    // a heuristic, not a globally optimal planner. Successful intermediate
    // results remain in the store if a later merge exhausts resources.
    Handle compose_many(std::span<const Handle> operands,SetOp op,U fuel_per_merge=12000000){
        if(!ready_)return {};
        st_.limit_reason=LimitReason::none;
        if(operands.empty()||!valid_op(op)||op==SetOp::difference){
            st_.limit_reason=LimitReason::unspecified;
            return {};
        }
        if(operands.size()>64){st_.limit_reason=LimitReason::item_limit;return {};}
        std::array<Handle,64> work;
        std::array<U,64> size;
        U n=operands.size();
        for(U i=0;i<n;++i){
            if(!valid(operands[i])){st_.limit_reason=LimitReason::unspecified;return {};}
            work[i]=operands[i];
            size[i]=node_count(work[i].id_)+1;
        }
        while(n>1){
            U bi=0,bj=1,best=~U(0);
            bool hit=false;
            for(U i=0;i<n;++i)for(U j=i+1;j<n;++j){
                bool cached=cached_operation(work[i].id_,work[j].id_,op);
                U cost=op==SetOp::minkowski?size[i]*size[j]:size[i]+size[j];
                if((cached&&!hit)||(cached==hit&&cost<best)){
                    bi=i;
                    bj=j;
                    best=cost;
                    hit=cached;
                }
            }
            auto result=compose(work[bi],work[bj],op,fuel_per_merge);
            if(!valid(result))return {};
            ++metrics_.planned_merges;
            work[bi]=result;
            size[bi]=node_count(result.id_)+1;
            --n;
            if(bj!=n){
                work[bj]=work[n];
                size[bj]=size[n];
            }
        }
        return work[0];
    }
    // Export only the reachable nodes, in canonical low-before-high order.
    // All export scratch and result allocations belong to destination cap.
    bool export_graph(Handle h,DecisionIndex& dst)const{
        dst.clear();
        if(!valid(h)){dst.st_.limit_reason=LimitReason::unspecified;return false;}
        try{
            Array<Id> map(dst.budget_);
            map.reserve(used_);
            std::fill_n(map.p.get(),used_,Id(0));
            U count=2;
            auto mark=[&](auto&& self,Id i)->void{
                if(i<2||map[i])return;
                map[i]=1;
                ++count;
                self(self,nodes_.p[i].lo);
                self(self,nodes_.p[i].hi);
            };
            mark(mark,h.id_);
            std::fill_n(map.p.get(),used_,Id(0));
            if(count>dst.limits_.effective_max_nodes()){
                dst.st_.limit_reason=LimitReason::node_limit;
                return false;
            }
            dst.nodes_.reserve(count);
            dst.nodes_[0]={0,0,64};
            dst.nodes_[1]={1,1,64};
            Id next=2;
            auto copy=[&](auto&& self,Id i)->Id{
                if(i<2)return i;
                if(map[i])return map[i];
                const auto& n=nodes_.p[i];
                Id lo=self(self,n.lo),hi=self(self,n.hi),v=next++;
                dst.nodes_[v]={lo,hi,n.level};
                map[i]=v;
                return v;
            };
            dst.root_=copy(copy,h.id_);
            dst.used_=next;
            dst.ready_=true;
            return true;
        }catch(const Limit&){
        }catch(const std::bad_alloc&){
        }
        dst.discard();
        return false;
    }
    // Trusted means provenance is established externally; format validation
    // is not proof of the weights. Verified import reconstructs semantics.
    Handle restore_trusted(std::span<const std::byte> bytes,U fuel=12000000){
        if(!ready_)return {};
        DecisionIndex d(budget_.cap-st_.live,limits_);
        bool ok=d.restore_trusted_snapshot(bytes,fuel);
        observe(d);
        if(!ok){st_.limit_reason=failure_reason(d.limit_reason());return {};}
        return import_graph(d,fuel);
    }
    Handle restore_verified(Input weights,std::span<const std::byte> bytes,U fuel=12000000){
        if(!ready_)return {};
        DecisionIndex d(budget_.cap-st_.live,limits_);
        bool ok=d.verify_snapshot(weights,bytes,fuel);
        observe(d);
        if(!ok){st_.limit_reason=failure_reason(d.limit_reason());return {};}
        auto h=import_graph(d,fuel);
        d.clear();
        remember_verified(weights,h);
        if(valid(h))st_.limit_reason=LimitReason::none;
        return h;
    }
};

}
