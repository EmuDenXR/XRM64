#pragma once
#include "../../3rdParty/mupen64plus-core/src/main/RmgXrFrameStats.h"
#include <algorithm>
#include <cmath>

namespace XR::quest {
struct FrameMeter {
    // All rates use the same monotonic interval. The source counters advance
    // at the emulated VI, even when the application reuses a stereo pair.
    struct Reading {
        int game=-1,vr=-1,xr=-1,generated=-1,vi=-1,peak=-1;
        int timing=-1,tier=-3;
    } display;
    double start=-1,last=-1,lastPair=-1,maxGap=0;
    uint32_t flips=0,vi=0,submitted=0,generated=0,pairs=0;

    bool Tick(double now,const rmgxr_frame_stats& source,bool pair,
              uint32_t submissions,uint32_t synthetic){
        if(last>=0 && (now<last || now-last>2000)) *this={};
        last=now;
        if(pair){
            if(lastPair>=0)maxGap=std::max(maxGap,now-lastPair);
            lastPair=now;
            ++pairs;
        }
        const double elapsed=now-start;
        if(start>=0 && elapsed<1000)return false;
        if(start>=0){
            const auto rate=[&](uint32_t n){return int(std::lround(n*1000.0/elapsed));};
            display.game=source.flips ? rate(source.flips-flips) : -1;
            display.vr=rate(pairs);
            display.xr=rate(submissions-submitted);
            display.generated=rate(synthetic-generated);
            display.vi=rate(source.vi-vi);
            display.peak=maxGap ? int(std::lround(maxGap)) : -1;
        }
        display.timing=source.game_mode==-2 ? -1 : source.timing;
        display.tier=source.visibility<0 ? -3 : source.tier;
        start=now;
        flips=source.flips;vi=source.vi;submitted=submissions;generated=synthetic;
        pairs=0;maxGap=0;
        return true;
    }
};
}
