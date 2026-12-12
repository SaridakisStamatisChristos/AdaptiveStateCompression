#pragma once
namespace asc {
// Managed lifetime layer. All published handles are leases; copies refer
// to the same lease. release() invalidates all its copies. The store must
// outlive its handles. All methods synchronize; immutable queries may run
// concurrently, while mutations and checkpoint generation are exclusive.
// Heap cap covers the underlying store; fixed lease table, mutex, stack,
// caller-owned buffers and caller-owned exported graphs are excluded.
class ManagedKnowledgeStore {
    using Id=std::uint32_t;
    public:
    static constexpr unsigned max_leases=256;
    class Handle {
        friend class ManagedKnowledgeStore;
        const ManagedKnowledgeStore* owner_=nullptr;
        unsigned slot_=0;
        U generation_=0;
        Handle(const ManagedKnowledgeStore* o,unsigned s,U g):owner_(o),slot_(s),generation_(g){
        }
        public:Handle()=default;
    };
    struct Metrics {
        U collections=0,reclaimed_nodes=0,pressure_retries=0,releases=0,checkpoint_writes=0,
            checkpoint_restores=0;
    };
    private:
    struct Lease {
        Id root=0;
        U generation=0;
    };
    KnowledgeStore store_;
    mutable std::shared_mutex mutex_;
    std::array<Lease,max_leases> leases_{};
    U serial_=0,last_collected_release_=0;
    Metrics metrics_{};
    static constexpr U magic=0x31504b43435341ULL;
    bool valid(Handle h)const{
        return store_.ready_&&h.owner_==this&&h.slot_<max_leases&&h.generation_
            &&leases_[h.slot_].generation==h.generation_;
    }
    unsigned free_slot()const{
        if(serial_==~U(0))return max_leases;
        for(unsigned i=0;i<max_leases;++i)if(!leases_[i].generation)return i;
        return max_leases;
    }
    KnowledgeStore::Handle raw(Handle h)const{
        return KnowledgeStore::Handle(&store_,leases_[h.slot_].root);
    }
    Handle publish(unsigned slot,Id root){
        leases_[slot]={root,++serial_};
        return Handle(this,slot,serial_);
    }
    Handle publish(unsigned slot,KnowledgeStore::Handle h){
        return store_.valid(h)?publish(slot,h.id_):Handle{};
    }
    // All cached but unleased roots are weak. At pressure, trace every
    // live lease, compact in topological order, retain a bounded set of
    // still-live cache associations, then remap leases and unique table.
    // No heap allocations or fuel required.
    U collect_locked(){
        if(!store_.ready_)return 0;
        auto& s=store_;
        Id old=s.used_;
        std::fill_n(s.scratch_.p.get(),old,Id(0));
        s.scratch_[1]=1;
        auto mark=[&](auto&& self,Id i)->void{
            if(i<2||s.scratch_[i])return;
            s.scratch_[i]=1;
            self(self,s.nodes_[i].lo);
            self(self,s.nodes_[i].hi);
        };
        for(const auto& l:leases_)if(l.generation)mark(mark,l.root);
        Id next=2;
        for(Id i=2;i<old;++i)if(s.scratch_[i]){
            auto n=s.nodes_[i];
            n.lo=s.scratch_[n.lo];
            n.hi=s.scratch_[n.hi];
            s.nodes_[next]=n;
            s.scratch_[i]=next++;
        }
        for(auto& l:leases_)if(l.generation)l.root=s.scratch_[l.root];
        s.used_=next;
        std::fill_n(s.unique_.p.get(),s.unique_.capacity,Id(0));
        for(Id i=2;i<next;++i){
            auto n=s.nodes_[i];
            U j=s.slot_for(n.level,n.lo,n.hi);
            while(s.unique_[j])j=(j+1)&(s.unique_.capacity-1);
            s.unique_[j]=i;
            s.slots_[i]=Id(j);
        }
        auto retained=[&](Id i){
            return i<2||s.scratch_[i]!=0;
        };
        // Bounded stack workspace; larger configurations may discard extra
        // cache metadata, but never a leased mathematical function.
        std::array<KnowledgeStore::Key,256> keep{};
        U nk=0;
        for(U i=0;i<s.entries_.capacity&&nk<keep.size();++i){
            auto e=s.entries_[i];
            if(e.occupied&&retained(e.root)){
                e.root=s.scratch_[e.root];
                keep[nk++]=e;
            }
        }
        std::sort(keep.begin(),keep.begin()+nk,[](const auto& a,const auto& b){
            return a.offset<b.offset;
        });
        s.key_used_=0;
        std::fill_n(s.entries_.p.get(),s.entries_.capacity,KnowledgeStore::Key{});
        for(U i=0;i<nk;++i){
            auto e=keep[i];
            if(e.length&&e.offset!=s.key_used_)std::copy_n(s.keys_.p.get()+e.offset,e.length,
                s.keys_.p.get()+s.key_used_);
            e.offset=s.key_used_;
            s.key_used_+=e.length;
            U j=KnowledgeStore::hash(e.hash^e.length)&(s.entries_.capacity-1);
            while(s.entries_[j].occupied)j=(j+1)&(s.entries_.capacity-1);
            s.entries_[j]=e;
        }
        std::array<KnowledgeStore::OpEntry,256> ops{};
        U no=0;
        for(U i=0;i<s.ops_.capacity&&no<ops.size();++i){
            auto e=s.ops_[i];
            if(e.occupied&&retained(e.a)&&retained(e.b)&&retained(e.result)){
                e.a=s.scratch_[e.a];
                e.b=s.scratch_[e.b];
                e.result=s.scratch_[e.result];
                ops[no++]=e;
            }
        }
        std::fill_n(s.ops_.p.get(),s.ops_.capacity,KnowledgeStore::OpEntry{});
        for(U i=0;i<no;++i){
            auto e=ops[i];
            s.ops_[s.operation_slot(e.a,e.b,e.op)]=e;
        }
        s.next_epoch();
        last_collected_release_=metrics_.releases;
        ++metrics_.collections;
        metrics_.reclaimed_nodes+=old-next;
        return old-next;
    }
    template<class F>Handle attempt(unsigned slot,U fuel,F&& f){
        auto h=f();
        if(!store_.valid(h)&&fuel){
            ++metrics_.pressure_retries;
            collect_locked();
            h=f();
        }
        return publish(slot,h);
    }
    static U get(std::span<const std::byte> b,U p,unsigned n){
        U x=0;
        for(unsigned j=0;j<n;++j)x|=U(std::to_integer<unsigned>(b[p+j]))<<(8*j);
        return x;
    }
    static void put(std::span<std::byte> b,U p,U x,unsigned n){
        for(unsigned j=0;j<n;++j)b[p+j]=std::byte((x>>(8*j))&255);
    }
    static U bytes_for(U n,U roots){
        return 24+12*(n-2)+4*roots+32;
    }
    // Canonical low-before-high postorder across the explicitly ordered
    // root list. Sharing across roots is serialized once. Caller holds lock.
    Id checkpoint_map(std::span<const Handle> roots,std::span<std::byte> out){
        auto& s=store_;
        std::fill_n(s.scratch_.p.get(),s.used_,Id(0));
        s.scratch_[1]=1;
        Id next=2;
        auto visit=[&](auto&& self,Id i)->Id{
            if(i<2||s.scratch_[i])return s.scratch_[i];
            auto n=s.nodes_[i];
            Id lo=self(self,n.lo),hi=self(self,n.hi),v=next++;
            s.scratch_[i]=v;
            if(!out.empty()){
                U p=24+12*U(v-2);
                put(out,p,n.level,4);
                put(out,p+4,lo,4);
                put(out,p+8,hi,4);
            }
            return v;
        };
        for(auto h:roots)visit(visit,leases_[h.slot_].root);
        return next;
    }
    public:
    explicit ManagedKnowledgeStore(U cap=64ULL<<20):store_(cap){
    }
    ManagedKnowledgeStore(U cap,KnowledgeStore::Config cfg):store_(cap,cfg){
    }
    ManagedKnowledgeStore(const ManagedKnowledgeStore&)=delete;
    ManagedKnowledgeStore& operator=(const ManagedKnowledgeStore&)=delete;
    bool ready()const{
        std::shared_lock lock(mutex_);
        return store_.ready();
    }
    U nodes()const{
        std::shared_lock lock(mutex_);
        return store_.nodes();
    }
    U live_heap()const{
        std::shared_lock lock(mutex_);
        return store_.live_heap();
    }
    U peak_heap()const{
        std::shared_lock lock(mutex_);
        return store_.peak_heap();
    }
    Metrics metrics()const{
        std::shared_lock lock(mutex_);
        return metrics_;
    }
    KnowledgeStore::Metrics cache_metrics()const{
        std::shared_lock lock(mutex_);
        return store_.metrics();
    }
    bool contains(Handle h)const{
        std::shared_lock lock(mutex_);
        return valid(h);
    }
    Answer query(Handle h,U target)const{
        std::shared_lock lock(mutex_);
        return valid(h)?store_.query(raw(h),target):Answer::resource;
    }
    Answer equivalent(Handle a,Handle b)const{
        std::shared_lock lock(mutex_);
        return valid(a)&&valid(b)?store_.equivalent(raw(a),raw(b)):Answer::resource;
    }
    bool release(Handle h){
        std::unique_lock lock(mutex_);
        if(!valid(h))return false;
        leases_[h.slot_]={};
        ++metrics_.releases;
        return true;
    }
    U collect(){
        std::unique_lock lock(mutex_);
        return collect_locked();
    }
    Handle compile(Input a,U fuel=12000000){
        std::unique_lock lock(mutex_);
        unsigned slot=free_slot();
        if(!store_.ready_||slot==max_leases||a.size()>store_.limits_.max_items)return {};
        U keys=store_.key_used_,hits=store_.metrics_.weight_hits;
        auto h=attempt(slot,fuel,[&]{
            return store_.compile(a,fuel);
        });
        // If a nonempty new key could not be cached and released leases
        // exist, make one bounded maintenance pass and remember its proof.
        if(valid(h)&&fuel&&a.size()<=store_.keys_.capacity&&metrics_.releases
            !=last_collected_release_&&store_.key_used_==keys&&store_.metrics_.weight_hits==hits
            &&std::any_of(a.begin(),a.end(),[](U x){
            return x!=0;
        })){
            collect_locked();
            store_.remember_verified(a,raw(h));
        }
        return h;
    }
    Handle compose(Handle a,Handle b,SetOp op,U fuel=12000000){
        std::unique_lock lock(mutex_);
        unsigned slot=free_slot();
        if(slot==max_leases||!valid(a)||!valid(b)||!KnowledgeStore::valid_op(op))return {};
        return attempt(slot,fuel,[&]{
            return store_.compose(raw(a),raw(b),op,fuel);
        });
    }
    Handle compose_many(std::span<const Handle> operands,SetOp op,U fuel=12000000){
        std::unique_lock lock(mutex_);
        unsigned slot=free_slot();
        if(slot==max_leases||operands.empty()||operands.size()>64||op==SetOp::difference
            ||!KnowledgeStore::valid_op(op))return {};
        for(auto h:operands)if(!valid(h))return {};
        return attempt(slot,fuel,[&]{
            std::array<KnowledgeStore::Handle,64> work;
            for(U i=0;i<operands.size();++i)work[i]=raw(operands[i]);
            return store_.compose_many({work.data(),operands.size()},op,fuel);
        });
    }
    bool export_graph(Handle h,DecisionIndex& dst)const{
        std::shared_lock lock(mutex_);
        return valid(h)&&store_.export_graph(raw(h),dst);
    }
    Handle restore_verified(Input weights,std::span<const std::byte> bytes,U fuel=12000000){
        std::unique_lock lock(mutex_);
        unsigned slot=free_slot();
        if(slot==max_leases||!store_.ready_)return {};
        return publish(slot,store_.restore_verified(weights,bytes,fuel));
    }
    U checkpoint_size(std::span<const Handle> roots){
        std::unique_lock lock(mutex_);
        if(!store_.ready_||roots.empty()||roots.size()>max_leases)return 0;
        for(auto h:roots)if(!valid(h))return 0;
        return bytes_for(checkpoint_map(roots,{}),roots.size());
    }
    bool write_checkpoint(std::span<const Handle> roots,std::span<std::byte> out){
        std::unique_lock lock(mutex_);
        if(!store_.ready_||roots.empty()||roots.size()>max_leases)return false;
        for(auto h:roots)if(!valid(h))return false;
        Id n=checkpoint_map(roots,{});
        if(out.size()!=bytes_for(n,roots.size()))return false;
        checkpoint_map(roots,out);
        put(out,0,magic,8);
        put(out,8,n,8);
        put(out,16,roots.size(),8);
        U p=24+12*U(n-2);
        for(auto h:roots){
            put(out,p,store_.scratch_[leases_[h.slot_].root],4);
            p+=4;
        }
        auto digest=checkpoint_sha256(out.first(p));
        std::copy(digest.begin(),digest.end(),out.subspan(p).begin());
        ++metrics_.checkpoint_writes;
        return true;
    }
    // Structural and SHA-256 validation, NOT proof of provenance. Roots are
    // installed atomically; on any failure existing leases and output remain
    // unchanged. No weight-cache associations are restored implicitly.
    bool restore_checkpoint_trusted(std::span<const std::byte> in,std::span<Handle> out,
        U fuel=12000000){
        std::unique_lock lock(mutex_);
        auto& s=store_;
        if(!s.ready_||in.size()<60||get(in,0,8)!=magic)return false;
        U n=get(in,8,8),nr=get(in,16,8);
        if(n<2||n>s.nodes_.capacity||!nr||nr>max_leases||out.size()!=nr||in.size()!=bytes_for(n,
            nr)||nr>~U(0)-serial_)return false;
        std::array<unsigned,max_leases> free{};
        U available=0;
        for(unsigned i=0;i<max_leases&&available<nr;++i)if(!leases_[i].generation)free[available++]
            =i;
        if(available!=nr)return false;
        U payload=in.size()-32;
        auto digest=checkpoint_sha256(in.first(payload));
        if(!std::equal(digest.begin(),digest.end(),in.subspan(payload).begin()))return false;
        auto lev=[&](U i)->U{
            return i<2?64:get(in,24+12*(i-2),4);
        };
        for(U i=2;i<n;++i){
            U p=24+12*(i-2),l=get(in,p,4),lo=get(in,p+4,4),hi=get(in,p+8,4);
            if(l>=64||lo>=i||hi>=i||lo==hi||lev(lo)<=l||lev(hi)<=l)return false;
        }
        U roots_pos=24+12*(n-2);
        std::array<Id,max_leases> roots{};
        for(U i=0;i<nr;++i){
            U r=get(in,roots_pos+4*i,4);
            if(r>=n)return false;
            roots[i]=Id(r);
        }
        // Enforce canonical postorder and exclude unreachable nodes.
        std::fill_n(s.scratch_.p.get(),n,Id(0));
        Id next=2;
        auto check=[&](auto&& self,Id i)->bool{
            if(i<2||s.scratch_[i])return true;
            s.scratch_[i]=1;
            U p=24+12*U(i-2);
            return self(self,Id(get(in,p+4,4)))&&self(self,Id(get(in,p+8,4)))&&i==next++;
        };
        for(U i=0;i<nr;++i)if(!check(check,roots[i]))return false;
        if(next!=n)return false;
        Id start=s.used_;
        s.fuel_=fuel;
        s.scratch_[0]=0;
        s.scratch_[1]=1;
        try{
            for(Id i=2;i<n;++i){
                s.spend();
                U p=24+12*U(i-2);
                s.scratch_[i]=s.intern(unsigned(get(in,p,4)),s.scratch_[get(in,p+4,4)],
                    s.scratch_[get(in,p+8,4)]);
            }
            for(U i=0;i<nr;++i)roots[i]=s.scratch_[roots[i]];
            // Canonical reduced graph cannot contain duplicate triples.
            std::sort(s.scratch_.p.get()+2,s.scratch_.p.get()+n);
            if(std::adjacent_find(s.scratch_.p.get()+2,s.scratch_.p.get()+n)!=s.scratch_.p.get()
                +n)throw Limit{};
        }catch(const Limit&){
            s.rollback(start);
            return false;
        }
        for(U i=0;i<nr;++i)out[i]=publish(free[i],roots[i]);
        ++metrics_.checkpoint_restores;
        return true;
    }
};

}
