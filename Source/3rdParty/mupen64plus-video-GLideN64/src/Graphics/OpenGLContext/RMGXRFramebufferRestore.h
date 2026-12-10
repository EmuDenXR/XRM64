#pragma once
#include <GL/glcorearb.h>
namespace rmgxr::framebuffer_restore {
// Binding GL_FRAMEBUFFER sets both bindings. Never collapse distinct read/draw
// targets, and never infer either target from the other or from a previous draw.
template<class Api>inline bool Pair(Api&api,GLuint read,GLuint draw){
 if(read==draw){api.Bind(GL_FRAMEBUFFER,read);return true;}
 api.Bind(GL_READ_FRAMEBUFFER,read);api.Bind(GL_DRAW_FRAMEBUFFER,draw);return false;
}
}
