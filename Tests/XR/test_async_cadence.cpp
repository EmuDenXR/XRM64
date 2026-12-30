// Deterministic mailbox scheduling. No runtime, GPU, sleep or elapsed-time measurements.
#include "XRFrameExchange.hpp"
#include "MotionCadence.hpp"
#include <cassert>
#include <algorithm>
#include <cstdlib>
#include <iostream>

namespace {
struct Layers { int pose = 0, hud = 0; };
using Queue = rmgxr::async_xr::Exchange<Layers>;
constexpr int ticks = 720; // exact common multiple of all simulated rates

void schedule(int viRate, int displayRate, int worldEvery, int phase) {
    const int viPeriod = ticks / viRate, displayPeriod = ticks / displayRate;
    const int worldRate = viRate / worldEvery;
    auto require = [&](bool ok, const char* reason) {
        if (ok) return;
        std::cerr << "vi=" << viRate << " display=" << displayRate << " world=" << worldRate
                  << " phase=" << phase << " failed: " << reason << '\n';
        std::exit(1);
    };
    Queue box;
    int pixels[Queue::Planes][Queue::Count]{};
    Queue::Snapshot pinned{};
    int lastWorld = 0, lastFresh = -1;
    int fresh = 0, held = 0, dropped = 0, hudOnly = 0;
    // Warm up one complete cycle, then count the next. Keep the reader
    // pinned between display events, even across multiple publications.
    for (int t = 0; t < 2*ticks; ++t) {
        const int vi = t / viPeriod;
        const int world = vi / worldEvery + 1;
        if (t % viPeriod == 0) {
            const bool draw = vi % worldEvery == 0;
            auto write = [&](int plane, int stamp) {
                const int slot = box.Free(plane);
                require(slot >= 0 && slot < Queue::Count, "producer ran out of slots");
                pixels[plane][slot] = stamp;
                return slot;
            };
            // A HUD-only VI keeps the previous world's pixels and pose.
            const int slot = draw ? write(Queue::World, world) : -1;
            const int hud = write(Queue::Hud, vi + 1);
            const bool superseded = box.Publish({world,vi + 1}, {slot,hud,-1});
            require(superseded == (draw && world - 1 > lastWorld), "unseen world accounting");
            if (t >= ticks) {
                dropped += superseded;
                hudOnly += !draw;
            }
        }
        if (t % displayPeriod != phase) continue;
        if (lastWorld) {
            require(pixels[Queue::World][pinned.ref[Queue::World].slot] == pinned.layers.pose &&
                    pixels[Queue::Hud][pinned.ref[Queue::Hud].slot] == pinned.layers.hud,
                    "writer replaced pinned pixels");
            box.Release();
        }
        pinned = box.Take();
        const auto w = pinned.ref[Queue::World], h = pinned.ref[Queue::Hud];
        require(w.serial == std::uint64_t(world) && w.slot >= 0 && w.slot < Queue::Count &&
                pinned.layers.pose == world && pixels[Queue::World][w.slot] == world, "stale world or pose");
        require(h.serial == std::uint64_t(vi + 1) && h.slot >= 0 && h.slot < Queue::Count &&
                pinned.layers.hud == vi + 1 && pixels[Queue::Hud][h.slot] == vi + 1, "stale HUD");
        const int sampledWorld = static_cast<int>(w.serial);
        if (sampledWorld != lastWorld) {
            if (t >= ticks) {
                ++fresh;
                // At 60/90, new worlds must be spaced one or two display
                // ticks apart. At 60/120 the interval is exactly two.
                const int gap = (t - lastFresh) / displayPeriod;
                require(gap >= std::max(1, displayRate / worldRate) &&
                        gap <= (displayRate + worldRate - 1) / worldRate, "uneven sample gap");
            }
            lastFresh = t;
        } else if (t >= ticks) ++held;
        lastWorld = sampledWorld;
    }
    box.Release();
    require(fresh == std::min(worldRate,displayRate) && fresh + held == displayRate &&
            fresh + dropped == worldRate && hudOnly == viRate - worldRate, "cycle totals");
}
}

