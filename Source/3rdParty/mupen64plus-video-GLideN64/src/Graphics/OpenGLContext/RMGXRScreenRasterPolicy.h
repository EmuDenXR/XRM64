#pragma once
#include <cmath>
#include "gDP.h"
#include "VI.h"
namespace rmgxr::screen_raster {
// Shared evidence: raster commands do not consume the current RSP projection.
// The caller must supply game/pass identity and draw-order classification.
inline bool MainColorNoDepth(unsigned width,unsigned minHeight,unsigned maxHeight){
    return VI.width==width&&VI.height>=minHeight&&VI.height<=maxHeight&&
        gDP.colorImage.width==width&&gDP.colorImage.address!=gDP.depthImageAddress&&
        !gDP.otherMode.depthCompare&&!gDP.otherMode.depthUpdate;
}
inline bool CoversScreen(float x0,float y0,float x1,float y1,unsigned w,unsigned h){
    if(!std::isfinite(x0)||!std::isfinite(y0)||!std::isfinite(x1)||!std::isfinite(y1)||!w||!h)return false;
    return x0>=-1&&y0>=-1&&x0<=1&&y0<=9&&x1>=float(w)-1&&y1>=float(h)-9&&x1<=float(w)+1&&y1<=float(h)+9;
}
// Explicit background commands can be clipped tiles, not full-screen quads.
inline bool VisibleTile(float x0,float y0,float x1,float y1,unsigned w,unsigned h){
    return w&&h&&std::isfinite(x0)&&std::isfinite(y0)&&std::isfinite(x1)&&std::isfinite(y1)&&
        x1>x0&&y1>y0&&x0<float(w)&&y0<float(h)&&x1>0&&y1>0&&
        x0>=-2048&&y0>=-2048&&x1<=2048&&y1<=2048;
}

// Preserve source-command semantics through stripped and one-piece backends.
inline bool gBackgroundCommand=false;
struct BackgroundCommandScope{bool previous;BackgroundCommandScope():previous(gBackgroundCommand){gBackgroundCommand=true;}~BackgroundCommandScope(){gBackgroundCommand=previous;}};

}
