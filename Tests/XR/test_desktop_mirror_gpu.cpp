#include "DesktopEyeMirror.hpp"
#include "MixedRealityKeyEdges.hpp"
#include "StartupCardBackdrop.hpp"
#include <QGuiApplication>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <cassert>
#include <iostream>
int main(int argc,char**argv){
 QGuiApplication app(argc,argv);QSurfaceFormat format;format.setVersion(3,3);format.setProfile(QSurfaceFormat::CoreProfile);
 QOffscreenSurface surface;surface.setFormat(format);surface.create();QOpenGLContext context;context.setFormat(format);assert(context.create()&&context.makeCurrent(&surface));auto*g=context.extraFunctions();g->initializeOpenGLFunctions();
 struct Target{GLuint fbo,texture;};
 auto make=[&](int w,int h){Target t{};g->glGenFramebuffers(1,&t.fbo);g->glGenTextures(1,&t.texture);g->glBindTexture(GL_TEXTURE_2D,t.texture);g->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);g->glBindFramebuffer(GL_FRAMEBUFFER,t.fbo);g->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,t.texture,0);assert(g->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);return t;};
 const auto left=make(64,64),right=make(64,64),hud=make(64,64),output=make(256,128);
 auto clear=[&](Target t,float r,float b,float a=1){g->glBindFramebuffer(GL_FRAMEBUFFER,t.fbo);g->glDisable(GL_SCISSOR_TEST);g->glColorMask(1,1,1,1);g->glClearColor(r,0,b,a);g->glClear(GL_COLOR_BUFFER_BIT);};
 clear(left,1,0);clear(right,0,1);clear(hud,0,0,0);g->glEnable(GL_SCISSOR_TEST);g->glScissor(16,16,32,32);g->glClearColor(0,1,0,1);g->glClear(GL_COLOR_BUFFER_BIT);
 rmgxr::mirror::DesktopEyes mirror;for(auto&m:mirror.hudClip){m[0]=m[5]=.5f;m[10]=m[15]=1;}
 g->glBindFramebuffer(GL_FRAMEBUFFER,output.fbo);g->glViewport(7,9,120,90);g->glScissor(3,4,33,44);g->glEnable(GL_SCISSOR_TEST);g->glEnable(GL_DEPTH_TEST);g->glEnable(GL_BLEND);g->glColorMask(1,0,1,0);g->glActiveTexture(GL_TEXTURE3);
 auto restored=[&]{GLint active=0,fbo=0,v[4]{};GLboolean mask[4]{};g->glGetIntegerv(GL_ACTIVE_TEXTURE,&active);g->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&fbo);g->glGetIntegerv(GL_VIEWPORT,v);g->glGetBooleanv(GL_COLOR_WRITEMASK,mask);assert(active==GL_TEXTURE3&&fbo==GLint(output.fbo)&&v[0]==7&&v[1]==9&&v[2]==120&&v[3]==90);assert(mask[0]&&!mask[1]&&mask[2]&&!mask[3]&&g->glIsEnabled(GL_SCISSOR_TEST)&&g->glIsEnabled(GL_DEPTH_TEST)&&g->glIsEnabled(GL_BLEND));};
 assert(mirror.Capture(g,true,{left.fbo,right.fbo},64,64,true,hud.fbo,64,64,false,256));restored();
 // Simulate runtime release/reuse: subsequent mirror must use owned copies.
 clear(left,1,1);clear(right,1,1);clear(hud,1,1);
 auto pixel=[&](int x,int y,int r,int green,int b){g->glBindFramebuffer(GL_READ_FRAMEBUFFER,output.fbo);unsigned char v[4]{};g->glReadPixels(x,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,v);assert(std::abs(int(v[0])-r)<3&&std::abs(int(v[1])-green)<3&&std::abs(int(v[2])-b)<3);};
 auto resetState=[&]{g->glBindFramebuffer(GL_FRAMEBUFFER,output.fbo);g->glViewport(7,9,120,90);g->glScissor(3,4,33,44);g->glEnable(GL_SCISSOR_TEST);g->glEnable(GL_DEPTH_TEST);g->glEnable(GL_BLEND);g->glColorMask(1,0,1,0);g->glActiveTexture(GL_TEXTURE3);};
 resetState();assert(mirror.Present(g,3,output.fbo,{0,0,256,128}));restored();pixel(8,64,255,0,0);pixel(136,64,0,0,255);pixel(64,64,0,255,0);pixel(192,64,0,255,0);
 resetState();assert(mirror.Present(g,1,output.fbo,{0,0,256,128}));restored();pixel(68,64,255,0,0);pixel(128,64,0,255,0);pixel(1,64,0,0,0);
 resetState();assert(mirror.Present(g,2,output.fbo,{0,0,256,128}));restored();pixel(68,64,0,0,255);pixel(128,64,0,255,0);
 // Request a single-eye mirror with an incomplete, unused source. Even
 // after an SBS capture the unused eye must not be read or kept as current.
 const auto bad=make(64,64);
 g->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,0,0);
 assert(g->glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE);
 clear(left,1,0);clear(right,0,1);
 resetState();assert(mirror.Capture(g,true,{left.fbo,bad.fbo},64,64,false,0,0,0,false,256,false,{},1));restored();
 assert(!g->glGetError());
 assert(mirror.Present(g,3,output.fbo,{0,0,256,128}));restored();pixel(1,64,0,0,0);pixel(68,64,255,0,0);pixel(180,64,255,0,0);
 resetState();assert(mirror.Capture(g,true,{bad.fbo,right.fbo},64,64,false,0,0,0,false,256,false,{},2));restored();
 assert(!g->glGetError());
 assert(mirror.Present(g,2,output.fbo,{0,0,256,128}));restored();pixel(68,64,0,0,255);
 g->glDeleteFramebuffers(1,&bad.fbo);g->glDeleteTextures(1,&bad.texture);
 // Resume full SBS and restore the HUD for the held-frame tests below.
 clear(hud,0,0,0);g->glEnable(GL_SCISSOR_TEST);g->glScissor(16,16,32,32);g->glClearColor(0,1,0,1);g->glClear(GL_COLOR_BUFFER_BIT);
 resetState();assert(mirror.Capture(g,true,{left.fbo,right.fbo},64,64,true,hud.fbo,64,64,false,256));restored();
 assert(mirror.Present(g,3,output.fbo,{0,0,256,128}));restored();pixel(8,64,255,0,0);pixel(136,64,0,0,255);pixel(64,64,0,255,0);pixel(192,64,0,255,0);
 // The original flat renderer dirties the PC backbuffer on every VI,
 // including VIs where no fresh headset image is submitted. Reusing the
 // completed snapshot must cover it consistently without recapturing.
 for(int i=0;i<30;++i){clear(output,1,1);resetState();assert(mirror.Present(g,1,output.fbo,{0,0,256,128}));restored();pixel(68,64,255,0,0);pixel(128,64,0,255,0);pixel(1,64,0,0,0);}
 assert(!mirror.Present(g,0,output.fbo,{0,0,256,128}));mirror.Invalidate();assert(!mirror.Present(g,3,output.fbo,{0,0,256,128}));
 clear(hud,1,0,0); // Opaque menu layer ignores desktop alpha, like OpenXR.
 assert(mirror.Capture(g,false,{0,0},64,64,true,hud.fbo,64,64,true,256));
 assert(mirror.Present(g,3,output.fbo,{0,0,256,128}));pixel(64,64,255,0,0);pixel(192,64,255,0,0);pixel(8,64,0,0,0);
 // Startup: preserve the authored background outside the opaque logo quad.
 clear(hud,34/255.f,170/255.f);
 g->glEnable(GL_SCISSOR_TEST);g->glScissor(0,0,64,12);
 g->glClearColor(0,0,0,1);g->glClear(GL_COLOR_BUFFER_BIT); // lower curtain border
 g->glScissor(16,16,32,32);
 g->glClearColor(1,1,1,1);g->glClear(GL_COLOR_BUFFER_BIT);
 resetState();
 g->glBindFramebuffer(GL_READ_FRAMEBUFFER,hud.fbo);
 g->glEnable(GL_FRAMEBUFFER_SRGB);
 rmgxr::startup_card::BlitCorner(*g,hud.fbo,64,64,{left.fbo,right.fbo},64,64);
 restored();
 GLint read=0;g->glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read);
 assert(read==GLint(hud.fbo)&&g->glIsEnabled(GL_FRAMEBUFFER_SRGB));
 g->glDisable(GL_FRAMEBUFFER_SRGB);
 for(auto eye:{left,right}){
  g->glBindFramebuffer(GL_READ_FRAMEBUFFER,eye.fbo);
  std::array<unsigned char,64*64*4> pixels{};
  g->glReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
  for(unsigned i=0;i<pixels.size();i+=4)
   assert(pixels[i]==34&&pixels[i+1]==0&&pixels[i+2]==170&&pixels[i+3]==255);
 }
 g->glBindFramebuffer(GL_READ_FRAMEBUFFER,hud.fbo);
 std::array<unsigned char,4> logo{};
 g->glReadPixels(32,32,1,1,GL_RGBA,GL_UNSIGNED_BYTE,logo.data());
 assert((logo==std::array<unsigned char,4>{255,255,255,255}));
 // Only the PC single-eye MR mirror replaces the key. It stays in the source
 // swapchain and remains visible in an explicitly selected SBS output.
 clear(left,1,1);clear(right,0,1);
 g->glBindFramebuffer(GL_FRAMEBUFFER,left.fbo);g->glEnable(GL_SCISSOR_TEST);g->glScissor(32,0,32,64);
 g->glClearColor(1,0,0,1);g->glClear(GL_COLOR_BUFFER_BIT);
 assert(mirror.Capture(g,true,{left.fbo,right.fbo},64,64,false,0,0,0,false,256,true));
 assert(mirror.Present(g,1,output.fbo,{0,0,256,128}));
 pixel(127,64,0,0,0);pixel(128,64,255,0,0);pixel(180,64,255,0,0);
 assert(mirror.Present(g,3,output.fbo,{0,0,256,128}));pixel(30,64,255,0,255);
 clear(left,34/255.f,170/255.f);
 assert(mirror.Capture(g,true,{left.fbo,right.fbo},64,64,false,0,0,0,false,256,true,{34/255.f,0,170/255.f,1}));
 assert(mirror.Present(g,1,output.fbo,{0,0,256,128}));pixel(100,64,0,0,0);
 assert(mirror.Present(g,3,output.fbo,{0,0,256,128}));pixel(30,64,34,0,170);
 clear(left,1,1);
 assert(mirror.Capture(g,true,{left.fbo,right.fbo},64,64,false,0,0,0,false,256));
 assert(mirror.Present(g,1,output.fbo,{0,0,256,128}));pixel(100,64,255,0,255);
 rmgxr::mixed_reality::KeyEdges edges;
 using EdgeMode=rmgxr::mixed_reality::KeyEdges::Mode;
 for(GLenum format:{GL_RGBA8,GL_SRGB8_ALPHA8}){
  g->glActiveTexture(GL_TEXTURE0);
  g->glBindTexture(GL_TEXTURE_2D,left.texture);
  const auto encode=[&](float c){
   if(format==GL_SRGB8_ALPHA8)c=c<=.0031308f?12.92f*c:1.055f*std::pow(c,1.f/2.4f)-.055f;
   return static_cast<unsigned char>(std::lround(c*255.f));
  };
  std::array<unsigned char,64*64*4> scene{};
  for(int y=0;y<64;++y)for(int x=0;x<64;++x){
   const float coverage=x<31?1.f:x>31?0.f:y<32?.35f:.70f;
   const auto p=(y*64+x)*4;
   scene[p]=encode(1.f-.92f*coverage);scene[p+1]=encode(.23f*coverage);
   scene[p+2]=encode(1.f-.98f*coverage);scene[p+3]=255;
   if(x==7&&y==7){scene[p]=200;scene[p+1]=16;scene[p+2]=195;scene[p+3]=137;}
  }
  g->glTexImage2D(GL_TEXTURE_2D,0,format,64,64,0,GL_RGBA,GL_UNSIGNED_BYTE,scene.data());
  resetState();g->glEnable(GL_STENCIL_TEST);
  assert(edges.Apply(g,left.fbo,left.texture,64,64,format));restored();
  assert(g->glIsEnabled(GL_STENCIL_TEST));g->glDisable(GL_STENCIL_TEST);
  const auto sourcePixel=[&](int x,int y,std::array<unsigned char,4> expected){
   std::array<unsigned char,4> value{};
   g->glBindFramebuffer(GL_READ_FRAMEBUFFER,left.fbo);
   g->glReadPixels(x,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,value.data());
   if(value!=expected){
    std::cerr<<"Format "<<format<<" pixel "<<x<<','<<y;
    for(unsigned c=0;c<4;++c)std::cerr<<" "<<int(value[c])<<"/"<<int(expected[c]);
    std::cerr<<"\n";
   }
   assert(value==expected);
  };
  const std::array<unsigned char,4> solid{encode(.08f),encode(.23f),encode(.02f),255};
  sourcePixel(31,16,{255,0,255,255});sourcePixel(31,48,solid);
  sourcePixel(32,16,{255,0,255,255});sourcePixel(30,48,solid);
  sourcePixel(7,7,{200,16,195,137});
  // A diagonal key neighbour trims the mixed chroma block only.
  g->glActiveTexture(GL_TEXTURE0);g->glBindTexture(GL_TEXTURE_2D,left.texture);
  for(std::size_t p=0;p<scene.size();p+=4)
   std::copy(solid.begin(),solid.end(),scene.begin()+p);
  const std::array<unsigned char,4> key{255,0,255,255};
  std::copy(key.begin(),key.end(),scene.begin()+(11*64+11)*4);
  const std::array<unsigned char,4> nearKey{254,1,254,255};
  std::copy(nearKey.begin(),nearKey.end(),scene.begin()+(7*64+7)*4);
  g->glTexImage2D(GL_TEXTURE_2D,0,format,64,64,0,GL_RGBA,GL_UNSIGNED_BYTE,scene.data());
  resetState();
  assert(edges.Apply(g,left.fbo,left.texture,64,64,format,EdgeMode::ChromaBlocks));restored();
  sourcePixel(10,10,key);sourcePixel(11,10,key);sourcePixel(10,11,key);sourcePixel(11,11,key);
  sourcePixel(9,10,solid);sourcePixel(12,11,solid);sourcePixel(7,7,nearKey);
 }
 edges.Destroy(g);
 mirror.Destroy(g);assert(g->glGetError()==GL_NO_ERROR);
 for(auto t:{left,right,hud,output}){g->glDeleteFramebuffers(1,&t.fbo);g->glDeleteTextures(1,&t.texture);}
 std::cout<<"Desktop mirror GPU PASS: distinct left/right + SBS order, copied HUD transparency and placement, owned snapshots survive source reuse, aspect-fit black bars, disabled/invalid no-op and GL state restoration\n";
}
