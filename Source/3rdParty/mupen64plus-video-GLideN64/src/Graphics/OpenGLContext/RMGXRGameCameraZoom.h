#pragma once
#include "RMGXRCameraProjectionFactor.h"
namespace rmgxr::camera_zoom {
// Explicit-profile optical adapter. Recover the lens separately from camera
// rotation, translation and homogeneous units; never infer zoom from object size.
inline bool OpticalScale(const float*projection,float width,float height,float&zoom){
 zoom=1;camera::Matrix lens;if(width<=0||height<=0||!std::isfinite(width)||!std::isfinite(height)||!camera::InverseCameraProjection(projection,lens,true))return false;
 if(lens[0]<=0||lens[5]<=0||lens[14]>=0)return false;
 const float fx=-lens[14]/lens[0],fy=-lens[14]/lens[5];
 // Source matrices are16.16 fixed-point. Camera rotation introduces tiny
 // apparent lens offsets; comparing inverse coefficients directly made this
 // depend on homogeneous scale and split one scene into zoomed/unzoomed parts.
 // Bound the apparent optical centre in source pixels, retain it unchanged.
 const float pixelX=std::abs(lens[12]/lens[0])*width*.5f;
 const float pixelY=std::abs(lens[13]/lens[5])*height*.5f;
 if(pixelX>.25f||pixelY>.25f)return false;
 constexpr float baseY=2.41421356237f; // Measured unscoped 45-degree vertical lens.
 const float x=fx/(baseY*height/width),y=fy/baseY;
 if(!std::isfinite(x)||!std::isfinite(y)||std::abs(x-y)>.01f*std::max(x,y)||y<1.01f||y>8)return false;
 zoom=(x+y)*.5f;return true;
}
inline camera::Matrix View(camera::Matrix eye,float zoom){
 if(std::isfinite(zoom)&&zoom>1)for(unsigned column=0;column<2;++column)for(unsigned row=0;row<4;++row)eye[column*4+row]*=zoom;
 return eye;
}
inline bool Apply(const float*projection,float width,float height,camera::Matrix&inverse){
 float zoom;if(!OpticalScale(projection,width,height,zoom))return false;
 // Optical zoom belongs before the headset pose/IPD transform. Scale camera
 // XY only, retaining depth and binocular translation in real world units.
 for(unsigned c=0;c<4;++c){inverse[c*4]*=zoom;inverse[c*4+1]*=zoom;}return true;
}
}
