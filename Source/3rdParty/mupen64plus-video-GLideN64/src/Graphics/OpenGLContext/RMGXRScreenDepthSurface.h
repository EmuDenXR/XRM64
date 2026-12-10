#pragma once
#include <GL/glcorearb.h>
namespace rmgxr::screen_depth {
// Visibility trial for admitted primitive-depth screen quads only. Retain
// geometry/disparity and caller depth-test enable; never contaminate eye depth.
template<class Api> class SurfaceOverlay {
 Api* api; GLint function=GL_LESS,write=GL_TRUE; bool active;
public:
 SurfaceOverlay(Api* a,bool native,bool admitted,bool primitive):api(a),active(native&&admitted&&primitive){
  if(active){api->GetIntegerv(GL_DEPTH_FUNC,&function);api->GetIntegerv(GL_DEPTH_WRITEMASK,&write);api->DepthFunc(GL_ALWAYS);api->DepthMask(GL_FALSE);}
 }
 ~SurfaceOverlay(){if(active){api->DepthFunc(function);api->DepthMask(write?GL_TRUE:GL_FALSE);}}
 SurfaceOverlay(const SurfaceOverlay&)=delete;
 SurfaceOverlay& operator=(const SurfaceOverlay&)=delete;
};
}
