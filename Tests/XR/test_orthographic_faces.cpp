#include "RMGXROrthographicFaces.h"
#include <cassert>
#include <iostream>
struct Api{bool enabled=true;GLint mode=GL_BACK;unsigned changes=0;GLboolean IsEnabled(GLenum){return enabled;}void GetIntegerv(GLenum,GLint*p){*p=mode;}void Disable(GLenum){enabled=false;++changes;}void Enable(GLenum){enabled=true;++changes;}};
int main(){Api a;{rmgxr::orthographic_scene::FaceScope<Api>scope(&a,true);assert(!a.enabled&&a.mode==GL_BACK);}assert(a.enabled&&a.changes==2);
 for(auto mode:{GL_FRONT,GL_FRONT_AND_BACK}){a.mode=mode;a.changes=0;{rmgxr::orthographic_scene::FaceScope<Api>scope(&a,true);assert(a.enabled);}assert(a.enabled&&!a.changes);}
 a.mode=GL_BACK;a.changes=0;{rmgxr::orthographic_scene::FaceScope<Api>scope(&a,false);assert(a.enabled);}assert(a.enabled&&!a.changes);a.enabled=false;{rmgxr::orthographic_scene::FaceScope<Api>scope(&a,true);assert(!a.enabled);}assert(!a.enabled&&!a.changes);
 std::cout<<"Orthographic faces PASS: eye-only ordinary back-face relaxation, exact source restoration, disabled/front/front-and-back guards\n";
}
