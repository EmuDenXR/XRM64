#pragma once
#include <GL/glcorearb.h>
#include "RMGXRSplitRasterBase.h"
namespace rmgxr::split_base {
// One full-eye background pass per source pair. Depth and all caller state
// remain untouched, and following original cloud/world draws keep their order.
template<class Api>void Paint(Api&g,GLuint program,GLuint vao,const std::array<GLuint,2>&eyes,unsigned width,unsigned height,
 const std::array<std::array<float,3>,2>&planes,const Pair&pair){
 GLint oldProgram=0,oldVao=0,oldTarget=0,viewport[4]{};GLboolean mask[4]{},depthMask=0;
 constexpr GLenum caps[]{GL_DEPTH_TEST,GL_BLEND,GL_CULL_FACE,GL_SCISSOR_TEST,GL_STENCIL_TEST,GL_CLIP_DISTANCE0,GL_CLIP_DISTANCE1,GL_CLIP_DISTANCE2,GL_CLIP_DISTANCE3,GL_CLIP_DISTANCE4,GL_CLIP_DISTANCE5,GL_CLIP_DISTANCE6,GL_CLIP_DISTANCE7};
 bool enabled[std::size(caps)]{};
 g.GetIntegerv(GL_CURRENT_PROGRAM,&oldProgram);g.GetIntegerv(GL_VERTEX_ARRAY_BINDING,&oldVao);g.GetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&oldTarget);g.GetIntegerv(GL_VIEWPORT,viewport);
 g.GetBooleanv(GL_COLOR_WRITEMASK,mask);g.GetBooleanv(GL_DEPTH_WRITEMASK,&depthMask);
 for(unsigned i=0;i<std::size(caps);++i){enabled[i]=g.IsEnabled(caps[i]);g.Disable(caps[i]);}
 g.ColorMaski(0,1,1,1,1);g.DepthMask(GL_FALSE);g.UseProgram(program);g.BindVertexArray(vao);g.Viewport(0,0,width,height);
 g.Uniform4fv(g.GetUniformLocation(program,"upperColour"),1,pair.top.data());g.Uniform4fv(g.GetUniformLocation(program,"lowerColour"),1,pair.bottom.data());const auto boundary=g.GetUniformLocation(program,"boundary");
 for(unsigned eye=0;eye<2;++eye){g.BindFramebuffer(GL_DRAW_FRAMEBUFFER,eyes[eye]);g.Uniform3fv(boundary,1,planes[eye].data());g.DrawArrays(GL_TRIANGLES,0,3);}
 g.UseProgram(oldProgram);g.BindVertexArray(oldVao);g.BindFramebuffer(GL_DRAW_FRAMEBUFFER,oldTarget);g.Viewport(viewport[0],viewport[1],viewport[2],viewport[3]);g.ColorMaski(0,mask[0],mask[1],mask[2],mask[3]);g.DepthMask(depthMask);
 for(unsigned i=0;i<std::size(caps);++i)if(enabled[i])g.Enable(caps[i]);else g.Disable(caps[i]);
}
}
