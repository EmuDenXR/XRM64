#pragma once
#include <GL/glcorearb.h>
namespace rmgxr::orthographic_scene {
// A source ortho camera has one authored viewing side. Native room-scale
// translation can expose the reverse of its thin furniture/mattress faces.
// Only ordinary BACK culling is relaxed; front-cull and volume passes retain
// their source semantics. The original desktop draw executes after restore.
template<class Api>class FaceScope {
 Api*api;bool changed=false;
public:
 FaceScope(Api*a,bool eligible):api(a){
  if(!eligible||!api->IsEnabled(GL_CULL_FACE))return;
  GLint mode=0;api->GetIntegerv(GL_CULL_FACE_MODE,&mode);
  if(mode!=GL_BACK)return;api->Disable(GL_CULL_FACE);changed=true;
 }
 ~FaceScope(){if(changed)api->Enable(GL_CULL_FACE);}
 FaceScope(const FaceScope&)=delete;FaceScope&operator=(const FaceScope&)=delete;
};
}
