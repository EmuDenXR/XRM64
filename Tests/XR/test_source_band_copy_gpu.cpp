#include <QGuiApplication>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLExtraFunctions>
#include <array>
#include <vector>
#include <cmath>
#include <cassert>
#include <iostream>
struct {struct {unsigned address=42;}colorImage;}gDP;
struct Image{float m_scale=1;unsigned m_height=48;}image;
struct Images{const Image*findBuffer(unsigned a){return a==42?&image:nullptr;}};
Images&frameBufferList(){static Images list;return list;}
QOpenGLExtraFunctions*gpu;
#define glGetIntegerv gpu->glGetIntegerv
#define glBindFramebuffer gpu->glBindFramebuffer
#define glReadBuffer gpu->glReadBuffer
#define glBlitFramebuffer gpu->glBlitFramebuffer
#include "NativeSourceBandCopy.inl"
#undef glGetIntegerv
#undef glBindFramebuffer
#undef glReadBuffer
#undef glBlitFramebuffer
int main(int argc,char**argv){QGuiApplication app(argc,argv);QSurfaceFormat fmt;fmt.setVersion(3,3);fmt.setProfile(QSurfaceFormat::CoreProfile);QOffscreenSurface surface;surface.setFormat(fmt);surface.create();QOpenGLContext ctx;ctx.setFormat(fmt);assert(ctx.create()&&ctx.makeCurrent(&surface));gpu=ctx.extraFunctions();gpu->initializeOpenGLFunctions();
 GLuint f[3],t[3];gpu->glGenFramebuffers(3,f);gpu->glGenTextures(3,t);std::vector<unsigned char>data(64*48*4);for(unsigned y=0;y<48;++y)for(unsigned x=0;x<64;++x){auto i=4*(y*64+x);data[i]=y*4;data[i+1]=x*4;data[i+3]=255;}
 for(unsigned i=0;i<3;++i){gpu->glBindFramebuffer(GL_FRAMEBUFFER,f[i]);gpu->glBindTexture(GL_TEXTURE_2D,t[i]);gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,64,i?64:48,0,GL_RGBA,GL_UNSIGNED_BYTE,i?nullptr:data.data());gpu->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,t[i],0);assert(gpu->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);}
 for(bool flip:{false,true}){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,f[2]);gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,f[0]);assert(SourceBandCopy(f[1],64,{8,8,56,24},flip));GLint read=0,draw=0;gpu->glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read);gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&draw);assert(GLuint(read)==f[2]&&GLuint(draw)==f[0]);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,f[1]);std::array<unsigned char,4>bottom{},top{};gpu->glReadPixels(32,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,bottom.data());gpu->glReadPixels(32,63,1,1,GL_RGBA,GL_UNSIGNED_BYTE,top.data());assert(std::abs(int(bottom[0])-(flip?158:94))<4);assert(std::abs(int(top[0])-(flip?94:158))<4);}
 assert(gpu->glGetError()==GL_NO_ERROR);std::cout<<"Source band copy GPU PASS: original top-down crop, sky and menu orientations, independent read/draw bindings restored\n";
}
