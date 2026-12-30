// Exercise the opt-in row and warning painter. test_quest_resize covers
// shipping navigation and the absence of this row with stale profiles.
#define XRM64_DEV_INTERPOLATION 1
#include <QGuiApplication>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLExtraFunctions>
#include <QImage>
#include <QDir>
#include <QPainter>
#include <QFont>
#define XR_USE_GRAPHICS_API_OPENGL
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>
#include "../../Source/RMG/XR/QuestResize.hpp"
#include "../../Source/RMG/XR/FrameMeter.hpp"
#include "../../Source/RMG/XR/QuestQuickSettings.hpp"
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
 XR::quest::ResizeSizes directSizing;
 unsigned directPaperMarioTabletop=5;bool directStereoWindow=false,directPaperMarioSupported=true;
 struct {bool active=true;}paperBattle;
 XR::quest::QuickMenu quickMenu;
 void CancelQuickSettings(){quickMenu.Cancel();}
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
 assert(QDir().mkpath("Tests/XR/results"));
 QImage panel(768,192,QImage::Format_RGBA8888_Premultiplied);gpu->glReadPixels(0,0,768,192,GL_RGBA,GL_UNSIGNED_BYTE,panel.bits());panel=panel.flipped(Qt::Vertical);assert(panel.pixelColor(0,0).alpha()==0&&panel.pixelColor(384,20).alpha()>200);assert(panel.save("Tests/XR/results/quest-sizing-panel.png"));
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
 using M=XR::quest::QuickMenu;
 using E=M::Event;
 XR::quest::Controls c;c.active=true;
 XR::quest::QuickSettings initial{1,true,5,false,2.f,1,1};
 initial.performance={3,-1,1,0,0};
 mr.frameMeter.display={30,30,90,60,60,33,0,0};
 auto& menu=mr.quickMenu;
 const auto press=[&]{return menu.Step(c,true,initial,mr.directSizing,mr.paperBattle.active);};
 const auto release=[&]{c={};c.active=true;assert(press()==E::None);};
 const auto open=[&](bool battle){
  mr.paperBattle.active=battle;
  release();c.r=1;assert(press()==E::Open);release();
  assert(menu.Active()&&menu.Page()==M::MR&&menu.Battle()==battle);
 };
 const auto capture=[&]{
  const int oldAcquires=acquires,oldReleases=releases;
  assert(mr.PrepareQuestResizePanel(quad,2));
  assert(acquires==oldAcquires+1&&releases==oldReleases+1&&ownership==0);
  gpu->glReadPixels(0,0,768,192,GL_RGBA,GL_UNSIGNED_BYTE,panel.bits());
  const auto image=panel.flipped(Qt::Vertical);
  assert(image.pixelColor(0,0).alpha()==0&&image.pixelColor(384,20).alpha()==255);
  return image;
 };
 const auto save=[](const QImage& image,const QString& name){
  const auto path=QStringLiteral("Tests/XR/results/quest-")+name+QStringLiteral(".png");
  assert(image.save(path));
 };
 const QColor accent(102,237,217);
 const QRect saveArea(445,114,311,38);
 const int tabX[]={76,183,262,330,422,547};
 const char* tabs[]={"mr","display","world","hud","background","performance"};
 const int rows[]={2,2,5,5,10,5};
 static_assert(std::size(tabs)==M::TabCount&&std::size(rows)==M::TabCount);
 open(false);
 int visited=0;
 for(int tab=0;tab<M::TabCount;++tab){
  assert(menu.Page()==tab&&menu.Rows()==rows[tab]);
  const auto name=QStringLiteral("quick-")+QString::fromLatin1(tabs[tab]);
  for(int row=0;row<=rows[tab];++row){
   assert(menu.Index()==row);
   const auto image=capture();
   for(int j=0;j<M::TabCount;++j)assert((image.pixelColor(tabX[j],33)==accent)==(j==tab));
   if(row==rows[tab]){
    assert(menu.Selected()==M::SaveGame&&image.pixelColor(451,133)==accent);
    save(image,name+"-save");
    break;
   }
   assert(menu.Selected()==visited);++visited;
   // The list scrolls in a four-row viewport while the Save button stays fixed.
   const int first=std::clamp(row-2,0,std::max(0,rows[tab]-4));
   for(int j=0;j<std::min(rows[tab],4);++j)
    assert((image.pixelColor(16,55+28*j)==accent)==(j==row-first));
   if(rows[tab]>4)assert(image.pixelColor(431,44+first*109/rows[tab])==accent);
   if(row==0)save(image,name);
   if(menu.Selected()==M::GameRate)save(image,"quick-game-rate");
   if(menu.Selected()==M::Interpolation){
    const auto checkWarning=[](const QImage& view){
     // Both lines of the warning must be visible before and after enabling.
     for(int top:{62,86}){
      int amber=0;
      for(int y=top;y<top+23;++y)for(int x=451;x<758;++x){
       const auto p=view.pixelColor(x,y);
       if(p.red()>210 && p.green()>150 && p.blue()<145)++amber;
      }
      assert(amber>30);
     }
    };
    assert(menu.Preview().performance.interpolation==0);
    checkWarning(image);save(image,"quick-interpolation-off");
    c.lx=1;assert(press()==E::Preview);release();
    assert(menu.Preview().performance.interpolation==60);
    const auto enabled=capture();
    checkWarning(enabled);save(enabled,"quick-interpolation-on");
    c.lx=-1;assert(press()==E::Preview);release();
    assert(menu.Preview().performance.interpolation==0 && menu.Preview().performance.game==-1);
   }
   if(menu.Selected()==M::Scenes){
    assert(menu.Preview().performance.scenes==0);
    c.lx=1;assert(press()==E::Preview);release();
    assert(menu.Preview().performance.scenes==1);
    const auto changed=capture();
    const QRect valueArea(171,42+28*(row-first),245,27);
    assert(image.copy(valueArea)!=changed.copy(valueArea));
    save(changed,"quick-banjo-scenes");
   }
   if(menu.Selected()==M::Camera)save(image,"quick-panel");
   if(menu.Selected()==M::ResetBackdrop)save(image,"quick-reset");
   if(menu.Selected()==M::Parallax||menu.Selected()==M::Backdrop){
    c.lx=1;assert(press()==E::Preview);release();
    const auto changed=capture();
    const QRect valueArea(171,42+28*(row-first),245,27);
    assert(image.copy(valueArea)!=changed.copy(valueArea));
    save(changed,menu.Selected()==M::Parallax?"quick-parallax":"quick-sky");
   }
   c.ly=-1;assert(press()==E::None);release();
  }
  c.cUp=true;assert(press()==E::None);release();
 }
 assert(visited==M::SaveGame&&menu.Page()==M::MR);
 c.ly=1;assert(press()==E::None);release();
 const auto field=capture();save(field,"save-panel");
 c.a=true;assert(press()==E::Save);
 const auto pending=capture();save(pending,"save-pending");
 assert(field.copy(saveArea)!=pending.copy(saveArea));
 menu.FinishSave(false);
 const auto failed=capture();save(failed,"save-failed");
 assert(failed.pixelColor(451,133)==QColor(255,158,146));
 assert(press()==E::None);release();c.a=true;assert(press()==E::Save);
 menu.FinishSave(true);release();
 const auto saved=capture();save(saved,"save-field");
 assert(saved.pixelColor(451,133)==accent&&saved.copy(saveArea)!=field.copy(saveArea));
 c.b=true;assert(press()==E::Cancel);
 open(true);c.ly=1;assert(press()==E::None);release();
 const auto battle=capture();save(battle,"save-battle-panel");
 assert(battle.copy(saveArea)!=field.copy(saveArea));
 c.a=true;assert(press()==E::Save);menu.FinishSave(true);release();
 const auto savedBattle=capture();save(savedBattle,"save-battle");
 assert(savedBattle.copy(saveArea)!=saved.copy(saveArea));
 bool reuse=false;
 assert(!mr.PreparePerformancePanel(quad,2,3,true,reuse)); // Editor wins.
 mr.quickMenu.Cancel();mr.questResize.Reset();
 mr.frameMeter.display={30,30,90,60,60,33,0,0};
 assert(!mr.PreparePerformancePanel(quad,2,0,true,reuse));
 assert(!mr.PreparePerformancePanel(quad,mr.resizeMaxLayers,1,true,reuse));
 for(int level=1;level<=3;++level){
  const int before=acquires;
  assert(mr.PreparePerformancePanel(quad,2,level,true,reuse)&&!reuse);
  assert(quad.pose.position.y>0 && quad.space==mr.viewSpace);
  assert(mr.PreparePerformancePanel(quad,2,level,false,reuse)&&reuse);
  assert(acquires==before+1 && ownership==0);
  gpu->glReadPixels(0,0,768,192,GL_RGBA,GL_UNSIGNED_BYTE,panel.bits());
  save(panel.flipped(Qt::Vertical),"performance-"+QString::number(level));
 }
 mr.Enter();assert(mr.PrepareQuestResizePanel(quad,2)&&mr.uploadedLevel==0);
 assert(!mr.PrepareQuestResizePanel(quad,mr.resizeMaxLayers)&&!mr.quickMenu.Active()&&!mr.questResize.Target());
 assert(gpu->glGetError()==GL_NO_ERROR);std::cout<<"Quest sizing panel GPU PASS: actual production painter/upload, transparent premultiplied panel, head-space quad, acquire/wait/write/release per frame, GL unpack/texture state restored, focus/off/layer-limit/failed-wait guards, all tabs, sky, parallax and Save feedback. Mock XR runtime.\n";
}
