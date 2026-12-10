#pragma once
#include <cstdlib>
#include <algorithm>
#include <cmath>
#include <cstring>
#include "gSP.h"
#include "VI.h"
#include "RSP.h"
#include "Config.h"
#include "RMGXRSceneViewport.h"
#include "Graphics/OpenGLContext/RMGXRStereoWindow.h"
#include "Graphics/OpenGLContext/RMGXRNativeCameraMath.h"
#include "Graphics/OpenGLContext/RMGXRGameCameraPolicy.h"
#include "Graphics/OpenGLContext/RMGXRForcedProjection.h"
namespace rmgxr::clip_policy {
inline bool Flag(frame_environment::Key key){const char* p=frame_environment::Get(key);return p&&p[0]=='1';}
inline bool Requested(){
    if(stereo_window::Enabled())return false;
    if(!Flag(frame_environment::Key::NATIVE_UNCLIPPED)||!Flag(frame_environment::Key::NATIVE_CAMERA)||!Flag(frame_environment::Key::DIRECT_EYES)||
       RSP.LLE||config.effectiveN64DepthCompare()!=Config::dcDisable)return false;
    // Evaluate the current viewport before the cached projection decision.
    // Reflected inset scenes keep original N64 source clipping, never HMD expansion.
    if(Flag(frame_environment::Key::SHARED_2D)&&scene_viewport::Secondary(VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,
        gSP.viewport.vscale,gSP.viewport.vtrans,{float(gDP.scissor.ulx),float(gDP.scissor.uly),float(gDP.scissor.lrx),float(gDP.scissor.lry)},&gSP.matrix.projection[0][0]))return false;
    // Projection changes far less often than triangle admission; cache the guard.
    static camera::Matrix last{};static bool cached=false,valid=false,projectionEmpty=false,projectionIdentity=false;static uint32_t lastGame=0;
    const uint32_t game=HEADER?sky::Word(HEADER,0x10):0;
    if(!cached||game!=lastGame||std::memcmp(last.data(),gSP.matrix.projection,sizeof(last))!=0){
        std::memcpy(last.data(),gSP.matrix.projection,sizeof(last));camera::Matrix inverse{};
        projectionEmpty=std::all_of(last.begin(),last.end(),[](float v){return v==0.f;});
        projectionIdentity=true;for(unsigned i=0;i<16;++i)if(last[i]!=(i%5==0?1.f:0.f))projectionIdentity=false;
        valid=camera_policy::Inverse(last.data(),inverse);cached=true;lastGame=game;
    }
    if(valid)return true;
    // A verified forced lens is equally valid camera evidence. Do not keep
    // clipping its world to the desktop camera just because the P slot is empty.
    // Read readiness only: no matrix recovery or environment calls per vertex.
    const bool dma=projectionIdentity&&gSP.matrix.modelViewi<32U&&gSP.matrix.rmgxrDmaMatrix[gSP.matrix.modelViewi];
    if(!((projectionEmpty&&gSP.matrix.rmgxrForcedCombined)||dma)||!Flag(frame_environment::Key::GENERIC_PROJECTION)||
       (gSP.changed&CHANGED_MATRIX)||gDP.colorImage.address==gDP.depthImageAddress)return false;
    const auto scope=(std::uint64_t(gDP.colorImage.address)<<32)|gDP.colorImage.width;
    if(camera::gForcedProjection.ReadyFor(scope))return true;
    if(dma&&camera::gForcedProjection.DmaBatchReadyFor(scope,&gSP.matrix.combined[0][0]))return true;
    // Do not clip a proven current-frame environment back to the desktop FOV
    // simply because its scaled angular lens is not a WORLD unit-rigid seed.
    if(!dma||gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||(gSP.geometryMode&(G_ZBUFFER|G_LIGHTING))||VI.width<64||VI.height<64||gDP.colorImage.width!=VI.width)return false;
    const float width=2*std::abs(gSP.viewport.vscale[0]),height=2*std::abs(gSP.viewport.vscale[1]);
    if(!std::isfinite(width)||!std::isfinite(height)||!std::isfinite(gSP.viewport.vtrans[0])||!std::isfinite(gSP.viewport.vtrans[1])||std::abs(width-VI.width)>1||std::abs(height-VI.height)>4||
       std::abs(gSP.viewport.vtrans[0]-width/2)>1||std::abs(gSP.viewport.vtrans[1]-height/2)>1||std::abs(gDP.scissor.ulx)>1||std::abs(gDP.scissor.uly)>1||std::abs(gDP.scissor.lrx-width)>1||std::abs(gDP.scissor.lry-height)>1)return false;
    return camera::gForcedProjection.EnvironmentReadyFor(scope,&gSP.matrix.combined[0][0]);
}
inline bool RawVertex(const SPVertex& v){
    return !(v.modify&(MODIFY_XY|MODIFY_Z))&&std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z)&&std::isfinite(v.w);
}
inline bool Triangle(const SPVertex& a,const SPVertex& b,const SPVertex& c){return Requested()&&RawVertex(a)&&RawVertex(b)&&RawVertex(c);}
inline bool Batch(const SPVertex* vertices,u32 vertexCount,const u16* elements,u32 count){
    if(!Requested()||!vertices||!vertexCount||!count||count>1000000)return false;
    for(u32 i=0;i<count;++i){const auto index=elements?elements[i]:i;if(index>=vertexCount||!RawVertex(vertices[index]))return false;}
    return true;
}
} // namespace rmgxr::clip_policy
