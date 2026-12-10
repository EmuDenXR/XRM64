#pragma once
#include "RMGXR2DSemantics.h"
namespace rmgxr::depth_clear {
// Explicit original RDP depth-clear proof, not a generic host FBO clear.
inline bool FullSourceClear(bool depthCommand,unsigned width,unsigned height,unsigned colorWidth,
                           float x0,float y0,float x1,float y1,
                           float sx0,float sy0,float sx1,float sy1){
    if(!depthCommand||width<64||width>2048||height<64||height>2048||colorWidth!=width)return false;
    for(float v:{x0,y0,x1,y1,sx0,sy0,sx1,sy1})if(!std::isfinite(v))return false;
    const float fullHeight=float(two_d::LogicalHeight(height));
    return x0>=-1&&x0<=0&&y0>=-1&&y0<=0&&x1>=width-1.f&&x1<=width+1.f&&
        y1>=fullHeight-1&&y1<=fullHeight+1&&sx0<=0&&sy0<=0&&sx1>=width-1.f&&sy1>=fullHeight-1;
}
}
