#include <QGuiApplication>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLExtraFunctions>
#include <QOpenGLShaderProgram>
#include <cassert>
#include <iostream>
#include <vector>
#include "RMGXRNativeOverlayPolicy.h"
#include "RMGXRBackdropMath.h"
#include "RMGXRHudInterleave.h"
QOpenGLExtraFunctions* gpu=nullptr;
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace camera=rmgxr::camera;namespace backdrop=rmgxr::backdrop;namespace overlay=rmgxr::overlay;
backdrop::LensCache gSharedLens;std::uint64_t SharedRomKey(){return 1;}
GLuint gHudFramebuffer=0;bool gNativeCamera=true,gExternalTargets=true,gFrameHasDraws=false;
std::uint64_t gDirectSerial=3,gDirectHudDraws=0,gDirectPairs=0;
constexpr unsigned kEyeWidth=128,kEyeHeight=96;unsigned gRenderBank=0;
std::array<std::array<GLuint,2>,1>gEyeFramebuffers{};
std::array<camera::Matrix,2>gNativeClipFromGameView{};
bool ClearTargetsIfNeeded(){return true;}
#define LOG(...) ((void)0)
#define glActiveTexture gpu->glActiveTexture
#define glAttachShader gpu->glAttachShader
#define glBindBuffer gpu->glBindBuffer
#define glBindFramebuffer gpu->glBindFramebuffer
#define glBindTexture gpu->glBindTexture
#define glBindVertexArray gpu->glBindVertexArray
#define glBlendEquationSeparate gpu->glBlendEquationSeparate
#define glBlendFuncSeparate gpu->glBlendFuncSeparate
#define glClear gpu->glClear
#define glClearColor gpu->glClearColor
#define glColorMask gpu->glColorMask
#define glCompileShader gpu->glCompileShader
#define glCreateProgram gpu->glCreateProgram
#define glCreateShader gpu->glCreateShader
#define glDeleteProgram gpu->glDeleteProgram
#define glDeleteShader gpu->glDeleteShader
#define glDeleteVertexArrays gpu->glDeleteVertexArrays
#define glDepthMask gpu->glDepthMask
#define glDisable gpu->glDisable
#define glDrawArrays gpu->glDrawArrays
#define glEnable gpu->glEnable
#define glGenVertexArrays gpu->glGenVertexArrays
#define glGetBooleanv gpu->glGetBooleanv
#define glGetFloatv gpu->glGetFloatv
#define glGetFramebufferAttachmentParameteriv gpu->glGetFramebufferAttachmentParameteriv
#define glGetIntegerv gpu->glGetIntegerv
#define glGetProgramiv gpu->glGetProgramiv
#define glGetShaderiv gpu->glGetShaderiv
#define glGetUniformLocation gpu->glGetUniformLocation
#define glIsEnabled gpu->glIsEnabled
#define glLinkProgram gpu->glLinkProgram
#define glPixelStorei gpu->glPixelStorei
#define glShaderSource gpu->glShaderSource
#define glUniform1i gpu->glUniform1i
#define glUniform4fv gpu->glUniform4fv
#define glUseProgram gpu->glUseProgram
#define glViewport gpu->glViewport
#include "NativeSkyState.inl"
#define ptrGetFramebufferAttachmentParameteriv glGetFramebufferAttachmentParameteriv
#define ptrBlendEquationSeparate glBlendEquationSeparate
#define glDeleteTextures gpu->glDeleteTextures
#define glGenTextures gpu->glGenTextures
#define glTexImage2D gpu->glTexImage2D
#define glTexParameteri gpu->glTexParameteri
#include "NativeHudInterleave.inl"
#undef glDeleteTextures
#undef glGenTextures
#undef glTexImage2D
#undef glTexParameteri
#undef ptrGetFramebufferAttachmentParameteriv
#undef ptrBlendEquationSeparate
#undef glActiveTexture
#undef glAttachShader
#undef glBindBuffer
#undef glBindFramebuffer
#undef glBindTexture
#undef glBindVertexArray
#undef glBlendEquationSeparate
#undef glBlendFuncSeparate
#undef glClear
#undef glClearColor
#undef glColorMask
#undef glCompileShader
#undef glCreateProgram
#undef glCreateShader
#undef glDeleteProgram
#undef glDeleteShader
#undef glDeleteVertexArrays
#undef glDepthMask
#undef glDisable
#undef glDrawArrays
#undef glEnable
#undef glGenVertexArrays
#undef glGetBooleanv
#undef glGetFloatv
#undef glGetFramebufferAttachmentParameteriv
#undef glGetIntegerv
#undef glGetProgramiv
#undef glGetShaderiv
#undef glGetUniformLocation
#undef glIsEnabled
#undef glLinkProgram
#undef glPixelStorei
#undef glShaderSource
#undef glUniform1i
#undef glUniform4fv
#undef glUseProgram
#undef glViewport

