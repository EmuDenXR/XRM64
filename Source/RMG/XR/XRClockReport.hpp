#pragma once
#include <array>
#include <atomic>
#include <cstdint>
#include <algorithm>
#include <chrono>
#include <mutex>
#include <sstream>
#include <locale>

namespace rmgxr::async_xr {
// Emit on the emulator thread only. One tick per video swap, never per eye,
// OpenXR wait or forced completion of a deferred source.
class ClockReport {
    struct Counters {
        unsigned vi=0, produced=0, dropped=0, submitted=0, fresh=0, held=0, empty=0, hud=0, generated=0;
        int target=0;
        double wait=0,end=0,copy=0,period=0,maxGap=0;
        std::array<double,512> gaps{};
        unsigned n=0;
    } c;
    double start=0,last=0;
    std::mutex mutex;
public:
    // Unlike the optional log, taking a reading never drains the counters.
    std::atomic<uint32_t> visibleFrames{0},generatedFrames{0};
    static double Now() {
        return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count();
    }
    void Reset() {
        std::lock_guard<std::mutex> lock(mutex);
        c={};start=last=0;
        visibleFrames=0;generatedFrames=0;
    }
    void Produce(bool dropped) {
        std::lock_guard<std::mutex> lock(mutex);
        ++c.produced;c.dropped+=dropped;
    }
    void Submit(double period,double wait,double end,double copy,bool fresh,bool held,bool empty,bool hud,
                bool generated=false,int target=0) {
        std::lock_guard<std::mutex> lock(mutex);
        if(!empty)visibleFrames.fetch_add(1,std::memory_order_relaxed);
        if(!empty && generated)generatedFrames.fetch_add(1,std::memory_order_relaxed);
        ++c.submitted;c.period=period;c.wait+=wait;c.end+=end;c.copy+=copy;
        c.generated+=generated;c.target=target;
        c.fresh+=fresh;c.held+=held;c.empty+=empty;c.hud+=hud;
    }
    std::string Sample(bool async,int mr,bool flush=false) {
        const double now=Now();
        Counters s;
        double seconds;
        {
            std::lock_guard<std::mutex> lock(mutex);
            if(!start)start=now;
            if(!flush){
                ++c.vi;
                if(last){
                    c.maxGap=std::max(c.maxGap,now-last);
                    if(c.n<c.gaps.size())c.gaps[c.n++]=now-last;
                }
                last=now;
            }
            seconds=(now-start)*.001;
            if(seconds<(flush?.5:4.) || !c.vi)return {};
            s=c;c={};start=now;
        }
        std::sort(s.gaps.begin(),s.gaps.begin()+s.n);
        const auto n=std::max(1u,s.submitted);
        std::ostringstream out;
        out.imbue(std::locale::classic());out.setf(std::ios::fixed);out.precision(3);
        out<<"XR_CLOCK seconds="<<seconds<<" vi="<<s.vi<<" submitted="<<s.submitted
           <<" fresh="<<s.fresh<<" held="<<s.held<<" skipped="<<s.dropped
           <<" period_ms="<<s.period<<" wait_ms="<<s.wait/n<<" end_ms="<<s.end/n
           <<" mr="<<mr<<" active="<<int(async)<<" produced="<<s.produced
           <<" dropped="<<s.dropped<<" empty="<<s.empty<<" hud="<<s.hud
           <<" copy_ms="<<s.copy/n<<" max_gap_ms="<<s.maxGap
           <<" vi_gap_p95_ms="<<(s.n?s.gaps[(s.n-1)*95/100]:0.)
           <<" interpolated="<<s.generated<<" interpolation_target="<<s.target;
        return out.str();
    }
};
}