int main() {
    using namespace rmgxr::async_xr;
    using Step=MotionCadence::Action;
    assert(MotionRate("60")==60 && MotionRate("120")==120 && MotionRate("-1")==-1);
    assert(!MotionRate("600") && !MotionRate(nullptr) && !MotionRate("-2"));
    for(int hz : {60,90,120}) for(int cap : {60,120,-1}) {
        MotionCadence cad;
        int middles=0;
        for(int i=0;i<hz;++i) {
            int frame=i/(hz/30);
            auto action=cad.Tick(cap,1000./hz,100.+1000.*i/hz,1+frame,100.+1000.*frame/30,true);
            if(action==Step::Generated && cad.Fraction()>0.001f && cad.Fraction()<.999f)++middles;
        }
        assert(middles>0 && middles<=hz-30);
        assert(cad.Tick(cap,1000./hz,1120,30,100.+29000./30,true)==Step::Source);
        assert(cad.Tick(cap,1000./hz,1150,32,1150,true)==Step::Source);
        assert(cad.Tick(cap,1000./hz,1183,33,1183,false)==Step::Source);
        assert(cad.Tick(cap,1000./hz,1290,34,1290,true)==Step::Source);
        cad.Reset();
        assert(cad.Tick(cap,1000./hz,1320,34,1290,true)==Step::Source);
    }
    // Alternate the source callback by 1.5 ms around a steady 60 Hz.
    // Real endpoint selection must remain monotonic, and generated samples
    // should progress evenly at the 120 Hz compositor rate.
    for(int cap:{120,-1}) {
        MotionCadence cad;
        double previous=0,velocity=0,energy=0;
        int samples=0;
        for(int tick=0;tick<240;++tick){
            const int id=tick/2+1;
            const double period=1000./120;
            const double stamp=100.+(id-1)*2*period+(id%2?1.5:-1.5);
            auto step=cad.Tick(cap,period,104.+tick*period,id,stamp,true);
            double position=step==Step::Source?id:step==Step::Hold?previous:id-1+double(cad.Fraction());
            assert(position>=previous && position<=id);
            const double advance=position-previous;
            if(tick>=30){
                assert(step==Step::Generated);
                assert((cad.Fraction()<.5f)==(tick%2==0));
                energy+=(advance-velocity)*(advance-velocity);
                ++samples;
            }
            previous=position;
            velocity=advance;
        }
        assert(std::sqrt(energy/samples)<.06);
        assert(cad.Tick(cap,1000./120,2300.,120,2100.,true)==Step::Source);
        assert(cad.Tick(0,1000./120,2310.,121,2309.,true)==Step::Source);
    }
    // A 60 Hz callback alternating by 0.5 ms crosses the compositor
    // boundary. Rejected motion and pose selection still need two ticks
    // per endpoint at 120 Hz, not alternating one and three ticks.
    for(int cap:{120,-1}) {
        MotionCadence cad;
        int endpoint=0, age=0;
        auto stamp=[](int id){return 100.+(id-1)*1000./60+(id%2?.5:-.5);};
        for(int tick=1;tick<500;++tick){
            int id=tick/2+1;
            const double now=100.+tick*1000./120;
            if(stamp(id)>now)--id;
            const auto action=cad.Tick(cap,1000./120,now,id,stamp(id),true);
            const int selected=action==Step::Hold ? endpoint :
                action==Step::Source ? id : id-(cad.Fraction()<.5f);
            if(selected!=endpoint){
                if(tick>40)assert(age==2 && selected==endpoint+1);
                age=0;
            }
            endpoint=selected;
            ++age;
        }
        assert(cad.Tick(cap,1000./120,4300.,251,4300.,false)==Step::Source);
        assert(cad.Tick(cap,1000./120,4317.,254,4317.,true)==Step::Source);
    }
    // Consecutive 60 Hz publications can alternate between gaps of
    // 10.67 ms and 22.67 ms. Sample the newest arrived frame at each
    // actual compositor tick, including callbacks crossing a boundary.
    for(int hz:{90,120}) for(int cap:{60,120,-1}) for(double jitter:{-3.,3.}){
        MotionCadence cad;
        const double period=1000./hz;
        auto stamp=[jitter](int id){return 100.+(id-1)*1000./60+(id%2?jitter:-jitter);};
        int id=0;
        double shown=0;
        for(int tick=1;tick<3*hz;++tick){
            const double now=100.+tick*period;
            while(stamp(id+1)<=now)++id;
            const auto action=cad.Tick(cap,period,now,id,stamp(id),true);
            const double next=action==Step::Hold ? shown :
                action==Step::Source ? id : id-1+double(cad.Fraction());
            if(tick>30){
                if(cap==60)assert(action==Step::Source);
                else assert(std::abs(next-shown-60./hz)<.10);
            }
            shown=next;
        }
    }
    // Real game ticks are evenly spaced, but work before publication
    // and the wait-frame callback can vary independently. Check motion
    // across both clocks, including the occasional missing mailbox frame.
    for(int hz:{90,120})for(int cap:{120,-1}){
        const double period=1000./hz, advance=60./hz;
        auto stamp=[](int i){
            return 100.+i*1000./60+2.4*std::sin(i*1.67)+.8*std::sin(i*.78);
        };
        double energy=0;
        int samples=0;
        for(int offset=0;offset<12;++offset){
            MotionCadence cad;
            int frame=0;
            double shown=0;
            for(int tick=0;tick<6*hz;++tick){
                const double now=100.+(tick+offset/12.)*period+1.45*std::sin(tick*2.46);
                const int previous=frame;
                while(stamp(frame+1)<=now)++frame;
                const auto step=cad.Tick(cap,period,now,frame+1,stamp(frame),true);
                const double next=step==Step::Hold ? shown :
                    step==Step::Source ? frame+1 : frame+double(cad.Fraction());
                if(frame>previous+1)assert(step==Step::Source && !cad.NeedsHistory());
                if(tick>hz){
                    assert(next>=shown && next<=frame+1);
                    if(frame<=previous+1)assert(next-shown<=1.001);
                    const double error=next-shown-advance;
                    energy+=error*error;
                    ++samples;
                }
                shown=next;
            }
        }
        const double rms=std::sqrt(energy/samples);
        std::cout<<"60 -> "<<hz<<" Hz, cap="<<cap<<" step RMS="<<rms<<std::endl;
        assert(rms<.065);
    }
    // One publication 9 ms late leaves 7.67 ms until the next frame.
    // Never jump to the new endpoint if the mailbox delivered both.
    for(int hz:{90,120})for(int cap:{120,-1,60}){
        const double period=1000./hz;
        auto stamp=[](int i){return 100.+i*1000./60+(i%20==13 ? 9. : 0.);};
        int caught=0,dropped=0;
        for(int offset=0;offset<24;++offset){
            MotionCadence cad;
            int frame=0;
            double shown=0;
            for(int tick=0;tick<3*hz;++tick){
                const double now=100.+(tick+offset/24.)*period;
                const int previous=frame;
                while(stamp(frame+1)<=now)++frame;
                const auto step=cad.Tick(cap,period,now,frame+1,stamp(frame),true);
                const double next=step==Step::Hold ? shown :
                    step==Step::Source ? frame+1 : frame+double(cad.Fraction());
                if(cap==60)assert(!cad.NeedsHistory() && step==Step::Source);
                if(frame>previous+1){
                    ++dropped;
                    assert(!cad.NeedsHistory() && step==Step::Source);
                }else if(tick>hz){
                    assert(next>=shown && next-shown<=1.001);
                    if(frame!=previous && stamp(frame)-stamp(previous)<9.){
                        ++caught;
                        if(cap!=60)assert(cad.NeedsHistory());
                    }
                }
                shown=next;
            }
        }
        assert(caught && dropped);
    }
    // Tight bursts, projection changes, gaps and sustained oversupply
    // must not inherit a plausible earlier game clock.
    for(int mode=0;mode<4;++mode){
        MotionCadence cad;
        auto push=[&](int id,double ms,bool same=true){
            return cad.Tick(-1,1000./120,ms,id,ms,same);
        };
        push(1,100);push(2,117);push(3,143);
        if(mode==0)assert(push(4,145)==Step::Source);
        if(mode==1)assert(push(4,150,false)==Step::Source);
        if(mode==2)assert(push(5,150)==Step::Source);
        if(mode==3){
            push(4,150);
            assert(cad.NeedsHistory());
            assert(push(5,157)==Step::Source);
        }
        assert(!cad.NeedsHistory());
    }
    // A real stall or a dropped pair must break the short-gap history.
    // A sustained 30 -> 60 -> 30 change must also follow the new rate.
    {
        MotionCadence cad;
        int id=0;
        double stamp=100;
        auto publish=[&](double dt,int count=1){
            stamp+=dt;id+=count;
            return cad.Tick(60,1000./120,stamp,id,stamp,true);
        };
        assert(publish(0)==Step::Source);
        for(int i=0;i<5;++i)publish(1000./30);
        assert(publish(100)==Step::Source);
        assert(publish(1000./60)==Step::Source);
        for(int i=0;i<5;++i)publish(1000./30);
        assert(publish(1000./30,2)==Step::Source);
        assert(publish(1000./60)==Step::Source);
        for(int i=0;i<3;++i){
            for(int j=0;j<5;++j)publish(1000./30);
            assert(cad.Tick(60,1000./120,stamp+1000./120,id,stamp,true)==Step::Generated);
            for(int j=0;j<5;++j){
                const auto action=publish(1000./60);
                if(j>=2)assert(action==Step::Source);
            }
        }
    }
    // At 60 -> 90 the predicted poses advance by one or two XR ticks
    // per game frame. A steady turn can therefore cross the warp limit
    // repeatedly. The fallback camera must never skip a whole source.
    for(int hz:{72,90,120})for(int cap:{120,-1}){
        MotionCadence cad;
        const double period=1000./hz;
        int previous=0,warps=0,rejections=0,worst=0;
        for(int tick=0;tick<hz*3;++tick){
            const double now=1.+tick*period;
            const int id=1+int(now*60/1000);
            auto prediction=[&](int frame){return int(std::floor((frame-1)*hz/60.));};
            const bool warp=hz==120 ? id%3!=0 : prediction(id)-prediction(id-1)==1;
            const auto step=cad.Tick(cap,period,100.+now,id,100.+(id-1)*1000./60,true);
            const float t=cad.Fraction(warp);
            if(!warp)assert(t==0 || t==1);
            const int pose=step==Step::Hold ? previous : id-(step==Step::Generated && t<.5f);
            if(tick>12){
                assert(pose>=previous);
                worst=std::max(worst,pose-previous);
                if(warp && step==Step::Generated && t>0 && t<1)++warps;
                if(!warp)++rejections;
            }
            previous=pose;
        }
        std::cout<<"head turn "<<hz<<" Hz, largest pose step="<<worst<<std::endl;
        assert(warps && rejections && worst==1);
    }
    // One extra VI in an otherwise native 60 Hz sequence must not
    // activate the delayed 60 FPS path or require stereo history copies.
    for(int hz:{72,90,120})for(double jitter:{-3.,0.,3.}){
        MotionCadence cad;
        auto stamp=[&](int id){return 100.+(id-1+(id>20))*1000./60+(id%2?jitter:-jitter);};
        int id=1;
        for(int tick=1;tick<hz*2;++tick){
            const double now=101.+tick*1000./hz;
            while(stamp(id+1)<=now)++id;
            assert(cad.Tick(60,1000./hz,now,id,stamp(id),true)==Step::Source);
            assert(!cad.NeedsHistory());
        }
    }
    // The 60 FPS cap presents two samples per 30 FPS source, even
    // when it holds intervening headset ticks. At a shaky midpoint a
    // rejected fit must keep each endpoint for the same display time.
    for(int hz:{90,120}){
        MotionCadence cad;
        auto stamp=[](int id){return 100.+(id-1)*1000./30+(id%2?2.:-2.);};
        int id=1,endpoint=0,age=0;
        for(int tick=0;tick<hz*3;++tick){
            const double now=100.+(hz==90?5.5:8.)+tick*1000./hz;
            while(stamp(id+1)<=now)++id;
            const auto step=cad.Tick(60,1000./hz,now,id,stamp(id),true);
            const int chosen=step==Step::Hold ? endpoint :
                             id-(step==Step::Generated && cad.Fraction()<.5f);
            if(chosen!=endpoint){
                if(tick>75)assert(age==hz/30 && chosen==endpoint+1);
                age=0;
            }
            endpoint=chosen;
            ++age;
        }
    }
    MotionCadence native;
    for(int i=0;i<60;++i)
        assert(native.Tick(60,1000./120,100.+i*1000./60,i+1,100.+i*1000./60,true)==Step::Source);
    for (int hz : {90,120}) {
        // Every relative phase, including simultaneous producer/display ticks.
        for (int phase = 0; phase < ticks / hz; ++phase) {
            schedule(60, hz, 1, phase);
            schedule(60, hz, 2, phase);  // 30 new worlds + 30 HUD-only publications
            schedule(180, hz, 1, phase); // faster producer, latest world wins
            schedule(240, hz, 2, phase); // HUD update can arrive before the world is taken
        }
    }
    std::cout << "Async exchange PASS (logical ticks): 60 input, 90/120 display, "
                 "HUD-only updates, held worlds, oversupply and pinned slots\n";
}