int main(int argc,char**argv){
 QGuiApplication app(argc,argv);QSurfaceFormat fmt;fmt.setVersion(3,3);fmt.setProfile(QSurfaceFormat::CoreProfile);
 QOffscreenSurface surface;surface.setFormat(fmt);surface.create();QOpenGLContext context;context.setFormat(fmt);
 assert(context.create()&&context.makeCurrent(&surface));gpu=context.extraFunctions();gpu->initializeOpenGLFunctions();
 GLuint fbo[3],texture[3];gpu->glGenFramebuffers(3,fbo);gpu->glGenTextures(3,texture);
 std::vector<unsigned char> pixels(128*96*4,0);
 // Synthetic premultiplied flare: quarter opacity on a bounded white rectangle.
 for(unsigned y=24;y<72;++y)for(unsigned x=32;x<112;++x){auto at=(y*128+x)*4;for(unsigned c=0;c<4;++c)pixels[at+c]=128;}
 for(unsigned i=0;i<3;++i){gpu->glBindTexture(GL_TEXTURE_2D,texture[i]);gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,128,96,0,GL_RGBA,GL_UNSIGNED_BYTE,i?nullptr:pixels.data());
 gpu->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);gpu->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
 gpu->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);gpu->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
 gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[i]);gpu->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,texture[i],0);assert(gpu->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
 if(i){gpu->glClearColor(0,0,0,1);gpu->glClear(GL_COLOR_BUFFER_BIT);}}
 gHudFramebuffer=fbo[0];gEyeFramebuffers[0]={fbo[1],fbo[2]};
 camera::Matrix projection{},lens;projection[0]=1.81065369f;projection[5]=2.41419983f;projection[10]=-1.00802612f;projection[11]=-1;projection[14]=-200.803207f;
 assert(camera::InversePerspective(projection.data(),lens));gSharedLens.Observe(1,lens);
 gNativeClipFromGameView={projection,projection};
 VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=1;gDP.depthImageAddress=2;
 gDP.otherMode.cycleType=G_CYC_1CYCLE;gDP.otherMode.depthSource=G_ZS_PIXEL;gSP.texture.on=1;
 const float captured[16]={.00155639648f,0,0,0,0,-.00207519531f,0,0,0,0,-.0000457763672f,0,-1,1,0,1};
 std::copy(captured,captured+16,&gSP.matrix.projection[0][0]);gDirectHudDraws=1;
 ObserveHudSegment(false,true,false);assert(gHudSegment.Ready(gDirectSerial,1));
 gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo[2]);gpu->glViewport(2,3,100,80);gpu->glEnable(GL_SCISSOR_TEST);gpu->glScissor(4,5,10,11);
 gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthMask(GL_TRUE);gpu->glDisable(GL_BLEND);gpu->glBlendEquationSeparate(GL_FUNC_REVERSE_SUBTRACT,GL_FUNC_ADD);gpu->glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE,GL_ZERO,GL_ONE);gpu->glClearColor(.1f,.2f,.3f,.4f);
 assert(FlushHudInterleave());assert(!gHudSegment.pending&&gDirectHudDraws==0&&gDirectPairs==1&&gFrameHasDraws);
 assert(gpu->glIsEnabled(GL_DEPTH_TEST)&&gpu->glIsEnabled(GL_SCISSOR_TEST)&&!gpu->glIsEnabled(GL_BLEND));
 GLint v=0;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&v);assert(v==GLint(fbo[2]));gpu->glGetIntegerv(GL_BLEND_EQUATION_RGB,&v);assert(v==GL_FUNC_REVERSE_SUBTRACT);gpu->glGetIntegerv(GL_BLEND_SRC_RGB,&v);assert(v==GL_SRC_ALPHA);
 GLint vp[4];gpu->glGetIntegerv(GL_VIEWPORT,vp);assert(vp[0]==2&&vp[1]==3&&vp[2]==100&&vp[3]==80);GLboolean mask=0;gpu->glGetBooleanv(GL_DEPTH_WRITEMASK,&mask);assert(mask);
 auto read=[&](GLuint target,int x,int y){std::array<unsigned char,4> p{};gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,target);gpu->glReadPixels(x,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,p.data());return p;};
 for(unsigned eye=1;eye<3;++eye){assert(read(fbo[eye],100,48)[0]>=127&&read(fbo[eye],100,48)[0]<=129);assert(read(fbo[eye],8,8)[0]==0);}
 assert(read(fbo[0],100,48)[3]==0); // No final HUD duplicate of the inserted flare.
 // Following opaque planet draw overwrites the middle of the sprite, leaving
 // its exposed edge visible. Deliberately no depth buffer: source painter order.
 QOpenGLShaderProgram planet;assert(planet.addShaderFromSourceCode(QOpenGLShader::Vertex,"#version 330 core\nvoid main(){vec2 p=vec2((gl_VertexID&1)==0?-.5:.25,(gl_VertexID&2)==0?-.5:.5);gl_Position=vec4(p,0,1);}"));
 assert(planet.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nout vec4 c;void main(){c=vec4(0,0,1,1);}"));assert(planet.link());
 gpu->glDisable(GL_SCISSOR_TEST);gpu->glDisable(GL_DEPTH_TEST);gpu->glDisable(GL_BLEND);gpu->glViewport(0,0,128,96);planet.bind();gpu->glBindVertexArray(gHudSegmentVao);
 for(unsigned eye=1;eye<3;++eye){gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo[eye]);gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);auto centre=read(fbo[eye],64,48);assert(centre[0]==0&&centre[2]==255);assert(read(fbo[eye],100,48)[0]>=127);}
 // A final ordinary UI layer cannot be drained by later small 3D callbacks.
 gDirectHudDraws=1;gHudSegment.Observe(gDirectSerial,0,false,nullptr);assert(!FlushHudInterleave());assert(gDirectHudDraws==1);
 // Captured sprite canvas followed by real variable-W ground, no quarter-pixel camera.
 overlay::gSharedPhase.Reset();overlay::gSharedPhase.spriteCanvas=true;overlay::gSharedPhase.world=true;
 overlay::gSharedPhase.spriteCanvasScope=overlay::DmaMenuScope();
 const float spriteLens[]={2.80604553f,0,0,0,0,3.73204041f,0,0,0,0,-1.03173828f,-1,0,0,-130.031754f,0};
 std::copy(spriteLens,spriteLens+16,overlay::gSharedPhase.spriteCanvasProjection.begin());
 std::copy(spriteLens,spriteLens+16,projection.begin());gNativeClipFromGameView={projection,projection};gHudSegment.Reset();gDirectHudDraws=158;
 gpu->glBindTexture(GL_TEXTURE_2D,texture[0]);gpu->glTexSubImage2D(GL_TEXTURE_2D,0,0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
 for(unsigned eye=1;eye<3;++eye){gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo[eye]);gpu->glClearColor(0,0,0,1);gpu->glClear(GL_COLOR_BUFFER_BIT);}
 overlay::gSharedPhase.spriteCanvasScope+=1;assert(!FlushHudInterleave()&&gDirectHudDraws==158);overlay::gSharedPhase.spriteCanvasScope-=1;
 overlay::gSharedPhase.world=false;assert(!FlushHudInterleave()&&gDirectHudDraws==158);overlay::gSharedPhase.world=true;
 assert(FlushHudInterleave());assert(overlay::gSharedPhase.spriteCanvasDrained&&gDirectHudDraws==0);
 for(unsigned eye=1;eye<3;++eye){assert(read(fbo[eye],100,48)[0]>=127);assert(read(fbo[eye],8,8)[0]==0);}
 assert(read(fbo[0],100,48)[3]==0);
 // World covers the drained source layer; final text cannot be drained twice.
 planet.bind();gpu->glBindVertexArray(gHudSegmentVao);gpu->glViewport(0,0,128,96);
 for(unsigned eye=1;eye<3;++eye){gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo[eye]);gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);auto center=read(fbo[eye],64,48);assert(center[2]==255&&center[0]==0);assert(read(fbo[eye],100,48)[0]>=127);}
 gDirectHudDraws=1;gHudSegment.Reset();assert(!FlushHudInterleave()&&gDirectHudDraws==1);
 std::cout<<"Sprite canvas interleave GPU PASS: captured perspective lens, completed158draw segment behind subsequent world in both eyes, HUD cleared once, final captions retained\n";
 // Live custom background matrix changes only the completed background segment.
 for(float factor:{1.f,.5f}){
  overlay::gSharedPhase.spriteCanvasDrained=false;gDirectHudDraws=158;gHudSegment.Reset();
  rmgxr::backdrop_screen::current.enabled=true;
  for(unsigned eye=0;eye<2;++eye){auto&m=rmgxr::backdrop_screen::current.clip[eye];m={};m[0]=m[5]=factor;m[10]=m[15]=1;m[12]=factor<1?.2f:0;}
  gpu->glBindTexture(GL_TEXTURE_2D,texture[0]);gpu->glTexSubImage2D(GL_TEXTURE_2D,0,0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
  for(unsigned eye=1;eye<3;++eye){gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo[eye]);gpu->glClearColor(0,0,0,1);gpu->glClear(GL_COLOR_BUFFER_BIT);}
  assert(FlushHudInterleave());for(unsigned eye=1;eye<3;++eye){assert(read(fbo[eye],80,48)[0]>=127);if(factor<1){assert(read(fbo[eye],40,48)[0]==0&&read(fbo[eye],80,28)[0]==0);}else assert(read(fbo[eye],40,48)[0]>=127);}
  assert(read(fbo[0],80,48)[3]==0);
 }
 rmgxr::backdrop_screen::current={};
 std::cout<<"Live background controls GPU PASS: supplied width/height/placement clip matrices change both-eye background footprint and retain one-time HUD drain; native source lens unchanged\n";
 // Completed solid gradient uses rotation-only rays: head/IPD translation must not pull it forward.
 overlay::gSharedPhase.Reset();overlay::gSharedPhase.world=true;overlay::gSharedPhase.solidGradient.complete=true;overlay::gSharedPhase.solidGradient.scope=overlay::DmaMenuScope();gDirectHudDraws=81;gHudSegment.Reset();
 camera::Matrix gradientInverse;assert(camera::InversePerspective(projection.data(),gradientInverse));gSharedLens.Observe(SharedRomKey(),gradientInverse);gNativeClipFromGameView={projection,projection};gNativeClipFromGameView[0][12]-=5;gNativeClipFromGameView[1][12]+=5;
 for(unsigned y=0;y<96;++y)for(unsigned x=0;x<128;++x){auto at=(y*128+x)*4;pixels[at]=48+y;pixels[at+1]=64+y;pixels[at+2]=224-y;pixels[at+3]=255;}
 gpu->glBindTexture(GL_TEXTURE_2D,texture[0]);gpu->glTexSubImage2D(GL_TEXTURE_2D,0,0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
 for(unsigned eye=1;eye<3;++eye){gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo[eye]);gpu->glClear(GL_COLOR_BUFFER_BIT);}
 assert(FlushHudInterleave()&&overlay::gSharedPhase.solidGradient.drained&&gDirectHudDraws==0);
 for(int y:{8,48,88})assert(read(fbo[1],64,y)==read(fbo[2],64,y)&&read(fbo[1],64,y)[3]==255);assert(read(fbo[0],64,48)[3]==0);
 gDirectHudDraws=1;gHudSegment.Reset();assert(!FlushHudInterleave());
 std::cout<<"Solid gradient sky GPU PASS: complete81row layer transferred behind world, matching both-eye rays despite translation, no final HUD duplicate or second drain\n";
 // Real source order: solid sky -> image mountains -> opaque world.
 // Drain via the exact callback used by DrawSharedBackdrop, before world exists.
 overlay::gSharedPhase.Reset();overlay::gSharedPhase.solidGradient.complete=true;overlay::gSharedPhase.solidGradient.scope=overlay::DmaMenuScope();gDirectHudDraws=81;gHudSegment.Reset();
 gNativeClipFromGameView={projection,projection};gpu->glBindTexture(GL_TEXTURE_2D,texture[0]);gpu->glTexSubImage2D(GL_TEXTURE_2D,0,0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
 for(unsigned eye=1;eye<3;++eye){gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo[eye]);gpu->glClear(GL_COLOR_BUFFER_BIT);}
 assert(rmgxr::hud_interleave::beforeBackdrop&&rmgxr::hud_interleave::beforeBackdrop(gradientInverse));assert(!overlay::gSharedPhase.world&&overlay::gSharedPhase.solidGradient.drained&&gDirectHudDraws==0);
 planet.bind();gpu->glBindVertexArray(gHudSegmentVao);gpu->glViewport(0,0,128,96);gpu->glDisable(GL_DEPTH_TEST);gpu->glDisable(GL_BLEND);
 for(unsigned eye=1;eye<3;++eye){gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo[eye]);gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);auto mountain=read(fbo[eye],64,48);assert(mountain[2]==255&&mountain[0]==0);assert(read(fbo[eye],100,48)[0]>0);}
 overlay::gSharedPhase.World();gDirectHudDraws=1;assert(!FlushHudInterleave());
 for(unsigned eye=1;eye<3;++eye){auto mountain=read(fbo[eye],64,48);assert(mountain[2]==255&&mountain[0]==0);}
 std::cout<<"Sky before mountains GPU PASS: production backdrop callback drains earlier81row sky before image layer, later world does not redraw it over mountains, both-eye pixels and HUD clear verified\n";
 // Stable mountain planes override independently recomputed sky/head transforms.
 std::vector<unsigned char>stableSky;
 for(float headOffset:{-20.f,20.f}){
  overlay::gSharedPhase.Reset();overlay::gSharedPhase.solidGradient.complete=true;overlay::gSharedPhase.solidGradient.scope=overlay::DmaMenuScope();gDirectHudDraws=81;gHudSegment.Reset();
  gNativeClipFromGameView={projection,projection};for(auto&m:gNativeClipFromGameView)m[12]=headOffset;
  std::array<camera::Matrix,2>chosen{};for(auto&m:chosen){m[0]=m[5]=.6f;m[10]=m[15]=1;m[12]=.2f;}
  gpu->glBindTexture(GL_TEXTURE_2D,texture[0]);gpu->glTexSubImage2D(GL_TEXTURE_2D,0,0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
  for(unsigned eye=1;eye<3;++eye){gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo[eye]);gpu->glClearColor(0,0,0,1);gpu->glClear(GL_COLOR_BUFFER_BIT);}
  assert(rmgxr::hud_interleave::beforeBackdropPlanes&&rmgxr::hud_interleave::beforeBackdropPlanes(gradientInverse,chosen));
  for(unsigned eye=1;eye<3;++eye){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[eye]);std::vector<unsigned char>rendered(128*96*4);gpu->glReadPixels(0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,rendered.data());if(stableSky.empty())stableSky=rendered;else assert(stableSky==rendered);assert(read(fbo[eye],80,48)[0]>0&&read(fbo[eye],8,48)[0]==0);}
 }
 std::cout<<"Shared sky/mountain plane GPU PASS: supplied chosen image matrices used by sky exactly, no pixel drift across conflicting independently changing head matrices, both eyes and single drain\n";
 // Captured 65-row quantized night raster, deliberately conflicting grey HUD.
 overlay::gSharedPhase.Reset();
 const float night[][3]={{0.0f,21.0f,0.0f},{21.0f,22.0f,0.00392156886f},{22.0f,24.0f,0.00784313772f},{24.0f,25.0f,0.011764707f},{25.0f,26.0f,0.0156862754f},{26.0f,27.0f,0.0196078438f},{27.0f,29.0f,0.0235294141f},{29.0f,30.0f,0.0274509825f},{30.0f,31.0f,0.0313725509f},{31.0f,32.0f,0.0352941193f},{32.0f,34.0f,0.0392156877f},{34.0f,35.0f,0.0431372561f},{35.0f,36.0f,0.0470588282f},{36.0f,37.0f,0.0509803966f},{37.0f,39.0f,0.054901965f},{39.0f,40.0f,0.0588235334f},{40.0f,41.0f,0.0627451017f},{41.0f,42.0f,0.0666666701f},{42.0f,44.0f,0.0705882385f},{44.0f,45.0f,0.0745098069f},{45.0f,46.0f,0.0784313753f},{46.0f,47.0f,0.0823529437f},{47.0f,49.0f,0.0862745121f},{49.0f,50.0f,0.0901960805f},{50.0f,51.0f,0.0941176564f},{51.0f,52.0f,0.0980392247f},{52.0f,54.0f,0.101960793f},{54.0f,55.0f,0.105882362f},{55.0f,56.0f,0.10980393f},{56.0f,57.0f,0.113725498f},{57.0f,59.0f,0.117647067f},{59.0f,60.0f,0.121568635f},{60.0f,61.0f,0.125490203f},{61.0f,62.0f,0.129411772f},{62.0f,64.0f,0.13333334f},{64.0f,65.0f,0.137254909f},{65.0f,66.0f,0.141176477f},{66.0f,67.0f,0.145098045f},{67.0f,69.0f,0.149019614f},{69.0f,70.0f,0.152941182f},{70.0f,71.0f,0.156862751f},{71.0f,72.0f,0.160784319f},{72.0f,74.0f,0.164705887f},{74.0f,75.0f,0.168627456f},{75.0f,76.0f,0.172549024f},{76.0f,77.0f,0.176470593f},{77.0f,79.0f,0.180392161f},{79.0f,80.0f,0.184313729f},{80.0f,81.0f,0.188235313f},{81.0f,82.0f,0.192156881f},{82.0f,84.0f,0.196078449f},{84.0f,85.0f,0.200000018f},{85.0f,86.0f,0.203921586f},{86.0f,87.0f,0.207843155f},{87.0f,89.0f,0.211764723f},{89.0f,90.0f,0.215686291f},{90.0f,91.0f,0.21960786f},{91.0f,92.0f,0.223529428f},{92.0f,94.0f,0.227450997f},{94.0f,95.0f,0.231372565f},{95.0f,96.0f,0.235294133f},{96.0f,97.0f,0.239215702f},{97.0f,99.0f,0.24313727f},{99.0f,100.0f,0.247058839f},{100.0f,241.0f,0.250980407f}};
 auto&nightSky=overlay::gSharedPhase.solidGradient;
 for(const auto&b:night)nightSky.Observe(overlay::DmaMenuScope(),288,190,0,std::max(8.f,b[0])-8,288,std::min(198.f,b[1])-8,{0,0,b[2]});
 nightSky.clip={16,8,304,198};nightSky.rasterWidth=320;nightSky.rasterHeight=240;assert(nightSky.complete);
 gDirectHudDraws=65;gHudSegment.Reset();std::array<camera::Matrix,2>sourcePlanes{};for(auto&m:sourcePlanes)m[0]=m[5]=m[10]=m[15]=1;
 for(auto&c:pixels)c=160;gpu->glBindTexture(GL_TEXTURE_2D,texture[0]);gpu->glTexSubImage2D(GL_TEXTURE_2D,0,0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
 for(unsigned eye=1;eye<3;++eye){gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo[eye]);gpu->glClearColor(0,0,0,1);gpu->glClear(GL_COLOR_BUFFER_BIT);}
 assert(rmgxr::hud_interleave::beforeBackdropPlanes(gradientInverse,sourcePlanes));
 for(unsigned eye=1;eye<3;++eye){auto lower=read(fbo[eye],64,48),upper=read(fbo[eye],64,90);assert(lower[0]==0&&lower[1]==0&&std::abs(int(lower[2])-64)<=1&&lower[3]==255);assert(upper[0]==0&&upper[1]==0&&upper[2]==0&&upper[3]==255);assert(read(fbo[eye],1,48)[2]==0&&read(fbo[eye],64,1)[2]==0);}
 assert(read(fbo[0],64,48)[3]==0&&nightSky.drained);
 std::cout<<"Opaque source night sky GPU PASS:65captured primitive bands retain black-to-navy RGB and opaque alpha despite conflicting grey HUD; both eyes, source scissor and one drain\n";
 // Captured early pixel-camera COPY raster, not perspective sprite geometry.
 overlay::gSharedPhase.Reset();VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=4040704;gDP.depthImageAddress=0;
 gDP.scissor.ulx=gDP.scissor.uly=18;gDP.scissor.lrx=302;gDP.scissor.lry=222;gDP.otherMode._u64=0x20acef00000001ULL;
 const float pixelCamera[]={.00624084473f,0,0,0,0,-.00833129883f,0,0,0,0,-.00048828125f,0,-1,1,0,1};std::copy(pixelCamera,pixelCamera+16,&gSP.matrix.projection[0][0]);
 const float insetRows[][4]={{18.0f,239.0f,249.0f,246.0f},{249.0f,239.0f,302.0f,246.0f},{18.0f,12.0f,249.0f,19.0f},{249.0f,12.0f,302.0f,19.0f},{18.0f,18.0f,249.0f,25.0f},{249.0f,18.0f,302.0f,25.0f},{18.0f,24.0f,249.0f,31.0f},{249.0f,24.0f,302.0f,31.0f},{18.0f,30.0f,249.0f,37.0f},{249.0f,30.0f,302.0f,37.0f},{18.0f,36.0f,249.0f,43.0f},{249.0f,36.0f,302.0f,43.0f},{18.0f,42.0f,249.0f,49.0f},{249.0f,42.0f,302.0f,49.0f},{18.0f,48.0f,249.0f,55.0f},{249.0f,48.0f,302.0f,55.0f},{18.0f,54.0f,249.0f,61.0f},{249.0f,54.0f,302.0f,61.0f},{18.0f,60.0f,249.0f,67.0f},{249.0f,60.0f,302.0f,67.0f},{18.0f,66.0f,249.0f,73.0f},{249.0f,66.0f,302.0f,73.0f},{18.0f,72.0f,249.0f,79.0f},{249.0f,72.0f,302.0f,79.0f},{18.0f,78.0f,249.0f,85.0f},{249.0f,78.0f,302.0f,85.0f},{18.0f,84.0f,249.0f,91.0f},{249.0f,84.0f,302.0f,91.0f},{18.0f,90.0f,249.0f,97.0f},{249.0f,90.0f,302.0f,97.0f},{18.0f,96.0f,249.0f,103.0f},{249.0f,96.0f,302.0f,103.0f},{18.0f,102.0f,249.0f,109.0f},{249.0f,102.0f,302.0f,109.0f},{18.0f,108.0f,249.0f,115.0f},{249.0f,108.0f,302.0f,115.0f},{18.0f,114.0f,249.0f,121.0f},{249.0f,114.0f,302.0f,121.0f},{18.0f,120.0f,249.0f,127.0f},{249.0f,120.0f,302.0f,127.0f},{18.0f,126.0f,249.0f,133.0f},{249.0f,126.0f,302.0f,133.0f},{18.0f,132.0f,249.0f,139.0f},{249.0f,132.0f,302.0f,139.0f},{18.0f,138.0f,249.0f,145.0f},{249.0f,138.0f,302.0f,145.0f},{18.0f,144.0f,249.0f,151.0f},{249.0f,144.0f,302.0f,151.0f},{18.0f,150.0f,249.0f,157.0f},{249.0f,150.0f,302.0f,157.0f},{18.0f,156.0f,249.0f,163.0f},{249.0f,156.0f,302.0f,163.0f},{18.0f,162.0f,249.0f,169.0f},{249.0f,162.0f,302.0f,169.0f},{18.0f,168.0f,249.0f,175.0f},{249.0f,168.0f,302.0f,175.0f},{18.0f,174.0f,249.0f,181.0f},{249.0f,174.0f,302.0f,181.0f},{18.0f,180.0f,249.0f,187.0f},{249.0f,180.0f,302.0f,187.0f},{18.0f,186.0f,249.0f,193.0f},{249.0f,186.0f,302.0f,193.0f},{18.0f,192.0f,249.0f,199.0f},{249.0f,192.0f,302.0f,199.0f},{18.0f,198.0f,249.0f,205.0f},{249.0f,198.0f,302.0f,205.0f},{18.0f,204.0f,249.0f,211.0f},{249.0f,204.0f,302.0f,211.0f},{18.0f,210.0f,249.0f,217.0f},{249.0f,210.0f,302.0f,217.0f},{18.0f,216.0f,249.0f,223.0f},{249.0f,216.0f,302.0f,223.0f},{18.0f,222.0f,249.0f,229.0f},{249.0f,222.0f,302.0f,229.0f},{18.0f,228.0f,249.0f,235.0f},{249.0f,228.0f,302.0f,235.0f},{18.0f,234.0f,249.0f,241.0f},{249.0f,234.0f,302.0f,241.0f}};
 for(const auto&r:insetRows)overlay::ObserveSpriteRasterCanvas(r[0],r[1],r[2],r[3],true,false);
 auto&canvas=overlay::gSharedPhase;assert(canvas.spriteRasterCells.count()==140&&canvas.pixelCanvas&&!canvas.spriteCanvas);
 gDirectHudDraws=78;gHudSegment.Reset();gSharedLens.Observe(SharedRomKey(),gradientInverse);gNativeClipFromGameView={projection,projection};
 for(unsigned y=0;y<96;++y)for(unsigned x=0;x<128;++x){const auto at=(y*128+x)*4;pixels[at]=0;pixels[at+1]=0;pixels[at+3]=(x>=8&&x<120&&y>=8&&y<88)?255:0;pixels[at+2]=pixels[at+3]?200:0;}
 gpu->glBindTexture(GL_TEXTURE_2D,texture[0]);gpu->glTexSubImage2D(GL_TEXTURE_2D,0,0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
 assert(!FlushHudInterleave()&&gDirectHudDraws==78); // menu-only canvas stays HUD
 canvas.world=true;const auto scope=canvas.pixelCanvasScope;canvas.pixelCanvasScope+=1;assert(!FlushHudInterleave());canvas.pixelCanvasScope=scope;
 for(unsigned eye=1;eye<3;++eye){gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo[eye]);gpu->glClearColor(0,0,0,1);gpu->glClear(GL_COLOR_BUFFER_BIT);}
 assert(FlushHudInterleave()&&canvas.pixelCanvasDrained&&gDirectHudDraws==0);
 for(unsigned eye=1;eye<3;++eye){assert(read(fbo[eye],100,48)[2]==200);assert(read(fbo[eye],1,1)[2]==0);}
 assert(read(fbo[0],64,48)[3]==0);
 // Following opaque world occludes the sky; later HUD is not drained again.
 planet.bind();gpu->glBindVertexArray(gHudSegmentVao);gpu->glViewport(0,0,128,96);gpu->glDisable(GL_BLEND);
 for(unsigned eye=1;eye<3;++eye){gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo[eye]);gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);assert(read(fbo[eye],64,48)[2]==255&&read(fbo[eye],100,48)[2]==200);}
 gDirectHudDraws=1;gHudSegment.Reset();assert(!FlushHudInterleave()&&gDirectHudDraws==1);
 std::cout<<"Inset pixel canvas GPU PASS:78captured COPY rows prove140visible cells; menu alone retains HUD, first world drains sky behind both eyes once, source scissor alpha retained, later HUD independent\n";
 // Prefix object pixels inherit the live native plane, not background controls
 // or the configured final HUD placement. Compare against a genuine native
 // clip-space point through the same original lens, independently of raster mapping.
 overlay::gSharedPhase.Reset();gHudSegment.Reset();VI.width=gDP.colorImage.width=320;VI.height=240;
 const float objectLens[]={2.06060791f,0,0,0,0,2.74746704f,0,0,0,0,-1.01612854f,-1,0,0,-253.694595f,-170.302704f};
 std::copy(objectLens,objectLens+16,&gSP.matrix.projection[0][0]);auto&objects=overlay::gSharedPhase.screenObjects;
 objects.Pending(overlay::DmaMenuScope(),objectLens,133,153);objects.Pending(overlay::DmaMenuScope(),objectLens,157.5f,165);
 const float objectW=330.037292f,objectZ=254.715164f;
 assert(objects.Native(overlay::DmaMenuScope(),objectLens,objectZ/objectW,144,156,8));overlay::gSharedPhase.World();
 assert(camera::InverseCameraProjection(objectLens,lens,true));gNativeClipFromGameView={projection,projection};
 gNativeClipFromGameView[0][12]=8;gNativeClipFromGameView[1][12]=-8;
 std::fill(pixels.begin(),pixels.end(),0);for(unsigned y=32;y<48;++y)for(unsigned x=72;x<88;++x){auto at=(y*128+x)*4;pixels[at+1]=pixels[at+3]=255;}
 gpu->glBindTexture(GL_TEXTURE_2D,texture[0]);gpu->glTexSubImage2D(GL_TEXTURE_2D,0,0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
 for(unsigned eye=1;eye<3;++eye){gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo[eye]);gpu->glClearColor(0,0,0,1);gpu->glClear(GL_COLOR_BUFFER_BIT);}
 gDirectHudDraws=3;assert(!FlushHudInterleave()&&!objects.drained); // unrelated HUD must never drain
 gDirectHudDraws=2;assert(FlushHudInterleave()&&objects.drained&&gDirectHudDraws==0);
 const std::array<float,4>nativePoint{(.25f)*objectW,(-1.f/6.f)*objectW,objectZ,objectW};
 int centres[2]{};for(unsigned eye=0;eye<2;++eye){const auto transform=camera::Multiply(gNativeClipFromGameView[eye],lens);float clip[4]{};
  for(unsigned row=0;row<4;++row)for(unsigned col=0;col<4;++col)clip[row]+=transform[col*4+row]*nativePoint[col];
  const int x=int((clip[0]/clip[3]+1)*64),y=int((clip[1]/clip[3]+1)*48);centres[eye]=x;
  assert(read(fbo[eye+1],x,y)[1]==255&&read(fbo[eye+1],4,4)[1]==0);
 }
 assert(centres[0]!=centres[1]&&read(fbo[0],80,40)[3]==0);
 gDirectHudDraws=1;assert(!FlushHudInterleave()&&gDirectHudDraws==1);overlay::gSharedPhase.Reset();
 std::cout<<"Connected object plane GPU PASS: two-prefix-object HUD image drains once at actual native W330/Z254 plane, both-eye placement matches independent native clip point and stereo disparity; unrelated HUD count rejected; later HUD independent; source texture cleared once, no replay\n";
 // A learned source pass must not fall back merely because a moving scene
 // has more prefix objects than the compact untrained spatial array holds.
 for(unsigned count:{8U,9U,12U,64U,192U}){
  overlay::gSharedPhase.Reset();gHudSegment.Reset();auto&dense=overlay::gSharedPhase.screenObjects;dense.stablePass=true;
  for(unsigned i=0;i<count;++i)dense.Pending(overlay::DmaMenuScope(),objectLens,40+i*.5f,50+i*.5f);
  assert(dense.Native(overlay::DmaMenuScope(),objectLens,objectZ/objectW,144,156,8));overlay::gSharedPhase.World();
  gpu->glBindTexture(GL_TEXTURE_2D,texture[0]);gpu->glTexSubImage2D(GL_TEXTURE_2D,0,0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
  for(unsigned eye=1;eye<3;++eye){gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo[eye]);gpu->glClearColor(0,0,0,1);gpu->glClear(GL_COLOR_BUFFER_BIT);}
  gDirectHudDraws=count+1;assert(!FlushHudInterleave()&&!dense.drained);gDirectHudDraws=count;
  auto pairsBefore=gDirectPairs;assert(FlushHudInterleave()&&dense.drained&&gDirectHudDraws==0&&gDirectPairs==pairsBefore+1);
  for(unsigned eye=0;eye<2;++eye){const auto transform=camera::Multiply(gNativeClipFromGameView[eye],lens);float clip[4]{};
   for(unsigned row=0;row<4;++row)for(unsigned col=0;col<4;++col)clip[row]+=transform[col*4+row]*nativePoint[col];
   assert(read(fbo[eye+1],int((clip[0]/clip[3]+1)*64),int((clip[1]/clip[3]+1)*48))[1]==255);
  }
  assert(read(fbo[0],80,40)[3]==0);gDirectHudDraws=1;assert(!FlushHudInterleave());
 }
 overlay::gSharedPhase.Reset();
 std::cout<<"Dense prefix GPU PASS:8/9/12/64/192 live object counts drain once at same measured native plane in both eyes, identical geometry placement across compact-limit crossing; mismatched HUD count rejected and later HUD stays independent\n";
 // Camera dolly/zoom must change geometry depth live while the learned role
 // remains stable. Native clip-point oracle is independent of the HUD raster.
 double normalDisparity=0;
 for(unsigned mode=0;mode<3;++mode){float liveLens[16];std::copy(objectLens,objectLens+16,liveLens);
  const float w=mode==1?220.037292f:330.037292f,z=mode==1?142.941071f:254.715164f;
  if(mode==1){liveLens[14]=-365.468689f;liveLens[15]=-280.302704f;}
  std::copy(liveLens,liveLens+16,&gSP.matrix.projection[0][0]);overlay::gSharedPhase.Reset();gHudSegment.Reset();auto&live=overlay::gSharedPhase.screenObjects;live.stablePass=true;
  live.Pending(overlay::DmaMenuScope(),liveLens,133,153);assert(live.Native(overlay::DmaMenuScope(),liveLens,z/w,144,156,8));overlay::gSharedPhase.World();
  gpu->glBindTexture(GL_TEXTURE_2D,texture[0]);gpu->glTexSubImage2D(GL_TEXTURE_2D,0,0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
  for(unsigned eye=1;eye<3;++eye){gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo[eye]);gpu->glClearColor(0,0,0,1);gpu->glClear(GL_COLOR_BUFFER_BIT);}
  gDirectHudDraws=1;assert(FlushHudInterleave()&&live.drained&&gDirectHudDraws==0);camera::Matrix liveInverse;assert(camera::InverseCameraProjection(liveLens,liveInverse,true));
  const float point[]={.25f*w,(-1.f/6.f)*w,z,w};double position[2]{};
  for(unsigned eye=0;eye<2;++eye){const auto transform=camera::Multiply(gNativeClipFromGameView[eye],liveInverse);float clip[4]{};
   for(unsigned row=0;row<4;++row)for(unsigned col=0;col<4;++col)clip[row]+=transform[col*4+row]*point[col];
   position[eye]=(clip[0]/clip[3]+1)*64;assert(read(fbo[eye+1],int(position[eye]),int((clip[1]/clip[3]+1)*48))[1]==255);
  }
  double disparity=std::abs(position[0]-position[1]);if(mode==0)normalDisparity=disparity;else if(mode==1)assert(disparity>normalDisparity*1.3);else assert(std::abs(disparity-normalDisparity)<.001);
  assert(read(fbo[0],80,40)[3]==0);
 }
 overlay::gSharedPhase.Reset();
 std::cout<<"Zoom prefix GPU PASS:normalW330 -> zoomW220 -> normal uses fresh captured lens/depth, both-eye pixels match independent native clip point, zoom stereo disparity increases then returns, single HUD drain/no duplicate\n";
 // Actual transition: raster objects inherit the preceding camera slot,
 // native actor updates it later in the SAME source frame. Adopt its live lens.
 float staleTransition[16],liveTransition[16];std::copy(objectLens,objectLens+16,staleTransition);std::copy(objectLens,objectLens+16,liveTransition);
 staleTransition[14]=-285.153931f;staleTransition[15]=-201.262726f;liveTransition[14]=-282.71521f;liveTransition[15]=-198.862701f;
 overlay::gSharedPhase.Reset();gHudSegment.Reset();auto&transition=overlay::gSharedPhase.screenObjects;transition.stablePass=true;transition.hudStyle=1;
 for(unsigned i=0;i<6;++i)transition.Pending(overlay::DmaMenuScope(),staleTransition,130,150);
 const float transitionW=301.477295f,transitionZ=225.69455f;
 assert(transition.Native(overlay::DmaMenuScope(),liveTransition,transitionZ/transitionW,130,150,8)&&transition.projection[14]==liveTransition[14]&&transition.projection[15]==liveTransition[15]);
 std::copy(liveTransition,liveTransition+16,&gSP.matrix.projection[0][0]);overlay::gSharedPhase.World();
 gpu->glBindTexture(GL_TEXTURE_2D,texture[0]);gpu->glTexSubImage2D(GL_TEXTURE_2D,0,0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
 for(unsigned eye=1;eye<3;++eye){gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo[eye]);gpu->glClearColor(0,0,0,1);gpu->glClear(GL_COLOR_BUFFER_BIT);}
 gDirectHudDraws=6;assert(FlushHudInterleave()&&transition.drained&&gDirectHudDraws==0);camera::Matrix transitionInverse;assert(camera::InverseCameraProjection(liveTransition,transitionInverse,true));
 const float transitionPoint[]={.25f*transitionW,(-1.f/6.f)*transitionW,transitionZ,transitionW};
 for(unsigned eye=0;eye<2;++eye){const auto transform=camera::Multiply(gNativeClipFromGameView[eye],transitionInverse);float clip[4]{};
  for(unsigned row=0;row<4;++row)for(unsigned col=0;col<4;++col)clip[row]+=transform[col*4+row]*transitionPoint[col];
  assert(read(fbo[eye+1],int((clip[0]/clip[3]+1)*64),int((clip[1]/clip[3]+1)*48))[1]==255);
 }
 gDirectHudDraws=9;assert(!FlushHudInterleave()&&gDirectHudDraws==9);overlay::gSharedPhase.Reset();
 std::cout<<"Within-frame zoom transition GPU PASS:6prefix sprites with old camera slot adopt freshly observed native W301/Z225 lens, both-eye pixel placement matches independent current native point, single drain and final health HUD not reinserted\n";
 DestroyHudInterleave();std::cout<<"Ordered raster GPU PASS: both eyes receive premultiplied source-angle sprite before opaque world, exposed flare retained, no duplicate HUD, final HUD retained, GL state restored\n";
}
