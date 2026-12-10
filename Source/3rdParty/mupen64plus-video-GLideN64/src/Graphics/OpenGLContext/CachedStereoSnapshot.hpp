#pragma once
#include "CachedColorDepthGpu.hpp"
#include <cstdint>
namespace rmgxr::cached_color_depth {
template<class Api>class Snapshot {
 unsigned width=0,height=0;GLenum format=0,colorFormat=0;
 std::array<GLuint,2>fbos{};
public:
 std::array<GLuint,2>color{},depth{};bool valid=false;
 void Destroy(Api*g){for(auto t:color)if(t)g->DeleteTextures(1,&t);for(auto t:depth)if(t)g->DeleteTextures(1,&t);for(auto f:fbos)if(f)g->DeleteFramebuffers(1,&f);color={};depth={};fbos={};width=height=0;format=colorFormat=0;valid=false;}
 bool Capture(Api*g,const std::array<GLuint,2>&source,unsigned w,unsigned h){
  valid=false;if(!source[0]||!source[1]||!w||!h||std::uint64_t(w)*h>16U*1024U*1024U)return false;
  typename Gpu<Api>::State state(g);GLint readFbo=0,unpack=0;g->GetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&readFbo);g->GetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING,&unpack);
  struct Restore{Api*g;GLint read,unpack;~Restore(){g->BindFramebuffer(GL_READ_FRAMEBUFFER,read);g->BindBuffer(GL_PIXEL_UNPACK_BUFFER,unpack);}}restore{g,readFbo,unpack};
  g->BindFramebuffer(GL_READ_FRAMEBUFFER,source[0]);GLint bits=0,stencil=0,component=0,encoding=0;
  g->GetFramebufferAttachmentParameteriv(GL_READ_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_FRAMEBUFFER_ATTACHMENT_DEPTH_SIZE,&bits);g->GetFramebufferAttachmentParameteriv(GL_READ_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_FRAMEBUFFER_ATTACHMENT_STENCIL_SIZE,&stencil);g->GetFramebufferAttachmentParameteriv(GL_READ_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_FRAMEBUFFER_ATTACHMENT_COMPONENT_TYPE,&component);g->GetFramebufferAttachmentParameteriv(GL_READ_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_FRAMEBUFFER_ATTACHMENT_COLOR_ENCODING,&encoding);
  g->BindFramebuffer(GL_READ_FRAMEBUFFER,source[1]);GLint otherBits=0,otherStencil=0,otherComponent=0;
  g->GetFramebufferAttachmentParameteriv(GL_READ_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_FRAMEBUFFER_ATTACHMENT_DEPTH_SIZE,&otherBits);g->GetFramebufferAttachmentParameteriv(GL_READ_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_FRAMEBUFFER_ATTACHMENT_STENCIL_SIZE,&otherStencil);g->GetFramebufferAttachmentParameteriv(GL_READ_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_FRAMEBUFFER_ATTACHMENT_COMPONENT_TYPE,&otherComponent);
  if(bits!=otherBits||stencil!=otherStencil||component!=otherComponent)return false;
  const GLenum storage=bits==24?(stencil==8?GL_DEPTH24_STENCIL8:stencil==0?GL_DEPTH_COMPONENT24:0):bits==32&&stencil==0&&component==GL_FLOAT?GL_DEPTH_COMPONENT32F:0;
  const GLenum colorStorage=GL_RGBA8; // Copy final eye bytes without a second sRGB decode/encode.
  if(!storage)return false;
  if(w!=width||h!=height||storage!=format||colorStorage!=colorFormat){
   Destroy(g);width=w;height=h;format=storage;colorFormat=colorStorage;g->GenTextures(2,color.data());g->GenTextures(2,depth.data());g->GenFramebuffers(2,fbos.data());g->BindBuffer(GL_PIXEL_UNPACK_BUFFER,0);g->ActiveTexture(GL_TEXTURE0);
   for(unsigned eye=0;eye<2;++eye){
    g->BindTexture(GL_TEXTURE_2D,color[eye]);g->TexImage2D(GL_TEXTURE_2D,0,colorFormat,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);g->TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);g->TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);g->TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);g->TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    g->BindTexture(GL_TEXTURE_2D,depth[eye]);g->TexImage2D(GL_TEXTURE_2D,0,format,w,h,0,stencil?GL_DEPTH_STENCIL:GL_DEPTH_COMPONENT,stencil?GL_UNSIGNED_INT_24_8:format==GL_DEPTH_COMPONENT32F?GL_FLOAT:GL_UNSIGNED_INT,nullptr);g->TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);g->TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);g->TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_MODE,GL_NONE);
    g->BindFramebuffer(GL_DRAW_FRAMEBUFFER,fbos[eye]);g->FramebufferTexture2D(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,color[eye],0);g->FramebufferTexture2D(GL_DRAW_FRAMEBUFFER,stencil?GL_DEPTH_STENCIL_ATTACHMENT:GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,depth[eye],0);if(g->CheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE){Destroy(g);return false;}
   }
  }
  for(unsigned eye=0;eye<2;++eye){g->BindFramebuffer(GL_READ_FRAMEBUFFER,source[eye]);g->BindFramebuffer(GL_DRAW_FRAMEBUFFER,fbos[eye]);g->BlitFramebuffer(0,0,w,h,0,0,w,h,GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT,GL_NEAREST);}
  valid=true;return true;
 }
};
}
