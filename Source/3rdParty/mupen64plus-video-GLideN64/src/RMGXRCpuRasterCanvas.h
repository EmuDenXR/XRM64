#pragma once
#include "RMGXR2DSemantics.h"
#include <array>
namespace rmgxr::cpu_canvas {
// Owned by the live source FrameBuffer, never keyed by ROM or retained address.
// Any geometry/depth writer invalidates this all-raster provenance.
enum class Cause:unsigned {None,Upload,Init,NotFullAlpha,Sparse,Depth,InvalidSize,Triangles,Line,DepthRect,WorldPair,Unknown};
struct Surface {
 unsigned width=0,lines=0;
 // Defined RGB coverage survives world writers; pure-raster provenance above does not.
 unsigned imageWidth=0,imageLines=0;
 unsigned triangleFlags=0,triangleCount=0;std::array<float,4>triangleLens{},triangleWZ{};
 // Diagnostic first-loss evidence. It never changes acceptance or restores pixels.
 unsigned cause=0,uploads=0,invalidations=0,lastWidth=0,lastLines=0,lastFlags=0;
 void Invalidate(Cause why=Cause::Unknown){
  if(why==Cause::Init)imageWidth=imageLines=0;
  if(width&&lines){++invalidations;cause=unsigned(why);}
  else if(!cause)cause=unsigned(why);
  width=lines=0;
 }
 void Upload(unsigned w,unsigned h,bool fullAlpha,bool sparse,bool depth){
  const bool accepted=fullAlpha&&!sparse&&!depth&&w>=64&&w<=2048&&h>=64&&h<=2048;
  if(width&&lines&&!accepted)++invalidations;
  triangleFlags=triangleCount=0;triangleLens={};triangleWZ={};
  width=lines=0;++uploads;lastWidth=w;lastLines=h;lastFlags=unsigned(fullAlpha)|(unsigned(sparse)<<1)|(unsigned(depth)<<2);
  cause=unsigned(!fullAlpha?Cause::NotFullAlpha:sparse?Cause::Sparse:depth?Cause::Depth:!accepted?Cause::InvalidSize:Cause::Upload);
  imageWidth=imageLines=0;
  if(accepted){width=imageWidth=w;lines=imageLines=h;}
 }
 bool CompleteImage(unsigned w,unsigned h,unsigned storageHeight)const{
  return imageWidth==w&&w>=64&&h>=64&&imageLines>=two_d::LogicalHeight(h)&&storageHeight>=two_d::LogicalHeight(h);
 }
 bool Complete(unsigned w,unsigned h,unsigned storageHeight)const{
  return width==w&&w>=64&&h>=64&&lines>=two_d::LogicalHeight(h)&&storageHeight>=two_d::LogicalHeight(h);
 }
};
// Explicit CPU screen-space vertices, not an arbitrary perspective world quad.
template<class Params>inline bool FlatVertices(const Params&p){
 if(!p.vertices||p.verticesCount<3||p.verticesCount>4096)return false;
 for(unsigned i=0;i<p.verticesCount;++i){const auto&v=p.vertices[i];
  if(!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)||!std::isfinite(v.w)||std::abs(v.w-1)>.00001f||std::abs(v.z)>.00001f)return false;
 }
 return true;
}
template<class Params>inline bool FlatScreenVertices(const Params&p){return p.rmgxrScreenSpace&&FlatVertices(p);}
inline bool RasterTriangle(bool decodedImage,bool flatScreen,bool ui,bool backdrop,bool world,bool depth){
 return !world&&!depth&&(decodedImage||(flatScreen&&(ui||backdrop)));
}
// RDP screen sprites may use a 320x240 RSP canvas with a doubled 640x480 VI.
// This evidence is for CPU-backed raster menus only, never native world/sky.
inline bool ScreenLens(const float*p,unsigned w,unsigned h){
 if(two_d::PixelOrtho(p,w,h))return true;
 return w>=128&&h>=128&&w%2==0&&two_d::LogicalHeight(h)%2==0&&
  two_d::PixelOrtho(p,w/2,two_d::LogicalHeight(h)/2);
}
}
