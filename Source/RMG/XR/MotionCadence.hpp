#pragma once
#include <algorithm>
#include <cmath>
#include <cstring>
#include <cstdint>

namespace rmgxr::async_xr {
inline int MotionRate(const char* s) {
    if(!s)return 0;
    return !std::strcmp(s,"60") ? 60 : !std::strcmp(s,"120") ? 120 : !std::strcmp(s,"-1") ? -1 : 0;
}

// Schedule real intermediate samples on the compositor clock. New source
// frames always win over the optional cap. Do not extrapolate across a stall.
class MotionCadence {
    double previous=0, latest=0, interval=0, lastDelta=0, credit=0;
    std::uint64_t serial=0;
    float fraction=1;
    double phase=1, lastTick=0;
    bool usable=false, capActive=false;
    std::uint64_t endpoint=0;
    unsigned repeats=0,slowSamples=0;
public:
    enum class Action { Source, Generated, Hold };
    void Reset(){*this=MotionCadence{};}
    // A pose outside the warp range still belongs to this timeline.
    // Use its nearest real image without stepping ahead one frame.
    float Fraction(bool canWarp=true)const{return canWarp ? fraction : float(fraction>=.5f);}
    bool NeedsHistory()const{return usable;}
    bool New(std::uint64_t id)const{return serial!=id;}
    Action Tick(int target,double periodMs,double now,std::uint64_t id,double stamp,bool continuous) {
        if (!target || !(periodMs>0&&periodMs<50) || !id || !(stamp>0) || !std::isfinite(now)) {
            Reset();return Action::Source;
        }
        const double step=target<0?1.0:std::min(1.0,periodMs*target*.001);
        const bool fresh=New(id);
        const bool continuing=usable;
        if(fresh) {
            previous=latest; latest=stamp;
            const double dt=latest-previous;
            // At 60 Hz a late upload can leave just 7 ms until the next
            // one. Keep that adjacent pair when the combined gaps still
            // indicate ~60 Hz. Allow wider jitter only while already
            // tracking that rate. Two short gaps never qualify.
            const double span=lastDelta+dt;
            const bool tracking60=capActive && interval>=14 && interval<=20;
            const bool catchUp=dt>=4 && dt<9 && span>=(tracking60?23.:29.) && span<=38;
            usable=continuous && serial && id==serial+1 && (dt>=9 || catchUp) && dt<=75;
            // A late publication lengthens one gap and shortens the next.
            // Estimate cadence over both gaps, but sample motion against
            // the actual pair below. Never smooth across missing frames.
            const double outputPeriod=periodMs/step;
            if(usable) {
                const double measured=lastDelta>0 ? .5*(dt+lastDelta) : dt;
                // One missed VI affects two overlapping gap averages.
                // Wait for a third slow sample before introducing a
                // frame of delay at the 60 FPS cap.
                slowSamples=measured>outputPeriod*1.15 ? std::min(3u,slowSamples+1) : 0;
                lastDelta=dt;
                interval=interval>0 && std::abs(measured-interval)<interval*.4 ?
                    interval*.8+measured*.2 : measured;
            } else {lastDelta=interval=0;slowSamples=0;}
            serial=id;
            // Avoid oscillating between the delayed pair and the newest
            // source as the frame time fluctuates close to the output cap.
            capActive=usable && (target!=60 || capActive || slowSamples==3) &&
                      interval>outputPeriod*(capActive ? 1.09 : 1.15);
            usable=capActive;
            if(!usable){fraction=1;credit=0;return Action::Source;}
            fraction=0;
        }
        if(!usable)return Action::Source;
        credit+=step;
        // A catch-up gap is a publication artifact, not the duration of
        // a game frame. Avoid magnifying callback jitter by dividing by it.
        const double raw=lastDelta<9 ? (now-latest)/interval : (now-previous-interval)/lastDelta;
        const double dtDisplay=now-lastTick;
        lastTick=now;
        // Predict one display tick in units of a source frame. On a
        // new pair, the old endpoint becomes the new origin. Keep phase
        // running even when the output cap skips this display tick.
        const double advanced=phase+periodMs/interval-(fresh ? 1. : 0.);
        const bool regular=continuing && dtDisplay>.5*periodMs && dtDisplay<1.5*periodMs;
        // Corrections to the display clock must be slow enough to absorb
        // independent producer and compositor jitter. A 3 ms late frame
        // at 60 Hz is already 0.18 of a frame. Follow the prediction with
        // a bounded phase error, without extrapolating across a stall.
        double t=raw;
        if(regular && raw>-.25 && raw<1.25)
            t+=std::clamp((advanced-raw)*.92,-.25,.25);
        phase=std::clamp(t,0.,1.);
        t=phase;
        if (credit<.99999 && t<1) return Action::Hold;
        credit=std::max(0.,credit-1.);
        // Rejected motion and its timewarp pose both use the nearer source.
        // At integer display ratios, jitter around the midpoint can show
        // alternating 1/3 ticks instead of 2/2. Break only close ties, and
        // keep this choice out of the next tick's phase prediction.
        // repeats counts emitted samples, excluding capped Hold ticks.
        if(regular && repeats && endpoint==id-1 && std::abs(t-.5)<.045){
            const double ticks=interval*step/periodMs;
            const double exact=std::round(ticks);
            if(std::abs(ticks-exact)<.12)
                t=repeats>=exact ? std::max(t,.5) : std::min(t,.49999);
        }
        if(t<.995 && !fresh && t<=fraction+.001)return Action::Hold;
        const auto next=id-(float(t)<.5f);
        if(!regular)repeats=0;
        else if(next!=endpoint)repeats=1;
        else if(repeats)++repeats;
        endpoint=next;
        if(t>=.995){usable=raw<1.25;fraction=1;return Action::Source;}
        fraction=float(t);
        return Action::Generated;
    }
};
}
