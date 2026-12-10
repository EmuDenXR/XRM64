#pragma once
#include <GL/glcorearb.h>
#include <cmath>
namespace rmgxr::screen_depth {
// Capture-only, one existing eye-depth sample. Never redraws a primitive.
// Restore all pack state, including a caller-owned PBO and skip offsets.
template<class Api>bool ReadDepth(Api*g,GLuint fbo,unsigned width,unsigned height,int x,int y,float&out){
 if(!fbo||!width||!height||width>8192||height>8192||x<0||y<0||unsigned(x)>=width||unsigned(y)>=height)return false;
 GLint read=0,pbo=0,align=0,row=0,rows=0,pixels=0;g->GetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read);g->GetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING,&pbo);g->GetIntegerv(GL_PACK_ALIGNMENT,&align);g->GetIntegerv(GL_PACK_ROW_LENGTH,&row);g->GetIntegerv(GL_PACK_SKIP_ROWS,&rows);g->GetIntegerv(GL_PACK_SKIP_PIXELS,&pixels);
 g->BindFramebuffer(GL_READ_FRAMEBUFFER,fbo);g->BindBuffer(GL_PIXEL_PACK_BUFFER,0);g->PixelStorei(GL_PACK_ALIGNMENT,1);g->PixelStorei(GL_PACK_ROW_LENGTH,0);g->PixelStorei(GL_PACK_SKIP_ROWS,0);g->PixelStorei(GL_PACK_SKIP_PIXELS,0);
 out=NAN;const bool complete=g->CheckFramebufferStatus(GL_READ_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;if(complete)g->ReadPixels(x,y,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&out);
 g->BindFramebuffer(GL_READ_FRAMEBUFFER,read);g->BindBuffer(GL_PIXEL_PACK_BUFFER,pbo);g->PixelStorei(GL_PACK_ALIGNMENT,align);g->PixelStorei(GL_PACK_ROW_LENGTH,row);g->PixelStorei(GL_PACK_SKIP_ROWS,rows);g->PixelStorei(GL_PACK_SKIP_PIXELS,pixels);
 return complete&&std::isfinite(out);
}
}
