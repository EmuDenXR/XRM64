#include "FrameCadence.hpp"
#include <cassert>
#include <iostream>
using rmgxr::cadence::Recorder;
int main(){
    Recorder r;
    assert(r.Report().empty()&&!r.Pending()&&r.Active());
    double t=100;
    for(unsigned i=0;i<Recorder::Window;++i,t+=20){
        r.Begin(t);r.Waited(t+2);r.Images(.25);r.Images(.5);
        r.Deferred();
        r.Finish(t+12,t+13,1000+i*10,10,true,i%2==0,i%2!=0,false,true,42,1);
    }
    assert(r.Full());
    auto report=r.Report();
    for(const char* token:{"frames=240 fresh=120 held=120 empty=0","menu=0 forced=240 deferred=240",
                          "wait_ms[p50=2.000,p95=2.000,max=2.000]",
                          "image_wait_ms[p50=0.750,p95=0.750,max=0.750]",
                          "work_ms[p50=10.000,p95=10.000,max=10.000]",
                          "end_ms[p50=1.000,p95=1.000,max=1.000]",
                          "cpu_fresh_gap_ms[p50=40.000,p95=40.000,max=40.000]"})
        assert(report.find(token)!=std::string::npos);
    // The last fresh time survives windows; shutdown partial reports do not
    // invent held/fresh samples or a new display time.
    r.Begin(t);r.Waited(t);r.Finish(t+1,t+2,9,10,false,false,false,true,false,0,0);
    assert(r.Report().find("frames=1 fresh=0 held=0 empty=1 menu=1 forced=0 deferred=0")!=std::string::npos);
    for(unsigned batch=2;batch<Recorder::MaxReports;++batch){
        r.Begin(t);r.Waited(t);r.Finish(t,t,0,0,false,false,false,false,false,0,0);
        assert(!r.Report().empty());
    }
    assert(!r.Active());r.Begin(1);r.Waited(2);r.Images(3);r.Deferred();
    r.Finish(4,5,0,0,true,true,false,false,false,1,1);
    assert(!r.Pending()&&r.Report().empty());
    r.Reset();assert(r.Active()&&!r.Pending());
    r.Begin(5);r.Waited(6);r.Finish(7,8,0,0,true,true,false,false,false,1,1);
    assert(r.Report().find("cpu_fresh_gap_ms[p50=0.000,p95=0.000,max=0.000]")!=std::string::npos);
    // Fresh and held projection, standalone HUD, standalone resize, zero-layer.
    r.Reset();
    for(unsigned i=0;i<5;++i){
        r.Begin(100+i*5);r.Waited(101+i*5);
        r.Finish(102+i*5,103+i*5,1000+i*10,10,i!=4,i==0,i==1,i==2,false,0,i==4?0:1);
    }
    const auto submitted=r.Report();
    assert(submitted.find("frames=5 fresh=1 held=1 empty=1")!=std::string::npos);
    assert(submitted.find("aux_only=2 no_projection=3")!=std::string::npos);
    assert(Recorder::Now()>0);
    std::cout<<"Frame cadence PASS: actual fixed recorder, fresh/held/empty, wait/image/work/end clocks, quantiles, cross-window state, partial flush, hard report cap, reset\n";
}
