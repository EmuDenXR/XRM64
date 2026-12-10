#pragma once
#include "RMGXRNativeCameraMath.h"
namespace rmgxr::screen_geometry {
// Invert the original N64 viewport, not the cropped VI output. Screen-space
// vertices carry normalized raster depth (including S2DEX primitive depth).
// Result is homogeneous game clip space and can use the same native lens path.
inline bool RasterToClip(const float*scale,const float*trans,camera::Matrix&out){
    for(unsigned i=0;i<3;++i)if(!std::isfinite(scale[i])||!std::isfinite(trans[i])||std::abs(scale[i])<1e-6f)return false;
    out={};out[0]=1/scale[0];out[5]=-1/scale[1];out[10]=1/scale[2];
    out[12]=-trans[0]/scale[0];out[13]=trans[1]/scale[1];out[14]=-trans[2]/scale[2];out[15]=1;
    return true;
}
inline bool RasterPlaneAtDepth(const float*scale,const float*trans,float clipDepth,camera::Matrix&out){
 if(!std::isfinite(clipDepth)||std::abs(clipDepth)>1||!RasterToClip(scale,trans,out))return false;
 out[10]=0;out[14]=clipDepth;return true;
}
// Explicit Manual World raster rule: depth is physical camera distance, size
// changes XY only. RDP sprites have no recoverable source world Z.
inline bool ManualRasterPlane(const float*p,float distance,float size,float units,camera::Matrix&out){
 if(!p||!std::isfinite(distance)||distance<=0||!std::isfinite(size)||size<=0||!std::isfinite(units)||units<=0)return false;
 for(unsigned i=0;i<16;++i)if(!std::isfinite(p[i]))return false;
 for(unsigned i:{1U,2U,3U,4U,6U,7U,12U,13U})if(std::abs(p[i])>1e-5f)return false;
 if(p[0]<=1e-5f||p[5]<=1e-5f||std::abs(p[11]+1)>1e-5f||p[15]<0)return false;
 const float z=-distance*units,w=p[11]*z+p[15];if(!std::isfinite(w)||w<=0)return false;
 out={};out[0]=w/p[0]*size;out[5]=w/p[5]*size;out[12]=-p[8]*z/p[0];out[13]=-p[9]*z/p[5];out[14]=z;out[15]=1;return true;
}
// Mixed high-resolution menus can update only fragments of an initialized
// source image. A translated positive-W stage is separate from a world lens.
inline bool RetainedRasterStage(const float*p,unsigned width,unsigned height,unsigned colorWidth,unsigned depth,bool raster,bool geometry){
 if(!p||width<512||height<384||width!=colorWidth||depth||!raster||!geometry)return false;
 for(unsigned i=0;i<16;++i)if(!std::isfinite(p[i]))return false;
 for(unsigned i:{1U,2U,3U,4U,6U,7U,8U,9U,12U,13U})if(std::abs(p[i])>1e-5f)return false;
 return p[0]>.01f&&p[5]>.01f&&p[10]<-1&&std::abs(p[11]+1)<1e-5f&&p[14]>0&&p[15]>=64;
}

}
