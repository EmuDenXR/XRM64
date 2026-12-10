#pragma once
#include <array>
namespace rmgxr::eye_raster {
// Only native eye callbacks: FBO binds and draw commands do not change the
// viewport or scissor box. Non-native planes keep the existing projected path.
template<class Api>class NativePair {
 Api&api;std::array<int,4>source;bool scissor=false,started=false,changed=false;
public:
 NativePair(Api&a,const int*viewport,bool enabled):api(a),source{viewport[0],viewport[1],viewport[2],viewport[3]},scissor(enabled){}
 void Eye(unsigned width,unsigned height){
  if(started)return;started=true;
  changed=source!=std::array<int,4>{0,0,int(width),int(height)};
  if(changed)api.Viewport(0,0,int(width),int(height));
  if(scissor)api.ScissorEnabled(false);
 }
 void Restore(){
  if(!started)return;
  if(changed)api.Viewport(source[0],source[1],source[2],source[3]);
  if(scissor)api.ScissorEnabled(true);
  started=false;
 }
 ~NativePair(){Restore();}
};
}
