#pragma once
namespace asc {
// Workload-aware batch entry point. The compile threshold is a bounded
// heuristic. Release retained storage before any one-shot fallback.
struct BatchStats {
    U peak_heap=0,compiled_queries=0,fallback_queries=0;
    unsigned strategy=0;
    Answer status=Answer::yes;
};
inline BatchStats decide_batch(Input a,Input targets,std::span<Answer> out,U cap=64ULL<<20){
    BatchStats report;
    if(targets.size()!=out.size()){
        std::fill(out.begin(),out.end(),Answer::invalid);
        report.status=Answer::invalid;
        return report;
    }
    SuperIndex index(cap);
    bool compiled=false;
    if(targets.size()>=8){
        compiled=index.build(a);
        report.peak_heap=index.peak_heap();
        report.strategy=index.strategy();
    }
    for(std::size_t i=0;i<targets.size();++i){
        if(compiled){
            auto r=index.query(targets[i]);
            if(r!=Answer::resource){
                out[i]=r;
                ++report.compiled_queries;
                continue;
            }
            index.clear();
            compiled=false;
        }
        Stats s;
        out[i]=evaluate(a,targets[i],cap,"auto",s);
        if(out[i]==Answer::resource)report.status=Answer::resource;
        report.peak_heap=std::max(report.peak_heap,s.peak);
        ++report.fallback_queries;
    }
    return report;
}

}
