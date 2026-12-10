#pragma once
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <sstream>
#include <string>

namespace rmgxr::cadence {
// Observations only. No OpenXR/GL calls, sleeping, scheduling or allocation per
// frame. Fixed windows and a hard report cap keep ordinary play logs bounded.
class Recorder {
public:
    static constexpr unsigned Window = 240, MaxReports = 64;
    static double Now() {
        return std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
    }
    struct Sample {
        double wait=0, images=0, work=0, end=0, between=0, freshGap=0;
        std::int64_t predicted=0, period=0;
        bool fresh=false, held=false, menu=false, forced=false, render=false;
        std::uint64_t pairs=0; std::uint32_t layerCount=0;
    };
    bool Active() const { return reports < MaxReports; }
    void Begin(double at) {
        if(!Active()) return;
        begin=at; images=0;
        between=lastEnd>0 ? at-lastEnd : 0;
    }
    void Waited(double at) { if(Active()) waited=at; }
    void Images(double ms) { if(Active()) images+=ms; }
    void Deferred() { if(Active()) ++deferred; }
    void Coalesced() { if(Active()) ++coalesced; }
    void EarlyWaitQueued() { if(Active()) ++earlyWaitQueued; }
    void Prefetched(bool available,double workerMs) {
        if(Active()){++prefetched;prefetchReady+=available;prefetchWorkerMs+=workerMs;}
    }
    void Finish(double endStart,double endDone,std::int64_t predicted,
                std::int64_t period,bool render,bool fresh,bool held,
                bool menu,bool forced,std::uint64_t pairs,std::uint32_t layerCount) {
        if(!Active() || count==Window) return;
        auto& s=samples[count++];
        s={waited-begin,images,endStart-waited,endDone-endStart,between,0,
           predicted,period,fresh,held,menu,forced,render,pairs,layerCount};
        if(fresh) { s.freshGap=lastFresh>0 ? endDone-lastFresh : 0; lastFresh=endDone; }
        lastEnd=endDone;
    }
    bool Full() const { return count==Window; }
    bool Pending() const { return count!=0; }
    std::string Report() {
        if(!count || !Active()) return {};
        auto percentile=[&](auto field,bool freshOnly,double fraction) {
            std::array<double,Window> values{}; unsigned n=0;
            for(unsigned i=0;i<count;++i)
                if(!freshOnly || samples[i].freshGap>0) values[n++]=field(samples[i]);
            if(!n) return 0.;
            std::sort(values.begin(),values.begin()+n);
            return values[static_cast<unsigned>((n-1)*fraction)];
        };
        unsigned fresh=0,held=0,menu=0,forced=0,render=0,empty=0,auxOnly=0;std::uint64_t pairs=0;
        for(unsigned i=0;i<count;++i) {
            const auto&s=samples[i];fresh+=s.fresh;held+=s.held;menu+=s.menu;
            forced+=s.forced;render+=s.render;pairs+=s.pairs;
            empty+=s.layerCount==0;
            auxOnly+=s.layerCount!=0&&!s.fresh&&!s.held;
        }
        std::ostringstream out; out.setf(std::ios::fixed);out.precision(3);
        out<<"1.22E CADENCE window="<<++reports<<" frames="<<count
           <<" fresh="<<fresh<<" held="<<held<<" empty="<<empty
           <<" menu="<<menu<<" forced="<<forced<<" deferred="<<deferred
           <<" coalesced="<<coalesced
           <<" early_queue="<<earlyWaitQueued<<" prefetched="<<prefetched
           <<" prefetch_ready="<<prefetchReady
           <<" worker_wait_mean_ms="<<(prefetched?prefetchWorkerMs/prefetched:0.)
           <<" shouldRender="<<render<<" drawPairs="<<pairs<<" aux_only="<<auxOnly<<" no_projection="<<count-fresh-held;
        auto add=[&](const char*name,auto field,bool onlyFresh=false) {
            out<<' '<<name<<"[p50="<<percentile(field,onlyFresh,.50)
               <<",p95="<<percentile(field,onlyFresh,.95)
               <<",max="<<percentile(field,onlyFresh,1.)<<']';
        };
        add("wait_ms",[](const Sample&s){return s.wait;});
        add("image_wait_ms",[](const Sample&s){return s.images;});
        add("work_ms",[](const Sample&s){return s.work;});
        add("end_ms",[](const Sample&s){return s.end;});
        add("between_ms",[](const Sample&s){return s.between;});
        add("cpu_fresh_gap_ms",[](const Sample&s){return s.freshGap;},true);
        out<<" period_ns="<<samples[count-1].period
           <<" predicted_ns="<<samples[count-1].predicted;
        count=deferred=coalesced=earlyWaitQueued=prefetched=prefetchReady=0;prefetchWorkerMs=0;
        return out.str();
    }
    void Reset() { *this=Recorder{}; }
private:
    std::array<Sample,Window> samples{};
    unsigned count=0,reports=0,deferred=0,coalesced=0,earlyWaitQueued=0,prefetched=0,prefetchReady=0;
    double begin=0,waited=0,images=0,between=0,lastEnd=0,lastFresh=0,prefetchWorkerMs=0;
};
}
