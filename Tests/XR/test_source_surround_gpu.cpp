#include <QGuiApplication>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLExtraFunctions>
#include "RMGXRDirectEyeAPI.h"
#include "RMGXRSourceSurround.h"
#include <cassert>
#include <iostream>
#include <vector>
QOpenGLExtraFunctions*gl=nullptr;
unsigned hudSwapchainWidth=129,hudSwapchainHeight=97;GLuint directHudFbo=0,sourceFbo=0;
struct Context{GLuint defaultFramebufferObject(){return sourceFbo;}}contextObject;Context*glContext=&contextObject;
std::uint64_t directSerial=12,statsSerial=12;bool directHudReady=false,directSurroundActive=false,directSurroundFresh=false,hasProof=true;
unsigned begins=0;float proof[]{.15f,.85f,38.f/240,202.f/240};
int Stats(std::uint64_t*s,std::uint64_t*p,std::uint64_t*h){*s=statsSerial;*p=1;*h=0;return 1;}
int Query(float*b){std::copy(proof,proof+4,b);return hasProof;}
auto directGetStats=&Stats;int(*directSurroundQuery)(float*)=&Query;
bool BeginDirectFrame(RMGXRDirectEyeFrame*t){assert(t->requestHud);++begins;directHudReady=true;return true;}
void LogInfo(const std::string&){}
#include "DirectSourceSurround.inl"
int main(int argc,char**argv){
 QGuiApplication app(argc,argv);QSurfaceFormat fmt;fmt.setVersion(3,3);fmt.setProfile(QSurfaceFormat::CoreProfile);QOffscreenSurface surface;surface.setFormat(fmt);surface.create();QOpenGLContext ctx;ctx.setFormat(fmt);assert(ctx.create()&&ctx.makeCurrent(&surface));gl=ctx.extraFunctions();gl->initializeOpenGLFunctions();
 auto target=[&](int w,int h){GLuint f,t;gl->glGenFramebuffers(1,&f);gl->glGenTextures(1,&t);gl->glBindTexture(GL_TEXTURE_2D,t);gl->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);gl->glBindFramebuffer(GL_FRAMEBUFFER,f);gl->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,t,0);assert(gl->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);return f;};
 sourceFbo=target(160,128);gl->glClearColor(1,.75f,0,0);gl->glClear(GL_COLOR_BUFFER_BIT);
 const auto ring=rmgxr::source_surround::Ring(proof,129,97);gl->glEnable(GL_SCISSOR_TEST);gl->glScissor(7+ring[2][2],11+ring[0][3],ring[3][0]-ring[2][2],ring[1][1]-ring[0][3]);gl->glClearColor(1,1,1,1);gl->glClear(GL_COLOR_BUFFER_BIT);gl->glDisable(GL_SCISSOR_TEST);
 directHudFbo=target(129,97);gl->glClearColor(0,0,0,0);gl->glClear(GL_COLOR_BUFFER_BIT);
 const auto setup=[&]{gl->glBindFramebuffer(GL_READ_FRAMEBUFFER,sourceFbo);gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,sourceFbo);gl->glViewport(7,11,129,97);gl->glEnable(GL_SCISSOR_TEST);gl->glScissor(2,3,4,5);gl->glColorMask(GL_TRUE,GL_FALSE,GL_TRUE,GL_FALSE);gl->glClearColor(.2f,.3f,.4f,.5f);};setup();
 _putenv_s("RMG_XR_EXPERIMENTAL_SOURCE_SURROUND","0");assert(!CopyDirectSurround()&&begins==0);
 _putenv_s("RMG_XR_EXPERIMENTAL_SOURCE_SURROUND","1");statsSerial=11;assert(!CopyDirectSurround()&&begins==0);statsSerial=12;
 auto old=directSurroundQuery;directSurroundQuery=nullptr;assert(!CopyDirectSurround()&&begins==0);directSurroundQuery=old;
 assert(CopyDirectSurround()&&begins==1&&directSurroundFresh&&directSurroundActive);
 GLint read,write,scissor[4];GLboolean mask[4];gl->glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read);gl->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&write);assert(GLuint(read)==sourceFbo&&GLuint(write)==sourceFbo);gl->glGetIntegerv(GL_SCISSOR_BOX,scissor);assert(scissor[0]==2&&scissor[1]==3&&scissor[2]==4&&scissor[3]==5);gl->glGetBooleanv(GL_COLOR_WRITEMASK,mask);assert(mask[0]&&!mask[1]&&mask[2]&&!mask[3]&&gl->glIsEnabled(GL_SCISSOR_TEST));
 gl->glBindFramebuffer(GL_READ_FRAMEBUFFER,directHudFbo);std::vector<unsigned char>pixels(129*97*4);gl->glReadPixels(0,0,129,97,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
 for(int y=0;y<97;++y)for(int x=0;x<129;++x){auto at=(y*129+x)*4;bool inside=x>=ring[2][2]&&x<ring[3][0]&&y>=ring[0][3]&&y<ring[1][1];if(inside)assert(pixels[at+3]==0);else assert(pixels[at]>=254&&pixels[at+1]>=190&&pixels[at+1]<=192&&pixels[at+2]==0&&pixels[at+3]==255);}
 // Host BeginDirectHud clears a new waited image. Simulate that next image;
 // losing the source proof must publish transparent content, not hold old border.
 gl->glBindFramebuffer(GL_FRAMEBUFFER,directHudFbo);gl->glDisable(GL_SCISSOR_TEST);gl->glColorMask(1,1,1,1);gl->glClearColor(0,0,0,0);gl->glClear(GL_COLOR_BUFFER_BIT);setup();hasProof=false;directHudReady=false;
 assert(CopyDirectSurround()&&begins==2&&directSurroundFresh&&!directSurroundActive);
 gl->glBindFramebuffer(GL_READ_FRAMEBUFFER,directHudFbo);gl->glReadPixels(0,0,129,97,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());for(auto c:pixels)assert(c==0);assert(gl->glGetError()==GL_NO_ERROR);
 std::cout<<"Source surround GPU PASS: actual host four-strip blit, desktop alpha0 becomes opaque only in border, native interior transparent, offset viewport/state restored, no-proof exit publishes cleared HUD, opt-in/old-plugin/stale-serial guards\n";
}
