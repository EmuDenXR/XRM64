#include <QGuiApplication>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLExtraFunctions>
#include <QImage>
#include <QPainter>
#include <QFont>
#define XR_USE_GRAPHICS_API_OPENGL
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>
#include "../../Source/RMG/XR/QuestResize.hpp"
#include <cassert>
#include <vector>
#include <iostream>
QOpenGLExtraFunctions*gpu;GLuint images[2]{};int ownership=0,acquires=0,releases=0,destroys=0;bool failWait=false;
XRAPI_ATTR XrResult XRAPI_CALL xrCreateSwapchain(XrSession,const XrSwapchainCreateInfo*i,XrSwapchain*out){assert(i->width==768&&i->height==192&&i->arraySize==1);GLint old,pbo,row,rows,pixels;gpu->glGetIntegerv(GL_TEXTURE_BINDING_2D,&old);gpu->glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING,&pbo);gpu->glGetIntegerv(GL_UNPACK_ROW_LENGTH,&row);gpu->glGetIntegerv(GL_UNPACK_SKIP_ROWS,&rows);gpu->glGetIntegerv(GL_UNPACK_SKIP_PIXELS,&pixels);gpu->glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);gpu->glPixelStorei(GL_UNPACK_ROW_LENGTH,0);gpu->glPixelStorei(GL_UNPACK_SKIP_ROWS,0);gpu->glPixelStorei(GL_UNPACK_SKIP_PIXELS,0);gpu->glGenTextures(2,images);for(auto t:images){gpu->glBindTexture(GL_TEXTURE_2D,t);gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,768,192,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);}gpu->glBindTexture(GL_TEXTURE_2D,old);gpu->glBindBuffer(GL_PIXEL_UNPACK_BUFFER,pbo);gpu->glPixelStorei(GL_UNPACK_ROW_LENGTH,row);gpu->glPixelStorei(GL_UNPACK_SKIP_ROWS,rows);gpu->glPixelStorei(GL_UNPACK_SKIP_PIXELS,pixels);*out=(XrSwapchain)1;return XR_SUCCESS;}
XRAPI_ATTR XrResult XRAPI_CALL xrEnumerateSwapchainImages(XrSwapchain,uint32_t cap,uint32_t*n,XrSwapchainImageBaseHeader*out){*n=2;if(cap){auto*a=reinterpret_cast<XrSwapchainImageOpenGLKHR*>(out);for(unsigned i=0;i<2;++i){assert(a[i].type==XR_TYPE_SWAPCHAIN_IMAGE_OPENGL_KHR);a[i].image=images[i];}}return XR_SUCCESS;}
XRAPI_ATTR XrResult XRAPI_CALL xrAcquireSwapchainImage(XrSwapchain,const XrSwapchainImageAcquireInfo*,uint32_t*out){assert(ownership==0);ownership=1;*out=0;++acquires;return XR_SUCCESS;}
XRAPI_ATTR XrResult XRAPI_CALL xrWaitSwapchainImage(XrSwapchain,const XrSwapchainImageWaitInfo*){assert(ownership==1);if(failWait)return XR_TIMEOUT_EXPIRED;ownership=2;return XR_SUCCESS;}
XRAPI_ATTR XrResult XRAPI_CALL xrReleaseSwapchainImage(XrSwapchain,const XrSwapchainImageReleaseInfo*){assert(ownership==2);ownership=0;++releases;return XR_SUCCESS;}
struct PanelFixture{
 unsigned directMrMode=0;
 XR::quest::Resize questResize;bool resizePanelFailed=false,questHandsTracked=true;unsigned resizeMaxLayers=4;int64_t resizeFormat=GL_RGBA8;
 XrSession session=(XrSession)2;XrSpace viewSpace=(XrSpace)3;XrSessionState sessionState=XR_SESSION_STATE_FOCUSED;
 XrSwapchain resizeSwapchain=XR_NULL_HANDLE;std::vector<XrSwapchainImageOpenGLKHR>resizeImages;QOpenGLExtraFunctions*gl=gpu;
 struct{bool editing=false;void SetEditing(bool b){editing=b;}}questActions;
 void LogWarning(const char*){}
 struct Atomic{float n=1;float load()const{return n;}}g_liveWorldScale{1},g_liveHudWidth{2},g_liveBackgroundWidth{20},g_liveWorldDepth{0},g_liveWorldX{0},g_liveWorldY{0},g_liveHudOffsetX{0},g_liveHudOffsetY{.15f},g_liveHudDistance{2.5f};
#include "../../Source/RMG/XR/QuestResizePanel.inl"
 void Enter(){XR::quest::ResizeInput i;i.focused=true;i.time=1000000000;XR::quest::ResizeSizes sizes;questResize.Step(i,sizes);i.leftClick=i.rightClick=true;for(unsigned j=0;j<40;++j){i.time+=20000000;questResize.Step(i,sizes);}assert(questResize.Target()==4);}
};
int main(int argc,char**argv){QGuiApplication app(argc,argv);QSurfaceFormat fmt;fmt.setVersion(3,3);fmt.setProfile(QSurfaceFormat::CoreProfile);QOffscreenSurface surface;surface.setFormat(fmt);surface.create();QOpenGLContext ctx;ctx.setFormat(fmt);assert(ctx.create()&&ctx.makeCurrent(&surface));gpu=ctx.extraFunctions();gpu->initializeOpenGLFunctions();
 PanelFixture f;XrCompositionLayerQuad quad{XR_TYPE_COMPOSITION_LAYER_QUAD};assert(!f.PrepareQuestResizePanel(quad)&&acquires==0);f.Enter();
 GLuint sentinel,pbo;gpu->glGenTextures(1,&sentinel);gpu->glActiveTexture(GL_TEXTURE0);gpu->glBindTexture(GL_TEXTURE_2D,sentinel);gpu->glActiveTexture(GL_TEXTURE3);gpu->glGenBuffers(1,&pbo);gpu->glBindBuffer(GL_PIXEL_UNPACK_BUFFER,pbo);gpu->glPixelStorei(GL_UNPACK_ROW_LENGTH,17);gpu->glPixelStorei(GL_UNPACK_SKIP_ROWS,3);gpu->glPixelStorei(GL_UNPACK_SKIP_PIXELS,2);
 assert(f.PrepareQuestResizePanel(quad,2));assert(acquires==1&&releases==1&&ownership==0&&quad.space==f.viewSpace&&quad.eyeVisibility==XR_EYE_VISIBILITY_BOTH&&quad.pose.position.z==-1.4f);
 GLint value=0;gpu->glGetIntegerv(GL_ACTIVE_TEXTURE,&value);assert(value==GL_TEXTURE3);gpu->glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING,&value);assert(value==GLint(pbo));gpu->glGetIntegerv(GL_UNPACK_ROW_LENGTH,&value);assert(value==17);gpu->glGetIntegerv(GL_UNPACK_SKIP_ROWS,&value);assert(value==3);gpu->glGetIntegerv(GL_UNPACK_SKIP_PIXELS,&value);assert(value==2);gpu->glActiveTexture(GL_TEXTURE0);gpu->glGetIntegerv(GL_TEXTURE_BINDING_2D,&value);assert(value==GLint(sentinel));
 gpu->glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);gpu->glPixelStorei(GL_UNPACK_ROW_LENGTH,0);gpu->glPixelStorei(GL_UNPACK_SKIP_ROWS,0);gpu->glPixelStorei(GL_UNPACK_SKIP_PIXELS,0);
 GLuint fb;gpu->glGenFramebuffers(1,&fb);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fb);gpu->glFramebufferTexture2D(GL_READ_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,images[0],0);assert(gpu->glCheckFramebufferStatus(GL_READ_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
 QImage panel(768,192,QImage::Format_RGBA8888_Premultiplied);gpu->glReadPixels(0,0,768,192,GL_RGBA,GL_UNSIGNED_BYTE,panel.bits());panel=panel.flipped(Qt::Vertical);assert(panel.pixelColor(0,0).alpha()==0&&panel.pixelColor(384,20).alpha()>200);panel.save("Tests/XR/results/quest-sizing-panel.png");
 assert(f.PrepareQuestResizePanel(quad,2)&&acquires==2&&releases==2);f.sessionState=XR_SESSION_STATE_VISIBLE;assert(!f.PrepareQuestResizePanel(quad)&&acquires==2);f.sessionState=XR_SESSION_STATE_FOCUSED;
 failWait=true;assert(!f.PrepareQuestResizePanel(quad)&&f.resizePanelFailed&&f.questResize.Target()==0&&releases==2);assert(!f.PrepareQuestResizePanel(quad)&&acquires==3);
 ownership=0;failWait=false;PanelFixture capped;capped.Enter();capped.resizeMaxLayers=2;assert(!capped.PrepareQuestResizePanel(quad,2)&&capped.questResize.Target()==0);
 PanelFixture mr;mr.directMrMode=1;mr.Enter();assert(mr.PrepareQuestResizePanel(quad,2));
 gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fb);
 gpu->glFramebufferTexture2D(GL_READ_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,images[0],0);
 gpu->glReadPixels(0,0,768,192,GL_RGBA,GL_UNSIGNED_BYTE,panel.bits());
 for(int y=0;y<panel.height();++y)for(int x=0;x<panel.width();++x){
  int a=panel.pixelColor(x,y).alpha();assert(a==0||a==255);
 }
 assert(gpu->glGetError()==GL_NO_ERROR);std::cout<<"Quest sizing panel GPU PASS: actual production painter/upload, transparent premultiplied panel, head-space quad, acquire/wait/write/release per frame, GL unpack/texture state restored, focus/off/layer-limit/failed-wait guards; screenshot saved. Mock XR runtime.\n";
}
