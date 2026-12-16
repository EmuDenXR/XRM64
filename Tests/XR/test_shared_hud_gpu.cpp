#include "RMGXRUniformLocations.h"
#include "RMGXRInspectorRoutes.h"
#include <QGuiApplication>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLExtraFunctions>
#include <QOpenGLShaderProgram>
#include <cassert>
#include "RMGXR2DSemantics.h"
#include "RMGXRNativeOverlayPolicy.h"
#include "fixtures/forced_pixel_hud.h"
#include "fixtures/inset_pixel_panel.h"
#include "fixtures/inset_marker.h"
#include "fixtures/overscan_pixel_panel.h"
#include "fixtures/planar_mini_map.h"
#include "fixtures/planning_canvas.h"
#include "fixtures/readonly_depth_text.h"
#include "fixtures/readonly_primitive_hud.h"
#include "fixtures/local_affine_map.h"
#include "fixtures/primitive_depth_images.h"
#include "fixtures/encoded_vector.h"
#include "fixtures/relief_panel.h"
#include "fixtures/relief_glyph.h"
#include "fixtures/clamped_hud.h"
#include "fixtures/presentation_icons.h"
#include "Graphics/Context.h"
#include <iostream>
#include <vector>
#include "RMGXRDirectProjectionShader.h"
#include "RMGXRNativeHudShader.h"
#include "RMGXRDirectRasterMapping.h"
#include "RMGXRNativeCameraMath.h"
QOpenGLExtraFunctions* gpu=nullptr;
unsigned hudLocationQueries=0;GLuint trackedHudProgram=0;
GLint CountHudLocation(GLuint p,const char*n){if(p==trackedHudProgram)++hudLocationQueries;return gpu->glGetUniformLocation(p,n);}
GLuint gHudFramebuffer=0;
unsigned gHudWidth=128,gHudHeight=96;
uint64_t gDirectHudDraws=0,gDirectSerial=1;
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;
u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace camera=rmgxr::camera;
namespace raster_mapping=rmgxr::raster_mapping;
bool EnsureTargets(bool hud){assert(hud);return true;}
void ResetStereoPass(GLint p){rmgxr::uniform_locations::Local().SetInteger(unsigned(p),rmgxr::uniform_locations::Slot::DirectProjectionEnabled,0,[](unsigned id,const char*n){return gpu->glGetUniformLocation(id,n);},[](int l,int v){gpu->glUniform1i(l,v);});}
#define LOG(...) ((void)0)
#define glGetIntegerv gpu->glGetIntegerv
#define glGetBooleanv gpu->glGetBooleanv
#define glIsEnabled gpu->glIsEnabled
#define glGetUniformLocation CountHudLocation
#define glBindFramebuffer gpu->glBindFramebuffer
#define glViewport gpu->glViewport
#define glDisable gpu->glDisable
#define glEnable gpu->glEnable
#define glDepthMask gpu->glDepthMask
#define glBlendFuncSeparate gpu->glBlendFuncSeparate
#define glScissor gpu->glScissor
#define glUniform4fv gpu->glUniform4fv
#define glUniform1i gpu->glUniform1i
#include "fixtures/uniform_write_bridge.h"
#define glGetFloatv gpu->glGetFloatv
#define glColorMask gpu->glColorMask
#define glClearColor gpu->glClearColor
#define glClearDepth gpu->glClearDepthf
#define glClear gpu->glClear
#include "fixtures/native_hud_draw.h"
#undef glGetFloatv
#undef glColorMask
#undef glClearColor
#undef glClearDepth
#undef glClear
#undef glGetIntegerv
#undef glGetBooleanv
#undef glIsEnabled
#undef glGetUniformLocation
#undef glBindFramebuffer
#undef glViewport
#undef glDisable
#undef glEnable
#undef glDepthMask
#undef glBlendFuncSeparate
#undef glScissor
#undef glUniform4fv
#undef glUniform1i
int main(int argc,char**argv){
 std::cout.setf(std::ios::unitbuf);
 QGuiApplication app(argc,argv);QSurfaceFormat fmt;fmt.setVersion(3,3);fmt.setProfile(QSurfaceFormat::CoreProfile);
 QOffscreenSurface surface;surface.setFormat(fmt);surface.create();QOpenGLContext context;context.setFormat(fmt);
 assert(context.create()&&context.makeCurrent(&surface));gpu=context.extraFunctions();gpu->initializeOpenGLFunctions();
 VI.width=320;VI.height=240;
 _putenv_s("RMG_XR_DIRECT_EYES","1");QOpenGLShaderProgram p;
 const auto vertex=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec2 pos;void main(){gl_Position=vec4((pos-vec2(320.0))/320.0,0,1);}");
 assert(p.addShaderFromSourceCode(QOpenGLShader::Vertex,vertex.c_str()));
 const std::string fragment=R"GLSL(#version 330 core
#define lowp
layout(location=0,index=0)out vec4 fragColor;
layout(location=0,index=1)out vec4 fragColor1;
uniform sampler2D icon;uniform int solid;uniform int sourceCopy;uniform vec4 solidColor;
uniform int uBlendAlphaMode;uniform int uCvgDest;uniform int partialCoverage;
)GLSL"+std::string(rmgxr::hud_shader::Declaration())+R"GLSL(
void main(){
 vec4 clampedColor=solid!=0?solidColor:texture(icon,vec2((gl_FragCoord.x-56.0)/16.0,(gl_FragCoord.y-76.0)/16.0));
 float cvg=partialCoverage!=0?.5:1.0;vec4 lastFragColor=vec4(0.0);
)GLSL"+std::string(rmgxr::hud_shader::Capture())+R"GLSL(
 // Model N64 coverage selection and premultiplied blender output before the
 // actual dual-source ShaderBlenderAlpha implementation extracted from source.
 clampedColor.a=cvg;fragColor=vec4(clampedColor.rgb*rmgxrHudColor.a,1.0);
)GLSL"+R"GLSL(if (uBlendAlphaMode != 2) {
  lowp vec4 srcAlpha = vec4(cvg, cvg, 1.0, 0.0);
  lowp vec4 dstFactorAlpha = vec4(1.0, 1.0, 0.0, 1.0);
  if (uBlendAlphaMode == 0)
    dstFactorAlpha[0] = 0.0;
  fragColor1.a = dstFactorAlpha[uCvgDest];
  fragColor.a = srcAlpha[uCvgDest] + lastFragColor.a * fragColor1.a;
} else fragColor.a = clampedColor.a;
)GLSL"+"if(sourceCopy!=0)fragColor.rgb=rmgxrHudColor.rgb;\n"+std::string(rmgxr::hud_shader::Resolve())+"}\n";
 assert(p.addShaderFromSourceCode(QOpenGLShader::Fragment,fragment.c_str()));assert(p.link()&&p.bind());rmgxr::uniform_locations::Local().Register(p.programId());trackedHudProgram=p.programId();p.setUniformValue("uBlendAlphaMode",0);p.setUniformValue("uCvgDest",0);
 GLuint fbo[2],tex[2];gpu->glGenFramebuffers(2,fbo);gpu->glGenTextures(2,tex);
 for(int i=0;i<2;++i){gpu->glBindTexture(GL_TEXTURE_2D,tex[i]);gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,128,96,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[i]);gpu->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex[i],0);assert(gpu->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
  gpu->glClearColor(0,0,0,0);gpu->glClear(GL_COLOR_BUFFER_BIT);}
 gHudFramebuffer=fbo[0];gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);
 GLuint vao,vbo;gpu->glGenVertexArrays(1,&vao);gpu->glBindVertexArray(vao);gpu->glGenBuffers(1,&vbo);gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);
 GLuint icon=0;gpu->glGenTextures(1,&icon);gpu->glActiveTexture(GL_TEXTURE0);gpu->glBindTexture(GL_TEXTURE_2D,icon);
 std::vector<unsigned char>rgba(16*16*4,0);for(int y=4;y<12;++y)for(int x=4;x<12;++x){auto at=(y*16+x)*4;rgba[at]=255;rgba[at+3]=128;}
 gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,16,16,0,GL_RGBA,GL_UNSIGNED_BYTE,rgba.data());gpu->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);gpu->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);p.setUniformValue("icon",0);
 const float vertices[]={140,10,180,10,140,50,180,50};gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(vertices),vertices,GL_STATIC_DRAW);gpu->glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,0,nullptr);gpu->glEnableVertexAttribArray(0);
 gpu->glViewport(0,0,128,96);gpu->glScissor(0,0,128,96);gpu->glEnable(GL_SCISSOR_TEST);gpu->glEnable(GL_DEPTH_TEST);gpu->glEnable(GL_CULL_FACE);gpu->glDisable(GL_BLEND);gpu->glDepthMask(GL_TRUE);
 gpu->glBlendFuncSeparate(GL_ONE,GL_ZERO,GL_ONE,GL_ZERO);
 std::vector<GLint> targets;
 DrawHud(p.programId(),[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);targets.push_back(f);gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true);
 assert((targets==std::vector<GLint>{GLint(fbo[0]),GLint(fbo[1])})&&gDirectHudDraws==1);
 assert(gpu->glIsEnabled(GL_DEPTH_TEST)&&gpu->glIsEnabled(GL_CULL_FACE)&&gpu->glIsEnabled(GL_SCISSOR_TEST)&&!gpu->glIsEnabled(GL_BLEND));
 GLint value;gpu->glGetIntegerv(GL_BLEND_SRC_RGB,&value);assert(value==GL_ONE);gpu->glGetIntegerv(GL_BLEND_DST_ALPHA,&value);assert(value==GL_ZERO);
 GLboolean mask;gpu->glGetBooleanv(GL_DEPTH_WRITEMASK,&mask);assert(mask);
 GLint viewport[4];gpu->glGetIntegerv(GL_VIEWPORT,viewport);assert(viewport[2]==128&&viewport[3]==96);
 gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);unsigned char pixel[4];gpu->glReadPixels(64,84,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
 assert(pixel[0]>=127&&pixel[0]<=129&&pixel[1]==0&&pixel[2]==0&&pixel[3]>=127&&pixel[3]<=129);
 gpu->glReadPixels(0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[3]==0);
 gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[1]);gpu->glReadPixels(64,84,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[0]==0);
 gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);gpu->glReadPixels(57,77,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[3]==0);

 GLint hudPass=9;gpu->glGetUniformiv(p.programId(),gpu->glGetUniformLocation(p.programId(),"uRMGXRHudPass"),&hudPass);assert(hudPass==0);
 // Two source buffers in one acquired frame must not double alpha.
 ResetHudSourceOwner();gDirectHudDraws=0;++gDirectSerial;
 gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo[0]);gpu->glDisable(GL_SCISSOR_TEST);gpu->glClearColor(0,0,0,0);gpu->glClear(GL_COLOR_BUFFER_BIT);gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo[1]);gpu->glEnable(GL_SCISSOR_TEST);gpu->glScissor(0,0,128,96);gpu->glDisable(GL_BLEND);
 unsigned ownerSourceCalls=0,ownerHudCalls=0;
 auto ownedDraw=[&]{GLint target;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&target);if(target==GLint(fbo[0]))++ownerHudCalls;else ++ownerSourceCalls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);};
 for(unsigned color:{894976U,587776U}){gDP.colorImage.address=color;DrawHud(p.programId(),ownedDraw,false,0,true,false,false,true);assert(gDirectHudDraws==1);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);gpu->glReadPixels(64,84,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[3]>=127&&pixel[3]<=129);}
 DrawHud(p.programId(),ownedDraw,false,0,true,false,false,true);assert(gDirectHudDraws==2);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);gpu->glReadPixels(64,84,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[3]>=190&&pixel[3]<=193);assert(ownerSourceCalls==3&&ownerHudCalls==3);assert(gpu->glIsEnabled(GL_SCISSOR_TEST)&&!gpu->glIsEnabled(GL_BLEND));gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo[1]);
 std::cout<<"HUD source owner GPU PASS: two source buffers retain alpha0.5 instead of0.75; intentional same-source overlap retained, source callbacks once and GL state restored\n";
 // Captured GL_ZERO/GL_ONE RGBA identity blend hides optional vehicle icons
 // in the source. A HUD override previously exposed them at alpha .75 here.
 gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[0]);unsigned char beforeHidden[4]{};
 gpu->glReadPixels(64,84,1,1,GL_RGBA,GL_UNSIGNED_BYTE,beforeHidden);
 gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);gpu->glEnable(GL_BLEND);
 gpu->glBlendEquationSeparate(GL_FUNC_ADD,GL_FUNC_ADD);gpu->glBlendFuncSeparate(GL_ZERO,GL_ONE,GL_ZERO,GL_ONE);
 const auto hudBeforeHidden=gDirectHudDraws;unsigned sourceHiddenCalls=0;
 DrawHud(p.programId(),[&]{GLint target;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&target);assert(target==GLint(fbo[1]));++sourceHiddenCalls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true);
 assert(sourceHiddenCalls==1&&gDirectHudDraws==hudBeforeHidden);
 gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);unsigned char afterHidden[4]{};gpu->glReadPixels(64,84,1,1,GL_RGBA,GL_UNSIGNED_BYTE,afterHidden);
 for(unsigned i=0;i<4;++i)assert(beforeHidden[i]==afterHidden[i]);
 gpu->glGetIntegerv(GL_BLEND_SRC_RGB,&value);assert(value==GL_ZERO);gpu->glGetIntegerv(GL_BLEND_DST_RGB,&value);assert(value==GL_ONE);
 gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[1]);gpu->glDisable(GL_BLEND);gpu->glBlendFuncSeparate(GL_ONE,GL_ZERO,GL_ONE,GL_ZERO);
 std::cout<<"Source identity-blend HUD GPU PASS: original callback once, no HUD callback/count/pixel changes, source blend retained\n";
 auto clear=[&]{gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[0]);gpu->glDisable(GL_SCISSOR_TEST);gpu->glClearColor(0,0,0,0);gpu->glClear(GL_COLOR_BUFFER_BIT);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);};
 auto draw=[&](bool hud){DrawHud(p.programId(),[&]{gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,1,hud);};
 auto read=[&](int x,int y){std::array<unsigned char,4>v{};gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);gpu->glReadPixels(x,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,v.data());return v;};
 // Compare the same pixels using one transfer per rendered image. Synchronous
 // single-pixel reads inside the loops stall the GPU thousands of times.
 auto readFrame=[&]{
  std::vector<std::array<unsigned char,4>> pixels(128*96);
  gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);
  gpu->glReadPixels(0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
  return pixels;
 };
 // Default pass deliberately preserves the original coverage alpha: this is
 // the regression's black rectangle, reproduced with the actual blender code.
 clear();draw(false);assert(read(57,77)[3]==255);
 clear();draw(rmgxr::two_d::NaturalAlpha(rmgxr::two_d::Resolve({0,false,false,false,false,true,false})));assert(read(57,77)[3]==0);assert(read(64,84)[0]>=127&&read(64,84)[0]<=129);
 // Opaque black icon details remain opaque; no RGB color-key removal.
 for(int y=4;y<12;++y)for(int x=4;x<12;++x){auto at=(y*16+x)*4;rgba[at]=0;rgba[at+3]=255;}
 gpu->glBindTexture(GL_TEXTURE_2D,icon);gpu->glTexSubImage2D(GL_TEXTURE_2D,0,0,0,16,16,GL_RGBA,GL_UNSIGNED_BYTE,rgba.data());clear();draw(true);auto black=read(64,84);assert(black[0]==0&&black[3]==255&&read(57,77)[3]==0);
 // The full-screen pause background is authored at alpha 140/255, not 1.
 const float full[]={0,0,320,0,0,240,320,240};gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(full),full,GL_STATIC_DRAW);
 p.setUniformValue("solid",1);gpu->glUniform4f(gpu->glGetUniformLocation(p.programId(),"solidColor"),0,0,0,140.f/255);clear();draw(true);auto shade=read(64,40);assert(shade[0]==0&&shade[3]>=139&&shade[3]<=141);
 gpu->glGetUniformiv(p.programId(),gpu->glGetUniformLocation(p.programId(),"uRMGXRHudPass"),&hudPass);assert(hudPass==0);
 // Bounded authored solid panel: preserve original opacity and transparent outside.
 const bool panel=rmgxr::two_d::TargetGate({320,240,320,false,0,false,false})==rmgxr::two_d::UiGate::Eligible&&rmgxr::two_d::Rect(80,70,240,170,320,240);
 assert(panel);const float panelVertices[]={80,70,240,70,80,170,240,170};gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(panelVertices),panelVertices,GL_STATIC_DRAW);
 clear();draw(rmgxr::two_d::NaturalAlpha(rmgxr::two_d::Resolve({0,false,false,false,false,panel,false})));auto panelPixel=read(64,48);assert(panelPixel[0]==0&&panelPixel[3]>=139&&panelPixel[3]<=141&&read(0,0)[3]==0);
 // Connect the shared classifiers to the actual transparent HUD draw path.
 _putenv_s("RMG_XR_SHARED_2D","1");_putenv_s("RMG_XR_LEGACY_2D","0");
 auto*ortho=&gSP.matrix.projection[0][0];ortho[0]=2.f/319;ortho[5]=-2.f/239;ortho[10]=-1;ortho[12]=-1;ortho[13]=1;ortho[15]=1;
 gSP.geometryMode=0x802205;gDP.otherMode._u64=0x888cff00504240ULL;gDP.colorImage.width=320;gDP.colorImage.address=0x300000;gDP.depthImageAddress=0x350000;
 SPVertex screen[4]{};for(unsigned i=0;i<4;++i){screen[i].x=(i&1)?-.5f:-.8f;screen[i].y=(i&2)?.8f:.5f;screen[i].w=1;}
 struct Params{SPVertex*vertices;unsigned verticesCount;const void*elements=nullptr;unsigned elementsCount=0,elementsType=0x1403;} mesh{screen,4};
 const bool classifiedMesh=rmgxr::overlay::HudTriangles(mesh);assert(classifiedMesh);
 clear();draw(classifiedMesh);assert(read(64,48)[3]>=139&&read(0,0)[3]==0);
 rmgxr::overlay::gSharedPhase.World();const bool pausePlate=rmgxr::overlay::HudFillRect(0,0,320,240);assert(pausePlate);
 gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(full),full,GL_STATIC_DRAW);
 clear();draw(pausePlate);assert(read(0,0)[3]>=139&&read(0,0)[3]<=141);
 std::cout<<"Observed stale-Z pixel mesh and late full Pause panel -> actual DrawHud GPU PASS: natural opacity retained, no opaque backing outside bounded mesh\n";
 // Observed 4x4 colored map marker inherits a perspective world lens.
 VI.width=512;VI.height=240;gDP.colorImage.width=512;gDP.otherMode._u64=0x2c3f0c084001ULL;
 std::fill(ortho,ortho+16,0);ortho[0]=2.4f;ortho[5]=3.3f;ortho[11]=-1;ortho[14]=-100;ortho[15]=4000;
 const bool mapMarker=rmgxr::overlay::HudFillRect(109,37,113,41);assert(mapMarker);
 const float markerVertices[]={109,37,113,37,109,41,113,41};gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(markerVertices),markerVertices,GL_STATIC_DRAW);
 gpu->glUniform4f(gpu->glGetUniformLocation(p.programId(),"solidColor"),168.f/255,28.f/255,28.f/255,1);
 clear();draw(mapMarker);const auto markerPixel=read(27,80);
 assert(std::abs(int(markerPixel[0])-168)<=1&&std::abs(int(markerPixel[1])-28)<=1&&markerPixel[3]==255&&read(0,0)[3]==0);
 VI.width=320;gDP.colorImage.width=320;gDP.otherMode._u64=0x888cff00504240ULL;
 std::cout<<"Late solid raster HUD GPU PASS: captured4x4 marker under stale perspective, source pixel placement/color/opacity retained, outside transparent\n";
 // Local orthographic cursor evidence must survive preceding world Z bits.
 std::fill(ortho,ortho+16,0);ortho[0]=ortho[5]=.0625f;ortho[10]=-.000396728516f;ortho[14]=-.615341187f;ortho[15]=1;
 gSP.viewport.vscale[0]=gSP.viewport.vscale[1]=16;gSP.viewport.vtrans[0]=136;gSP.viewport.vtrans[1]=139;
 gDP.scissor.ulx=120;gDP.scissor.uly=123;gDP.scissor.lrx=152;gDP.scissor.lry=155;gDP.otherMode._u64=0x802c3f00443079ULL;
 const bool cursor=rmgxr::overlay::HudRect(120,123,152,155,true,false,false);assert(cursor);
 const float cursorVertices[]={120,123,152,123,120,155,152,155};gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(cursorVertices),cursorVertices,GL_STATIC_DRAW);
 gpu->glUniform4f(gpu->glGetUniformLocation(p.programId(),"solidColor"),1,1,1,1);gpu->glDisable(GL_SCISSOR_TEST);
 clear();draw(cursor);const auto white=read(54,40);assert(white[0]==255&&white[1]==255&&white[2]==255&&white[3]==255&&read(0,0)[3]==0);
 std::cout<<"Local raster cursor classifier -> actual DrawHud GPU PASS: opaque white cursor in expected screen region; transparent outside; source depth flags retained\n";
 // Explicit XY/Z edits are source pixels even when a former perspective W
 // survives. Exercise the production direct wrapper and actual DrawHud path
 // with the original triangle shader's modify branches/raster normalization.
 VI.width=480;VI.height=240;gDP.colorImage.width=480;gDP.colorImage.address=0x300000;gDP.depthImageAddress=0;
 gSP.geometryMode=0x200004;gDP.otherMode._u64=0x8acef005041c8ULL;
 QOpenGLShaderProgram modified;
 const std::string modifiedVertex=rmgxr::DirectProjectionVertex(R"GLSL(#version 330 core
 layout(location=0)in vec4 aPosition;uniform vec2 aModify;
 void main(){gl_Position=aPosition;
   if(aModify.x!=0.0)gl_Position.xy*=gl_Position.w;
   if(aModify.y!=0.0)gl_Position.z*=gl_Position.w;
   gl_Position.xy-=vec2(320.0)*gl_Position.ww;
   gl_Position.xy/=vec2(320.0);
 }
 )GLSL");
 assert(modified.addShaderFromSourceCode(QOpenGLShader::Vertex,modifiedVertex.c_str()));
 assert(modified.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\n out vec4 c;void main(){c=vec4(1,1,1,1);}"));
 assert(modified.link()&&modified.bind());gpu->glUniform2f(modified.uniformLocation("aModify"),1,1);
 gpu->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,0,nullptr);
 std::vector<unsigned char>previous;
 for(float retainedW:{1.f,500.000488f}){
   SPVertex ui[4]{};float data[16]{};
   for(unsigned i=0;i<4;++i){ui[i].x=(i&1)?360:120;ui[i].y=(i&2)?180:60;ui[i].z=0;ui[i].w=retainedW;ui[i].modify=MODIFY_XY|MODIFY_Z;
     data[4*i]=ui[i].x;data[4*i+1]=ui[i].y;data[4*i+2]=0;data[4*i+3]=retainedW;}
   mesh.vertices=ui;assert(rmgxr::overlay::ModifiedRasterUI(mesh));
   gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(data),data,GL_STREAM_DRAW);clear();
   std::vector<GLint> calls;
   DrawHud(modified.programId(),[&]{GLint target;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&target);calls.push_back(target);gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true);
   assert((calls==std::vector<GLint>{GLint(fbo[0]),GLint(fbo[1])}));
   assert(read(64,48)[3]==255&&read(0,0)[3]==0&&read(31,48)[3]==0&&read(32,48)[3]==255&&read(95,48)[3]==255&&read(96,48)[3]==0);
   std::vector<unsigned char>pixels(128*96*4);gpu->glReadPixels(0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
   if(previous.empty())previous=pixels;else assert(previous==pixels);
 }
 // XYSCREEN-only intro tiles keep W157 and tiny unmodified clip Z.
 VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.otherMode._u64=0x988c7f0f0a703dULL;gSP.geometryMode=8389127;
 gpu->glUniform2f(modified.uniformLocation("aModify"),1,0);
 for(float clipZ:{.153320312f,.134155273f}){
  SPVertex tiles[4]{};float data[16]{};
  for(unsigned i=0;i<4;++i){tiles[i].x=(i&1)?96:32;tiles[i].y=(i&2)?44:12;tiles[i].w=157;tiles[i].z=clipZ;tiles[i].modify=MODIFY_XY;
   data[i*4]=tiles[i].x;data[i*4+1]=tiles[i].y;data[i*4+2]=clipZ;data[i*4+3]=157;}
  u16 tileIndices[]{0,1,2,2,1,3};mesh={tiles,4,tileIndices,6,0x1403};assert(rmgxr::overlay::ModifiedXYQuadUI(mesh));
  gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(data),data,GL_STREAM_DRAW);clear();unsigned callbacks=0;
  DrawHud(modified.programId(),[&]{++callbacks;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true);
  assert(callbacks==2&&read(25,84)[3]==255&&read(0,0)[3]==0&&read(50,84)[3]==0);
  assert(gDP.otherMode.depthCompare&&gDP.otherMode.depthUpdate);
 }
 std::cout<<"XYSCREEN-only quad GPU PASS: captured W157/near Z, upright source pixel placement, source/HUD once, transparent outside\n";
 std::cout<<"Modified raster UI GPU PASS: original XY/Z modify math, retained W500 identical to W1, correct480x240 HUD placement, transparent outside and desktop exactly once\n";
 // Captured arbitrary-unit ortho panels through actual HUD alpha/draw code.
 {
  VI.width=352;VI.height=232;gDP.colorImage.width=352;gDP.colorImage.address=2069504;gDP.depthImageAddress=2238464;
  gSP.geometryMode=2097156;gDP.otherMode._u64=0x888c3f00504341ULL;
  std::fill(ortho,ortho+16,0);ortho[0]=.00016784668f;ortho[5]=.000259399414f;ortho[10]=-.222213745f;ortho[14]=-1.22221375f;ortho[15]=1;
  rmgxr::overlay::gSharedPhase.Reset();rmgxr::overlay::gSharedPhase.Backdrop();
  QOpenGLShaderProgram panels;
  const auto vertex=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;out vec4 panelColor;void main(){gl_Position=aPosition;panelColor=vec4(1,.25,0,(gl_VertexID&1)==0?1:0);}");
  auto fs=fragment;fs.insert(fs.find("uniform sampler2D icon;"),"in vec4 panelColor;\n");
  const auto start=fs.find("vec4 clampedColor=solid");fs.replace(start,fs.find(';',start)-start,"vec4 clampedColor=panelColor");
  assert(panels.addShaderFromSourceCode(QOpenGLShader::Vertex,vertex.c_str()));assert(panels.addShaderFromSourceCode(QOpenGLShader::Fragment,fs.c_str()));assert(panels.link()&&panels.bind());
  panels.setUniformValue("uBlendAlphaMode",0);panels.setUniformValue("uCvgDest",0);
  u16 indices[]{0,1,2,2,1,3};SPVertex pv[4]{};mesh={pv,4,indices,6,0x1403};
  clear();unsigned originals=0,huds=0;
  for(unsigned row=0;row<7;++row){
   float data[16]{};
   for(unsigned i=0;i<4;++i){auto&v=pv[i];v.x=(i&1)?.42817688f:-.98828125f;v.y=((i&2)?-.390136719f:-.522949219f)+row*.166015625f;v.z=-.11114502f;v.w=1;v.a=(i&1)?0:1;
    data[i*4]=v.x;data[i*4+1]=v.y;data[i*4+2]=v.z;data[i*4+3]=v.w;}
   assert(!rmgxr::overlay::PixelUI()&&rmgxr::overlay::OrthoPanelUI(mesh));
   gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(data),data,GL_STREAM_DRAW);gpu->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,0,nullptr);
   DrawHud(panels.programId(),[&]{GLint target;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&target);if(target==GLint(fbo[0]))++huds;else if(target==GLint(fbo[1]))++originals;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},true,0,true);
  }
  assert(originals==7&&huds==7);
  for(unsigned row=0;row<7;++row)for(int x:{8,32,64,84}){
   const int y=int(((-.456542969f+row*.166015625f)+1)*48);auto px=read(x,y);
   const float nx=(x+.5f)/64-1,alpha=1-(nx+.98828125f)/1.41645813f;
   assert(std::abs(int(px[3])-int(std::lround(255*alpha)))<=2&&std::abs(int(px[0])-int(px[3]))<=1&&px[2]==0);
  }
  assert(read(100,26)[3]==0&&read(0,0)[3]==0);
  std::cout<<"Ortho panel GPU PASS: seven captured strip bounds, transparent gradient alpha/colors retained on HUD, source callback once per panel, transparent outside\n";
 }
 // Captured animated portrait: homogeneous orthographic W30, lighting,
 // varying source Z and zero vertex alpha; image opacity comes from texture.
 {
  VI.width=384;VI.height=224;gDP.colorImage.width=384;gDP.colorImage.address=4022272;gDP.depthImageAddress=1015808;
  gDP.otherMode._u64=0x8ac0000552048ULL;gDP.combine.mux=0x3840fe81fffff7fbULL;gSP.geometryMode=0x220404;gSP.texture.on=1;
  std::fill(ortho,ortho+16,0);ortho[0]=.197357178f;ortho[5]=.267852783f;ortho[10]=-.0600585938f;ortho[14]=-30.0600586f;ortho[15]=30;
  rmgxr::overlay::gSharedPhase.Reset();rmgxr::overlay::gSharedPhase.Backdrop();rmgxr::overlay::gSharedPhase.World();
  QOpenGLShaderProgram portrait;
  const auto vs=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;void main(){gl_Position=aPosition;gl_Position.xy=gl_Position.xy*vec2(152,-112)+vec2(152,112)*gl_Position.ww;gl_Position.xy=(gl_Position.xy-vec2(320)*gl_Position.ww)/320.;}");
  assert(portrait.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));assert(portrait.addShaderFromSourceCode(QOpenGLShader::Fragment,fragment.c_str()));assert(portrait.link()&&portrait.bind());
  portrait.setUniformValue("uBlendAlphaMode",0);portrait.setUniformValue("uCvgDest",0);portrait.setUniformValue("solid",1);gpu->glUniform4f(portrait.uniformLocation("solidColor"),.25f,.5f,1,.75f);
  SPVertex pv[4]{};u16 ix[]{0,1,2,2,1,3};mesh={pv,4,ix,6,0x1403};float data[16]{};
  for(unsigned i=0;i<4;++i){pv[i].x=(i&1)?-21.5117874f:-23.2963619f;pv[i].y=(i&2)?21.0253315f:13.2598248f;pv[i].z=(i&1)?-23.1920757f:-24.098875f;pv[i].w=30;pv[i].a=0;data[4*i]=pv[i].x;data[4*i+1]=pv[i].y;data[4*i+2]=pv[i].z;data[4*i+3]=30;}
  assert(!rmgxr::overlay::OrthoPanelUI(mesh)&&rmgxr::overlay::HomogeneousOrthoMeshUI(mesh));
  gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(data),data,GL_STREAM_DRAW);gpu->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,0,nullptr);
  clear();unsigned sources=0,huds=0;
  DrawHud(portrait.programId(),[&]{GLint t;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&t);if(t==GLint(fbo[0]))++huds;else if(t==GLint(fbo[1]))++sources;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true);
  assert(sources==1&&huds==1);
  const float left=(-23.2963619f/30*152+152)/384*128,right=(-21.5117874f/30*152+152)/384*128;
  const float bottom=(1-(13.2598248f/30*-112+112)/224)*96,top=(1-(21.0253315f/30*-112+112)/224)*96;
  const auto framePixels=readFrame();
  unsigned seen=0;for(int y=0;y<96;++y)for(int x=0;x<128;++x){const auto px=framePixels[y*128+x];const bool inside=x+.5f>=left&&x+.5f<right&&y+.5f>=bottom&&y+.5f<top;
   if(inside){assert(std::abs(int(px[0])-48)<=2&&std::abs(int(px[1])-96)<=2&&std::abs(int(px[2])-191)<=2&&std::abs(int(px[3])-191)<=2);++seen;}else assert(px[3]==0);}
  assert(seen>0);
  std::cout<<"Animated homogeneous ortho icon GPU PASS: captured W30/source viewport, variable Z, texture alpha with vertex alpha0, source/HUD once, correct screen footprint and transparent outside\n";
 }
 // Captured late positive-Y quarter-pixel logo with compare-only source Z.
 {
  VI.width=304;VI.height=228;gDP.colorImage.width=304;gDP.colorImage.address=0x300000;gDP.depthImageAddress=0x350000;
  gSP.geometryMode=2098181;gSP.texture.on=1;gDP.otherMode._u64=0x982c3f0c184250ULL;rmgxr::overlay::gSharedPhase.World();
  const float projection[16]={.00163269043f,0,0,0,0,.00218200684f,0,0,0,0,-.0199890137f,0,0,0,0,1};std::copy(projection,projection+16,ortho);
  gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=152;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=114;
  QOpenGLShaderProgram logo;const auto vs=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;void main(){gl_Position=aPosition;gl_Position.xy=gl_Position.xy*vec2(152,-114)+vec2(152,114)*gl_Position.ww;gl_Position.xy=(gl_Position.xy-vec2(320)*gl_Position.ww)/320.;}");
  assert(logo.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));assert(logo.addShaderFromSourceCode(QOpenGLShader::Fragment,fragment.c_str()));assert(logo.link()&&logo.bind());
  logo.setUniformValue("uBlendAlphaMode",0);logo.setUniformValue("uCvgDest",0);logo.setUniformValue("solid",1);gpu->glUniform4f(logo.uniformLocation("solidColor"),1,.5f,0,.75f);
  SPVertex pv[4]{};u16 ix[]{0,1,2,2,1,3};mesh={pv,4,ix,6,0x1403};float data[16]{};
  for(unsigned i=0;i<4;++i){pv[i].x=(i&1)?-.457151324f:-.685727f;pv[i].y=(i&2)?.801404715f:.495925099f;pv[i].z=.199890137f;pv[i].w=1;pv[i].a=1;data[4*i]=pv[i].x;data[4*i+1]=pv[i].y;data[4*i+2]=pv[i].z;data[4*i+3]=1;}
  assert(rmgxr::overlay::HudTriangles(mesh));gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(data),data,GL_STREAM_DRAW);gpu->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,0,nullptr);
  GLuint depth;gpu->glGenRenderbuffers(1,&depth);gpu->glBindRenderbuffer(GL_RENDERBUFFER,depth);gpu->glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,128,96);
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[0]);gpu->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth);assert(gpu->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
  for(float clearDepth:{1.f,.1f}){
   gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[0]);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glClearDepthf(clearDepth);gpu->glClearColor(0,0,0,0);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
   gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);gpu->glViewport(0,0,128,96);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthFunc(GL_LEQUAL);gpu->glDepthMask(GL_FALSE);
   unsigned sources=0,huds=0;DrawHud(logo.programId(),[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);if(f==GLint(fbo[0]))++huds;else if(f==GLint(fbo[1]))++sources;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true,true);assert(sources==1&&huds==1);
   const float left=(-.685727f*152+152)/304*128,right=(-.457151324f*152+152)/304*128;
   const float bottom=(1-(-.495925099f*114+114)/228)*96,top=(1-(-.801404715f*114+114)/228)*96;
   const auto framePixels=readFrame();
   unsigned seen=0;for(int y=0;y<96;++y)for(int x=0;x<128;++x){auto px=framePixels[y*128+x];bool inside=clearDepth>.5f&&x+.5f>=left&&x+.5f<right&&y+.5f>=bottom&&y+.5f<top;if(inside){assert(std::abs(int(px[0])-191)<=2&&std::abs(int(px[3])-191)<=2);++seen;}else assert(px[3]==0);}assert((seen>0)==(clearDepth>.5f));
   GLboolean mask;gpu->glGetBooleanv(GL_DEPTH_WRITEMASK,&mask);assert(!mask&&gpu->glIsEnabled(GL_DEPTH_TEST));
  }
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[0]);gpu->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,0);gpu->glDeleteRenderbuffers(1,&depth);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);gpu->glDepthMask(GL_TRUE);gpu->glEnable(GL_SCISSOR_TEST);
  rmgxr::uniform_locations::Local().Remove(logo.programId());
  std::cout<<"Depth-tested pixel logo GPU PASS: captured source viewport/quad, natural alpha and transparent outside, actual Z compare occlusion/no write, source/HUD once, source depth state restored\n";
 }
 // Captured late authored orthographic panel at a non-VI source viewport.
 {
  VI.width=640;VI.height=358;gDP.colorImage.width=640;gDP.colorImage.address=0x300000;gDP.depthImageAddress=0x350000;
  gSP.geometryMode=2098181;gSP.texture.on=1;gDP.otherMode._u64=0x18ac3f0c184a50ULL;rmgxr::overlay::gSharedPhase.World();
  const float projection[16]={.00624084473f,0,0,0,0,.00833129883f,0,0,0,0,-.000671386719f,0,-.0000610351562f,0,-.346786499f,1};std::copy(projection,projection+16,ortho);
  gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=248.5f;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=184.5f;
  QOpenGLShaderProgram logo;const auto vs=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;void main(){gl_Position=aPosition;gl_Position.xy=gl_Position.xy*vec2(248.5,-184.5)+vec2(248.5,184.5)*gl_Position.ww;gl_Position.xy=(gl_Position.xy-vec2(320)*gl_Position.ww)/320.;}");
  assert(logo.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));assert(logo.addShaderFromSourceCode(QOpenGLShader::Fragment,fragment.c_str()));assert(logo.link()&&logo.bind());
  logo.setUniformValue("uBlendAlphaMode",0);logo.setUniformValue("uCvgDest",0);logo.setUniformValue("solid",1);gpu->glUniform4f(logo.uniformLocation("solidColor"),1,.5f,0,.75f);
  SPVertex pv[4]{};u16 ix[]{0,1,2,2,1,3};mesh={pv,4,ix,6,0x1403};float data[16]{};
  for(unsigned i=0;i<4;++i){pv[i].x=(i&1)?-.486842334f:-.96426177f;pv[i].y=(i&2)?-.679001629f:-.82063216f;pv[i].z=-.883895874f;pv[i].w=1;pv[i].a=1;data[4*i]=pv[i].x;data[4*i+1]=pv[i].y;data[4*i+2]=pv[i].z;data[4*i+3]=1;}
  assert(!rmgxr::overlay::PixelUI()&&rmgxr::overlay::LateOrthoPanelUI(mesh)&&rmgxr::overlay::HudTriangles(mesh));gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(data),data,GL_STREAM_DRAW);gpu->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,0,nullptr);
  GLuint depth;gpu->glGenRenderbuffers(1,&depth);gpu->glBindRenderbuffer(GL_RENDERBUFFER,depth);gpu->glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,128,96);
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[0]);gpu->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth);assert(gpu->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
  for(float clearDepth:{1.f,.01f}){
   gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[0]);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glClearDepthf(clearDepth);gpu->glClearColor(0,0,0,0);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
   gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);gpu->glViewport(0,0,128,96);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthFunc(GL_LEQUAL);gpu->glDepthMask(GL_FALSE);
   unsigned sources=0,huds=0;DrawHud(logo.programId(),[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);if(f==GLint(fbo[0]))++huds;else if(f==GLint(fbo[1]))++sources;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true,true);assert(sources==1&&huds==1);
   const float left=(-.96426177f*248.5f+248.5f)/640*128,right=(-.486842334f*248.5f+248.5f)/640*128;
   const float bottom=(1-(.82063216f*184.5f+184.5f)/358)*96,top=(1-(.679001629f*184.5f+184.5f)/358)*96;
   const auto framePixels=readFrame();
   unsigned seen=0;for(int y=0;y<96;++y)for(int x=0;x<128;++x){auto px=framePixels[y*128+x];bool inside=clearDepth>.5f&&x+.5f>=left&&x+.5f<right&&y+.5f>=bottom&&y+.5f<top;if(inside){assert(std::abs(int(px[0])-191)<=2&&std::abs(int(px[3])-191)<=2);++seen;}else assert(px[3]==0);}assert((seen>0)==(clearDepth>.5f));
   GLboolean mask;gpu->glGetBooleanv(GL_DEPTH_WRITEMASK,&mask);assert(!mask&&gpu->glIsEnabled(GL_DEPTH_TEST));
  }
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[0]);gpu->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,0);gpu->glDeleteRenderbuffers(1,&depth);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);gpu->glDepthMask(GL_TRUE);gpu->glEnable(GL_SCISSOR_TEST);
  rmgxr::uniform_locations::Local().Remove(logo.programId());
  std::cout<<"Late authored ortho panel GPU PASS: captured640x358 VI with497x369 viewport/quad, natural alpha and transparent outside, actual Z compare occlusion/no write, source/HUD once, source depth state restored\n";
 }
 // Captured early depth-writing paper panel shares the text HUD and writes source Z.
 {
  VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=0x300000;gDP.depthImageAddress=0x350000;
  gSP.geometryMode=2229253;gSP.texture.on=1;gDP.otherMode._u64=0x18ac3f0c193078ULL;rmgxr::overlay::gSharedPhase.Reset();
  const float projection[16]={.00624084473f,0,0,0,0,.00833129883f,0,0,0,0,-.000671386719f,0,-.0000610351562f,0,-.346786499f,1};std::copy(projection,projection+16,ortho);
  gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=160.5f;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=120.5f;
  QOpenGLShaderProgram logo;const auto vs=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;void main(){gl_Position=aPosition;gl_Position.xy=gl_Position.xy*vec2(160.5,-120.5)+vec2(160.5,120.5)*gl_Position.ww;gl_Position.xy=(gl_Position.xy-vec2(320)*gl_Position.ww)/320.;}");
  assert(logo.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));assert(logo.addShaderFromSourceCode(QOpenGLShader::Fragment,fragment.c_str()));assert(logo.link()&&logo.bind());
  logo.setUniformValue("uBlendAlphaMode",0);logo.setUniformValue("uCvgDest",0);logo.setUniformValue("solid",1);gpu->glUniform4f(logo.uniformLocation("solidColor"),1,.5f,0,.75f);
  SPVertex pv[4]{};u16 ix[]{0,1,2,2,1,3};mesh={pv,4,ix,6,0x1403};float data[16]{};
  for(unsigned i=0;i<4;++i){pv[i].x=(i&1)?.335383505f:-.291819662f;pv[i].y=(i&2)?.299926758f:.133300781f;pv[i].z=-.35484314f;pv[i].w=1;pv[i].a=1;data[4*i]=pv[i].x;data[4*i+1]=pv[i].y;data[4*i+2]=pv[i].z;data[4*i+3]=1;}
  assert(rmgxr::overlay::EarlyDepthPixelPanelUI(mesh)&&rmgxr::overlay::HudTriangles(mesh));gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(data),data,GL_STREAM_DRAW);gpu->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,0,nullptr);
  GLuint depth;gpu->glGenRenderbuffers(1,&depth);gpu->glBindRenderbuffer(GL_RENDERBUFFER,depth);gpu->glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,128,96);
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[0]);gpu->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth);assert(gpu->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
  for(float clearDepth:{1.f,.1f}){
   gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[0]);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glClearDepthf(clearDepth);gpu->glClearColor(0,0,0,0);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
   gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);gpu->glViewport(0,0,128,96);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthFunc(GL_LEQUAL);gpu->glDepthMask(GL_TRUE);
   unsigned sources=0,huds=0;DrawHud(logo.programId(),[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);if(f==GLint(fbo[0]))++huds;else if(f==GLint(fbo[1]))++sources;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true,true);assert(sources==1&&huds==1);
   const float left=(-.291819662f*160.5f+160.5f)/320*128,right=(.335383505f*160.5f+160.5f)/320*128;
   const float bottom=(1-(-.133300781f*120.5f+120.5f)/240)*96,top=(1-(-.299926758f*120.5f+120.5f)/240)*96;
   const auto framePixels=readFrame();
   unsigned seen=0;for(int y=0;y<96;++y)for(int x=0;x<128;++x){auto px=framePixels[y*128+x];bool inside=clearDepth>.5f&&x+.5f>=left&&x+.5f<right&&y+.5f>=bottom&&y+.5f<top;if(inside){assert(std::abs(int(px[0])-191)<=2&&std::abs(int(px[3])-191)<=2);++seen;}else assert(px[3]==0);}assert((seen>0)==(clearDepth>.5f));
   float stored=0;gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);gpu->glReadPixels(int((left+right)*.5f),int((bottom+top)*.5f),1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&stored);assert(std::abs(stored-(clearDepth>.5f?(-.35484314f*.5f+.5f):clearDepth))<.00001f);
   GLboolean mask;gpu->glGetBooleanv(GL_DEPTH_WRITEMASK,&mask);assert(mask&&gpu->glIsEnabled(GL_DEPTH_TEST));
  }
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[0]);gpu->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,0);gpu->glDeleteRenderbuffers(1,&depth);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);gpu->glDepthMask(GL_TRUE);gpu->glEnable(GL_SCISSOR_TEST);
  rmgxr::uniform_locations::Local().Remove(logo.programId());
  std::cout<<"Depth-writing paper UI GPU PASS: captured source viewport/quad, natural alpha and transparent outside, actual Z compare/write and occlusion, source/HUD once, source depth state restored\n";
 }
 // Captured scrolling title sky crosses the viewport edge before source clipping.
 {
  VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=0x300000;gDP.depthImageAddress=0x350000;
  gSP.geometryMode=2097669;gSP.texture.on=1;gDP.otherMode._u64=0x8acff00553078ULL;rmgxr::overlay::gSharedPhase.Reset();
  const float projection[16]={.00624084473f,0,0,0,0,.00833129883f,0,0,0,0,-.00221252441f,0,0,0,-.114883423f,.999893188f};std::copy(projection,projection+16,ortho);
  gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=160.0f;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=120.0f;
  QOpenGLShaderProgram logo;const auto vs=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;void main(){gl_Position=aPosition;gl_Position.xy=gl_Position.xy*vec2(160.0,-120.0)+vec2(160.0,120.0)*gl_Position.ww;gl_Position.xy=(gl_Position.xy-vec2(320)*gl_Position.ww)/320.;}");
  assert(logo.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));assert(logo.addShaderFromSourceCode(QOpenGLShader::Fragment,fragment.c_str()));assert(logo.link()&&logo.bind());
  logo.setUniformValue("uBlendAlphaMode",0);logo.setUniformValue("uCvgDest",0);logo.setUniformValue("solid",1);gpu->glUniform4f(logo.uniformLocation("solidColor"),1,.5f,0,.75f);
  SPVertex pv[4]{};u16 ix[]{0,1,2,2,1,3};mesh={pv,4,ix,6,0x1403};float data[16]{};
  for(unsigned i=0;i<4;++i){pv[i].x=(i&1)?1.39794922f:-.599121094f;pv[i].y=(i&2)?.999755859f:.899780273f;pv[i].z=-.291885376f;pv[i].w=.999893188f;pv[i].a=1;data[4*i]=pv[i].x;data[4*i+1]=pv[i].y;data[4*i+2]=pv[i].z;data[4*i+3]=pv[i].w;}
  for(unsigned k=0;k<16;++k)(&gSP.matrix.modelView[0][0][0])[k]=k%5==0?1:0;assert(rmgxr::overlay::EarlyDepthPixelPanelUI(mesh)&&rmgxr::overlay::HudTriangles(mesh));gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(data),data,GL_STREAM_DRAW);gpu->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,0,nullptr);
  GLuint depth;gpu->glGenRenderbuffers(1,&depth);gpu->glBindRenderbuffer(GL_RENDERBUFFER,depth);gpu->glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,128,96);
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[0]);gpu->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth);assert(gpu->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
  for(float clearDepth:{1.f,.1f}){
   gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[0]);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glClearDepthf(clearDepth);gpu->glClearColor(0,0,0,0);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
   gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);gpu->glViewport(0,0,128,96);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthFunc(GL_LEQUAL);gpu->glDepthMask(GL_TRUE);
   unsigned sources=0,huds=0;DrawHud(logo.programId(),[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);if(f==GLint(fbo[0]))++huds;else if(f==GLint(fbo[1]))++sources;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true,true);assert(sources==1&&huds==1);
   const float left=((-.599121094f/.999893188f)*160.0f+160.0f)/320*128,right=((1.39794922f/.999893188f)*160.0f+160.0f)/320*128;
   const float bottom=(1-((-.899780273f/.999893188f)*120.0f+120.0f)/240)*96,top=(1-((-.999755859f/.999893188f)*120.0f+120.0f)/240)*96;
   const auto framePixels=readFrame();
   unsigned seen=0;for(int y=0;y<96;++y)for(int x=0;x<128;++x){auto px=framePixels[y*128+x];bool inside=clearDepth>.5f&&x+.5f>=left&&x+.5f<right&&y+.5f>=bottom&&y+.5f<top;if(inside){assert(std::abs(int(px[0])-191)<=2&&std::abs(int(px[3])-191)<=2);++seen;}else assert(px[3]==0);}assert((seen>0)==(clearDepth>.5f));
   float stored=0;gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);gpu->glReadPixels(int((left+std::min(right,128.f))*.5f),int((bottom+top)*.5f),1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&stored);assert(std::abs(stored-(clearDepth>.5f?(-.291885376f/.999893188f*.5f+.5f):clearDepth))<.00001f);
   GLboolean mask;gpu->glGetBooleanv(GL_DEPTH_WRITEMASK,&mask);assert(mask&&gpu->glIsEnabled(GL_DEPTH_TEST));
  }
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[0]);gpu->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,0);gpu->glDeleteRenderbuffers(1,&depth);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);gpu->glDepthMask(GL_TRUE);gpu->glEnable(GL_SCISSOR_TEST);
  rmgxr::uniform_locations::Local().Remove(logo.programId());
  std::cout<<"Scrolling ortho UI GPU PASS: captured offscreen sky strip clipped at the original source edge, natural alpha and transparent outside, actual Z compare/write and occlusion, source/HUD once, source depth state restored\n";
 }
 // Captured HUD map authored at304x230 while the VI row stride is320.
 {
  VI.width=320;VI.height=228;gDP.colorImage.width=320;gDP.colorImage.address=0x300000;gDP.depthImageAddress=0x350000;
  gSP.geometryMode=516;gSP.texture.on=1;gDP.otherMode._u64=0x82c3f00504240ULL;rmgxr::overlay::gSharedPhase.World();
  const float projection[16]={.00657653809f,0,0,0,0,-.00868225098f,0,0,0,0,-.000991821289f,0,-1,1,0,1};std::copy(projection,projection+16,ortho);
  gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=152.f;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=115.f;
  gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=304;gDP.scissor.lry=230;
  QOpenGLShaderProgram logo;const auto vs=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;void main(){gl_Position=aPosition;gl_Position.xy=gl_Position.xy*vec2(152,-115)+vec2(152,115)*gl_Position.ww;gl_Position.xy=(gl_Position.xy-vec2(320)*gl_Position.ww)/320.;}");
  assert(logo.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));assert(logo.addShaderFromSourceCode(QOpenGLShader::Fragment,fragment.c_str()));assert(logo.link()&&logo.bind());
  logo.setUniformValue("uBlendAlphaMode",0);logo.setUniformValue("uCvgDest",0);logo.setUniformValue("solid",1);gpu->glUniform4f(logo.uniformLocation("solidColor"),1,.5f,0,.75f);
  SPVertex pv[4]{};u16 ix[]{0,1,2,2,1,3};mesh={pv,4,ix,6,0x1403};float data[16]{};
  for(unsigned i=0;i<4;++i){pv[i].x=(i&1)?.925658822f:.494140983f;pv[i].y=(i&2)?.902835488f:.333126396f;pv[i].z=.000991821289f;pv[i].w=1;pv[i].a=1;data[4*i]=pv[i].x;data[4*i+1]=pv[i].y;data[4*i+2]=pv[i].z;data[4*i+3]=1;}
  assert(!rmgxr::overlay::PixelUI()&&rmgxr::overlay::ViewportPixelPanelUI(mesh)&&rmgxr::overlay::HudTriangles(mesh));gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(data),data,GL_STREAM_DRAW);gpu->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,0,nullptr);
  GLuint depth;gpu->glGenRenderbuffers(1,&depth);gpu->glBindRenderbuffer(GL_RENDERBUFFER,depth);gpu->glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,128,96);
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[0]);gpu->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth);assert(gpu->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
  for(float clearDepth:{1.f,.01f}){
   gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[0]);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glClearDepthf(clearDepth);gpu->glClearColor(0,0,0,0);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
   gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);gpu->glViewport(0,0,128,96);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthFunc(GL_LEQUAL);gpu->glDepthMask(GL_FALSE);
   unsigned sources=0,huds=0;DrawHud(logo.programId(),[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);if(f==GLint(fbo[0]))++huds;else if(f==GLint(fbo[1]))++sources;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true,false);assert(sources==1&&huds==1);
   const float left=(.494140983f*152.f+152.f)/320*128,right=(.925658822f*152.f+152.f)/320*128;
   const float bottom=(1-(-.333126396f*115.f+115.f)/228)*96,top=(1-(-.902835488f*115.f+115.f)/228)*96;
   const auto framePixels=readFrame();
   unsigned seen=0;for(int y=0;y<96;++y)for(int x=0;x<128;++x){auto px=framePixels[y*128+x];bool inside=x+.5f>=left&&x+.5f<right&&y+.5f>=bottom&&y+.5f<top;if(inside){assert(std::abs(int(px[0])-191)<=2&&std::abs(int(px[3])-191)<=2);++seen;}else assert(px[3]==0);}assert(seen>0);
   GLboolean mask;gpu->glGetBooleanv(GL_DEPTH_WRITEMASK,&mask);assert(!mask&&gpu->glIsEnabled(GL_DEPTH_TEST));
  }
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[0]);gpu->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,0);gpu->glDeleteRenderbuffers(1,&depth);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);gpu->glDepthMask(GL_TRUE);gpu->glEnable(GL_SCISSOR_TEST);
  rmgxr::uniform_locations::Local().Remove(logo.programId());
  std::cout<<"Viewport pixel HUD GPU PASS: captured320x228 VI with304x230 viewport/quad, natural alpha and transparent outside, HUD independent from source Z, no depth writes, source/HUD once, source depth state restored\n";
 }
 // Captured rotating minimap: pixel placement must retain its source rotation.
 {
  VI.width=320;VI.height=228;gDP.colorImage.width=320;gDP.colorImage.address=0x300000;gDP.depthImageAddress=0x350000;
  gSP.geometryMode=516;gSP.texture.on=1;gDP.otherMode._u64=0x82c3f00504240ULL;rmgxr::overlay::gSharedPhase.World();
  const float projection[16]={.00657653809f,0,0,0,0,-.00868225098f,0,0,0,0,-.000991821289f,0,-1,1,0,1};std::copy(projection,projection+16,ortho);
  gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=152.f;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=115.f;
  gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=304;gDP.scissor.lry=230;
  QOpenGLShaderProgram logo;const auto vs=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;void main(){gl_Position=aPosition;gl_Position.xy=gl_Position.xy*vec2(152,-115)+vec2(152,115)*gl_Position.ww;gl_Position.xy=(gl_Position.xy-vec2(320)*gl_Position.ww)/320.;}");
  assert(logo.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));assert(logo.addShaderFromSourceCode(QOpenGLShader::Fragment,fragment.c_str()));assert(logo.link()&&logo.bind());
  logo.setUniformValue("uBlendAlphaMode",0);logo.setUniformValue("uCvgDest",0);logo.setUniformValue("solid",1);gpu->glUniform4f(logo.uniformLocation("solidColor"),1,.5f,0,.75f);
  SPVertex pv[4]{};u16 ix[]{0,1,2,2,1,3};mesh={pv,4,ix,6,0x1403};float data[16]{};
  for(unsigned i=0;i<4;++i){const float x=(i&1)?24.f:-24.f,y=(i&2)?24.f:-24.f;pv[i].x=0.000835514162f*x+(-0.00652254978f)*y+0.709899902f;pv[i].y=(-0.00861150585f)*x+(-0.00110303378f)*y+0.617980957f;pv[i].z=.000991821289f;pv[i].w=1;pv[i].a=1;data[4*i]=pv[i].x;data[4*i+1]=pv[i].y;data[4*i+2]=pv[i].z;data[4*i+3]=1;}
  assert(!rmgxr::overlay::OrthoPanelVertices(mesh)&&!rmgxr::overlay::PixelUI()&&rmgxr::overlay::ViewportPixelPanelUI(mesh)&&rmgxr::overlay::HudTriangles(mesh));gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(data),data,GL_STREAM_DRAW);gpu->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,0,nullptr);
  GLuint depth;gpu->glGenRenderbuffers(1,&depth);gpu->glBindRenderbuffer(GL_RENDERBUFFER,depth);gpu->glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,128,96);
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[0]);gpu->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth);assert(gpu->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
  for(float clearDepth:{1.f,.01f}){
   gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[0]);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glClearDepthf(clearDepth);gpu->glClearColor(0,0,0,0);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
   gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);gpu->glViewport(0,0,128,96);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthFunc(GL_LEQUAL);gpu->glDepthMask(GL_FALSE);
   unsigned sources=0,huds=0;DrawHud(logo.programId(),[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);if(f==GLint(fbo[0]))++huds;else if(f==GLint(fbo[1]))++sources;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true,false);assert(sources==1&&huds==1);
   float xy[4][2]{};for(unsigned i=0;i<4;++i){xy[i][0]=(pv[i].x*152+152)/320*128;xy[i][1]=(1-(-pv[i].y*115+115)/228)*96;}
   const auto inside=[&](float x,float y,unsigned a,unsigned b,unsigned c){const auto cross=[&](unsigned i,unsigned j){return (xy[j][0]-xy[i][0])*(y-xy[i][1])-(xy[j][1]-xy[i][1])*(x-xy[i][0]);};const float u=cross(a,b),v=cross(b,c),w=cross(c,a);return (u>=0&&v>=0&&w>=0)||(u<=0&&v<=0&&w<=0);};
   const auto framePixels=readFrame();
   unsigned seen=0;for(int y=0;y<96;++y)for(int x=0;x<128;++x){auto px=framePixels[y*128+x];bool visible=inside(x+.5f,y+.5f,0,1,2)||inside(x+.5f,y+.5f,2,1,3);if(visible){assert(std::abs(int(px[0])-191)<=2&&std::abs(int(px[3])-191)<=2);++seen;}else assert(px[3]==0);}assert(seen>0);
   GLboolean mask;gpu->glGetBooleanv(GL_DEPTH_WRITEMASK,&mask);assert(!mask&&gpu->glIsEnabled(GL_DEPTH_TEST));
  }
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[0]);gpu->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,0);gpu->glDeleteRenderbuffers(1,&depth);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);gpu->glDepthMask(GL_TRUE);gpu->glEnable(GL_SCISSOR_TEST);
  rmgxr::uniform_locations::Local().Remove(logo.programId());
  std::cout<<"Rotated viewport HUD GPU PASS: captured minimap camera/rotation at304x230 source viewport, natural alpha and transparent outside, HUD independent from source Z, no depth writes, source/HUD once, source depth state restored\n";
 }
 // Captured depthless perspective sprite composition: share text/raster HUD.
 {
  const auto savedSP=gSP;const auto savedDP=gDP;const auto savedVI=VI;const auto savedPhase=rmgxr::overlay::gSharedPhase;
  VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=4040704;gDP.depthImageAddress=0;gSP.texture.on=1;gSP.geometryMode=524805;gDP.otherMode._u64=0x888cff00504241ULL;
  gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=320;gDP.scissor.lry=240;gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=160;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=120;
  const float projection[]={2.80604553f,0,0,0,0,3.73204041f,0,0,0,0,-1.03173828f,-1,0,0,-130.031754f,0};std::copy(projection,projection+16,&gSP.matrix.projection[0][0]);rmgxr::overlay::gSharedPhase.Reset();rmgxr::overlay::gSharedPhase.Backdrop();
  QOpenGLShaderProgram actor;const auto vs=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;void main(){gl_Position=aPosition;gl_Position.xy=gl_Position.xy*vec2(160,-120)+vec2(160,120)*gl_Position.ww;gl_Position.xy=(gl_Position.xy-vec2(320)*gl_Position.ww)/320.;}");
  assert(actor.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));assert(actor.addShaderFromSourceCode(QOpenGLShader::Fragment,fragment.c_str()));assert(actor.link()&&actor.bind());actor.setUniformValue("uBlendAlphaMode",0);actor.setUniformValue("uCvgDest",0);actor.setUniformValue("solid",1);
  SPVertex v[4]{};u16 ix[]{0,1,2,2,1,3};mesh={v,4,ix,6,0x1403};float data[16]{};
  const auto upload=[&](bool foreground){for(unsigned i=0;i<4;++i){v[i].x=(i&1)?(foreground?-314.2771f:-134.690186f):-493.864014f;v[i].y=(i&2)?447.844849f:268.706909f;v[i].z=480.757324f;v[i].w=592;v[i].a=1;data[4*i]=v[i].x;data[4*i+1]=v[i].y;data[4*i+2]=v[i].z;data[4*i+3]=v[i].w;}gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(data),data,GL_STREAM_DRAW);gpu->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,0,nullptr);};
  upload(false);assert(rmgxr::overlay::ScreenSpriteCanvasUI(mesh)&&rmgxr::overlay::HudTriangles(mesh));
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[0]);gpu->glDisable(GL_SCISSOR_TEST);gpu->glClearColor(0,0,0,0);gpu->glClear(GL_COLOR_BUFFER_BIT);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);gpu->glViewport(0,0,128,96);gpu->glDisable(GL_DEPTH_TEST);
  unsigned sources=0,huds=0;const auto draw=[&]{GLint fb;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&fb);if(fb==GLint(fbo[0]))++huds;else ++sources;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);};
  gpu->glUniform4f(actor.uniformLocation("solidColor"),1,0,0,1);DrawHud(actor.programId(),draw,false,0,true,false);
  gDP.otherMode._u64=0xa0acff00000001ULL;assert(rmgxr::overlay::HudRect(46,84,78,116,true,false,false)&&!rmgxr::overlay::SharedBackdrop(46,84,78,116,true,false,false));
  upload(true);gpu->glUniform4f(actor.uniformLocation("solidColor"),0,0,1,1);DrawHud(actor.programId(),draw,false,0,true,false);
  assert(sources==2&&huds==2);auto front=read(20,77),character=read(39,77),outside=read(0,0);assert(front[2]>250&&front[0]==0&&character[0]>250&&character[2]==0&&outside[3]==0);
  rmgxr::uniform_locations::Local().Remove(actor.programId());gSP=savedSP;gDP=savedDP;VI=savedVI;rmgxr::overlay::gSharedPhase=savedPhase;
  std::cout<<"Screen sprite composition GPU PASS: captured perspective sprite clip/W, source position and natural alpha, subsequent foreground stays same layer/painter order, original twice for2draws, transparent outside\n";
 }
 // COPY-proved raster stage with an offscreen first sprite, no backdrop role.
 {
  const auto savedSP=gSP;const auto savedDP=gDP;const auto savedVI=VI;const auto savedPhase=rmgxr::overlay::gSharedPhase;
  VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=4040704;gDP.depthImageAddress=0;gSP.texture.on=1;gSP.geometryMode=524805;gDP.otherMode._u64=0x888cff00504241ULL;
  gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=320;gDP.scissor.lry=240;gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=160;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=120;
  const float projection[]={2.80604553f,0,0,0,0,3.73204041f,0,0,0,0,-1.03173828f,-1,0,0,-130.031754f,0};std::copy(projection,projection+16,&gSP.matrix.projection[0][0]);rmgxr::overlay::gSharedPhase.Reset();gDP.otherMode._u64=0x20acff00000001ULL;
  for(unsigned y=0;y<7;++y)for(unsigned x=0;x<10;++x)rmgxr::overlay::ObserveSpriteRasterCanvas(10+x*32,20+y*32,42+x*32,52+y*32,true,false);
  assert(rmgxr::overlay::SpriteRasterCanvasActive());gDP.otherMode._u64=0x888cff00504241ULL;
  QOpenGLShaderProgram actor;const auto vs=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;void main(){gl_Position=aPosition;gl_Position.xy=gl_Position.xy*vec2(160,-120)+vec2(160,120)*gl_Position.ww;gl_Position.xy=(gl_Position.xy-vec2(320)*gl_Position.ww)/320.;}");
  assert(actor.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));assert(actor.addShaderFromSourceCode(QOpenGLShader::Fragment,fragment.c_str()));assert(actor.link()&&actor.bind());actor.setUniformValue("uBlendAlphaMode",0);actor.setUniformValue("uCvgDest",0);actor.setUniformValue("solid",1);
  SPVertex v[4]{};u16 ix[]{0,1,2,2,1,3};mesh={v,4,ix,6,0x1403};float data[16]{};
  const auto upload=[&](bool foreground){for(unsigned i=0;i<4;++i){v[i].x=(i&1)?(foreground?-314.2771f:-134.690186f):-493.864014f;v[i].y=(i&2)?447.844849f:268.706909f;v[i].z=480.757324f;v[i].w=592;v[i].a=1;data[4*i]=v[i].x;data[4*i+1]=v[i].y;data[4*i+2]=v[i].z;data[4*i+3]=v[i].w;}gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(data),data,GL_STREAM_DRAW);gpu->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,0,nullptr);};
  upload(false);for(auto&point:v){point.x+=point.w*3;}assert(rmgxr::overlay::ScreenSpriteCanvasUI(mesh));upload(false);
  assert(rmgxr::overlay::ScreenSpriteCanvasUI(mesh)&&rmgxr::overlay::HudTriangles(mesh));
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[0]);gpu->glDisable(GL_SCISSOR_TEST);gpu->glClearColor(0,0,0,0);gpu->glClear(GL_COLOR_BUFFER_BIT);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);gpu->glViewport(0,0,128,96);gpu->glDisable(GL_DEPTH_TEST);
  unsigned sources=0,huds=0;const auto draw=[&]{GLint fb;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&fb);if(fb==GLint(fbo[0]))++huds;else ++sources;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);};
  gpu->glUniform4f(actor.uniformLocation("solidColor"),1,0,0,1);DrawHud(actor.programId(),draw,false,0,true,false);
  gDP.otherMode._u64=0xa0acff00000001ULL;assert(rmgxr::overlay::HudRect(46,84,78,116,true,false,false)&&!rmgxr::overlay::SharedBackdrop(46,84,78,116,true,false,false));
  upload(true);gpu->glUniform4f(actor.uniformLocation("solidColor"),0,0,1,1);DrawHud(actor.programId(),draw,false,0,true,false);
  assert(sources==2&&huds==2);auto front=read(20,77),character=read(39,77),outside=read(0,0);assert(front[2]>250&&front[0]==0&&character[0]>250&&character[2]==0&&outside[3]==0);
  rmgxr::uniform_locations::Local().Remove(actor.programId());gSP=savedSP;gDP=savedDP;VI=savedVI;rmgxr::overlay::gSharedPhase=savedPhase;
  std::cout<<"COPY raster sprite composition GPU PASS: offscreen first quad retained stage, captured perspective sprite clip/W, source position and natural alpha, subsequent foreground stays same layer/painter order, original twice for2draws, transparent outside\n";
 }
 // Ordinary pixel-texrect raster stage with an offscreen first sprite, no backdrop role.
 {
  const auto savedSP=gSP;const auto savedDP=gDP;const auto savedVI=VI;const auto savedPhase=rmgxr::overlay::gSharedPhase;
  VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=4040704;gDP.depthImageAddress=0;gSP.texture.on=1;gSP.geometryMode=524805;gDP.otherMode._u64=0x888cff00504241ULL;
  gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=320;gDP.scissor.lry=240;gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=160;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=120;
  const float projection[]={2.80604553f,0,0,0,0,3.73204041f,0,0,0,0,-1.03173828f,-1,0,0,-130.031754f,0};std::copy(projection,projection+16,&gSP.matrix.projection[0][0]);rmgxr::overlay::gSharedPhase.Reset();gDP.otherMode._u64=0x20acff00000001ULL;
  const float pixelProjection[]={.00624084473f,0,0,0,0,.00833129883f,0,0,0,0,-.001953125f,0,0,0,0,1};std::copy(pixelProjection,pixelProjection+16,&gSP.matrix.projection[0][0]);gDP.otherMode._u64=0x80acff00504241ULL;
rmgxr::overlay::ObserveSpriteRasterCanvas(14.0f,20.0f,46.0f,52.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(46.0f,20.0f,78.0f,52.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(78.0f,20.0f,110.0f,52.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(110.0f,20.0f,142.0f,52.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(142.0f,20.0f,174.0f,52.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(174.0f,20.0f,206.0f,52.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(206.0f,20.0f,238.0f,52.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(238.0f,20.0f,270.0f,52.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(270.0f,20.0f,302.0f,52.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(302.0f,20.0f,334.0f,52.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(14.0f,52.0f,46.0f,84.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(46.0f,52.0f,78.0f,84.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(78.0f,52.0f,110.0f,84.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(110.0f,52.0f,142.0f,84.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(142.0f,52.0f,174.0f,84.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(174.0f,52.0f,206.0f,84.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(206.0f,52.0f,238.0f,84.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(238.0f,52.0f,270.0f,84.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(270.0f,52.0f,302.0f,84.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(302.0f,52.0f,334.0f,84.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(14.0f,84.0f,46.0f,116.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(46.0f,84.0f,78.0f,116.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(78.0f,84.0f,110.0f,116.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(110.0f,84.0f,142.0f,116.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(142.0f,84.0f,174.0f,116.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(174.0f,84.0f,206.0f,116.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(206.0f,84.0f,238.0f,116.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(238.0f,84.0f,270.0f,116.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(270.0f,84.0f,302.0f,116.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(302.0f,84.0f,334.0f,116.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(14.0f,116.0f,46.0f,148.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(46.0f,116.0f,78.0f,148.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(78.0f,116.0f,110.0f,148.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(110.0f,116.0f,142.0f,148.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(142.0f,116.0f,174.0f,148.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(174.0f,116.0f,206.0f,148.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(206.0f,116.0f,238.0f,148.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(238.0f,116.0f,270.0f,148.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(270.0f,116.0f,302.0f,148.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(302.0f,116.0f,334.0f,148.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(14.0f,148.0f,46.0f,180.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(46.0f,148.0f,78.0f,180.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(78.0f,148.0f,110.0f,180.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(110.0f,148.0f,142.0f,180.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(142.0f,148.0f,174.0f,180.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(174.0f,148.0f,206.0f,180.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(206.0f,148.0f,238.0f,180.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(238.0f,148.0f,270.0f,180.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(270.0f,148.0f,302.0f,180.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(302.0f,148.0f,334.0f,180.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(14.0f,180.0f,46.0f,212.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(46.0f,180.0f,78.0f,212.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(78.0f,180.0f,110.0f,212.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(110.0f,180.0f,142.0f,212.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(142.0f,180.0f,174.0f,212.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(174.0f,180.0f,206.0f,212.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(206.0f,180.0f,238.0f,212.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(238.0f,180.0f,270.0f,212.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(270.0f,180.0f,302.0f,212.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(302.0f,180.0f,334.0f,212.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(14.0f,212.0f,46.0f,244.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(46.0f,212.0f,78.0f,244.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(78.0f,212.0f,110.0f,244.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(110.0f,212.0f,142.0f,244.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(142.0f,212.0f,174.0f,244.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(174.0f,212.0f,206.0f,244.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(206.0f,212.0f,238.0f,244.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(238.0f,212.0f,270.0f,244.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(270.0f,212.0f,302.0f,244.0f,true,false);
rmgxr::overlay::ObserveSpriteRasterCanvas(302.0f,212.0f,334.0f,244.0f,true,false);
std::copy(projection,projection+16,&gSP.matrix.projection[0][0]);
  assert(rmgxr::overlay::SpriteRasterCanvasActive());gDP.otherMode._u64=0x888cff00504241ULL;
  QOpenGLShaderProgram actor;const auto vs=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;void main(){gl_Position=aPosition;gl_Position.xy=gl_Position.xy*vec2(160,-120)+vec2(160,120)*gl_Position.ww;gl_Position.xy=(gl_Position.xy-vec2(320)*gl_Position.ww)/320.;}");
  assert(actor.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));assert(actor.addShaderFromSourceCode(QOpenGLShader::Fragment,fragment.c_str()));assert(actor.link()&&actor.bind());actor.setUniformValue("uBlendAlphaMode",0);actor.setUniformValue("uCvgDest",0);actor.setUniformValue("solid",1);
  SPVertex v[4]{};u16 ix[]{0,1,2,2,1,3};mesh={v,4,ix,6,0x1403};float data[16]{};
  const auto upload=[&](bool foreground){for(unsigned i=0;i<4;++i){v[i].x=(i&1)?(foreground?-314.2771f:-134.690186f):-493.864014f;v[i].y=(i&2)?447.844849f:268.706909f;v[i].z=480.757324f;v[i].w=592;v[i].a=1;data[4*i]=v[i].x;data[4*i+1]=v[i].y;data[4*i+2]=v[i].z;data[4*i+3]=v[i].w;}gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(data),data,GL_STREAM_DRAW);gpu->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,0,nullptr);};
  upload(false);for(auto&point:v){point.x+=point.w*3;}assert(rmgxr::overlay::ScreenSpriteCanvasUI(mesh));upload(false);
  assert(rmgxr::overlay::ScreenSpriteCanvasUI(mesh)&&rmgxr::overlay::HudTriangles(mesh));
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[0]);gpu->glDisable(GL_SCISSOR_TEST);gpu->glClearColor(0,0,0,0);gpu->glClear(GL_COLOR_BUFFER_BIT);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);gpu->glViewport(0,0,128,96);gpu->glDisable(GL_DEPTH_TEST);
  unsigned sources=0,huds=0;const auto draw=[&]{GLint fb;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&fb);if(fb==GLint(fbo[0]))++huds;else ++sources;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);};
  gpu->glUniform4f(actor.uniformLocation("solidColor"),1,0,0,1);DrawHud(actor.programId(),draw,false,0,true,false);
  gDP.otherMode._u64=0xa0acff00000001ULL;assert(rmgxr::overlay::HudRect(46,84,78,116,true,false,false)&&!rmgxr::overlay::SharedBackdrop(46,84,78,116,true,false,false));
  upload(true);gpu->glUniform4f(actor.uniformLocation("solidColor"),0,0,1,1);DrawHud(actor.programId(),draw,false,0,true,false);
  assert(sources==2&&huds==2);auto front=read(20,77),character=read(39,77),outside=read(0,0);assert(front[2]>250&&front[0]==0&&character[0]>250&&character[2]==0&&outside[3]==0);
  rmgxr::uniform_locations::Local().Remove(actor.programId());gSP=savedSP;gDP=savedDP;VI=savedVI;rmgxr::overlay::gSharedPhase=savedPhase;
  std::cout<<"Ordinary raster sprite composition GPU PASS: offscreen first quad retained stage, captured perspective sprite clip/W, source position and natural alpha, subsequent foreground stays same layer/painter order, original twice for2draws, transparent outside\n";
 }
 // Pixel-panel-proved raster stage with an offscreen first sprite, no backdrop role.
 {
  const auto savedSP=gSP;const auto savedDP=gDP;const auto savedVI=VI;const auto savedPhase=rmgxr::overlay::gSharedPhase;
  VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=4040704;gDP.depthImageAddress=0;gSP.texture.on=1;gSP.geometryMode=524805;gDP.otherMode._u64=0x888cff00504241ULL;
  gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=320;gDP.scissor.lry=240;gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=160;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=120;
  const float projection[]={2.80604553f,0,0,0,0,3.73204041f,0,0,0,0,-1.03173828f,-1,0,0,-130.031754f,0};std::copy(projection,projection+16,&gSP.matrix.projection[0][0]);rmgxr::overlay::gSharedPhase.Reset();gDP.otherMode._u64=0x20acff00000001ULL;
  const float pixelProjection[]={.00624084473f,0,0,0,0,.00833129883f,0,0,0,0,-.001953125f,0,0,0,0,1};std::copy(pixelProjection,pixelProjection+16,&gSP.matrix.projection[0][0]);gDP.otherMode._u64=0x888cff00504241ULL;
 const float panelTiles[][6]={
{-1.04846191f,0.816467285f,-0.748901367f,1.01641846f,0.0f,1.0f},
{-1.04846191f,0.616516113f,-0.748901367f,0.816467285f,0.0f,1.0f},
{0.748901367f,-0.78314209f,1.04846191f,-0.583190918f,0.0f,1.0f},
{0.748901367f,-0.983093262f,1.04846191f,-0.78314209f,0.0f,1.0f},
{-0.748901367f,0.816467285f,-0.44934082f,1.01641846f,0.0f,1.0f},
{-0.748901367f,0.616516113f,-0.44934082f,0.816467285f,0.0f,1.0f},
{0.44934082f,-0.78314209f,0.748901367f,-0.583190918f,0.0f,1.0f},
{0.44934082f,-0.983093262f,0.748901367f,-0.78314209f,0.0f,1.0f},
{-0.44934082f,0.816467285f,-0.149780273f,1.01641846f,0.0f,1.0f},
{-0.44934082f,0.616516113f,-0.149780273f,0.816467285f,0.0f,1.0f},
{0.149780273f,-0.78314209f,0.44934082f,-0.583190918f,0.0f,1.0f},
{0.149780273f,-0.983093262f,0.44934082f,-0.78314209f,0.0f,1.0f},
{-0.149780273f,0.816467285f,0.149780273f,1.01641846f,0.0f,1.0f},
{-0.149780273f,0.616516113f,0.149780273f,0.816467285f,0.0f,1.0f},
{-0.149780273f,-0.78314209f,0.149780273f,-0.583190918f,0.0f,1.0f},
{-0.149780273f,-0.983093262f,0.149780273f,-0.78314209f,0.0f,1.0f},
{0.149780273f,0.816467285f,0.44934082f,1.01641846f,0.0f,1.0f},
{0.149780273f,0.616516113f,0.44934082f,0.816467285f,0.0f,1.0f},
{-0.44934082f,-0.78314209f,-0.149780273f,-0.583190918f,0.0f,1.0f},
{-0.44934082f,-0.983093262f,-0.149780273f,-0.78314209f,0.0f,1.0f},
{0.44934082f,0.816467285f,0.748901367f,1.01641846f,0.0f,1.0f},
{0.44934082f,0.616516113f,0.748901367f,0.816467285f,0.0f,1.0f},
{-0.748901367f,-0.78314209f,-0.44934082f,-0.583190918f,0.0f,1.0f},
{-0.748901367f,-0.983093262f,-0.44934082f,-0.78314209f,0.0f,1.0f},
{0.748901367f,0.816467285f,1.04846191f,1.01641846f,0.0f,1.0f},
{0.748901367f,0.616516113f,1.04846191f,0.816467285f,0.0f,1.0f},
{-1.04846191f,-0.78314209f,-0.748901367f,-0.583190918f,0.0f,1.0f},
{-1.04846191f,-0.983093262f,-0.748901367f,-0.78314209f,0.0f,1.0f},
{0.748901367f,0.416564941f,1.04846191f,0.616516113f,0.0f,1.0f},
{0.748901367f,0.21661377f,1.04846191f,0.416564941f,0.0f,1.0f},
{-1.04846191f,-0.383239746f,-0.748901367f,-0.183288574f,0.0f,1.0f},
{-1.04846191f,-0.583190918f,-0.748901367f,-0.383239746f,0.0f,1.0f},
{0.44934082f,0.416564941f,0.748901367f,0.616516113f,0.0f,1.0f},
{0.44934082f,0.21661377f,0.748901367f,0.416564941f,0.0f,1.0f},
{-0.748901367f,-0.383239746f,-0.44934082f,-0.183288574f,0.0f,1.0f},
{-0.748901367f,-0.583190918f,-0.44934082f,-0.383239746f,0.0f,1.0f},
{0.149780273f,0.416564941f,0.44934082f,0.616516113f,0.0f,1.0f},
{0.149780273f,0.21661377f,0.44934082f,0.416564941f,0.0f,1.0f},
{-0.44934082f,-0.383239746f,-0.149780273f,-0.183288574f,0.0f,1.0f},
{-0.44934082f,-0.583190918f,-0.149780273f,-0.383239746f,0.0f,1.0f},
{-0.149780273f,0.416564941f,0.149780273f,0.616516113f,0.0f,1.0f},
{-0.149780273f,0.21661377f,0.149780273f,0.416564941f,0.0f,1.0f},
{-0.149780273f,-0.383239746f,0.149780273f,-0.183288574f,0.0f,1.0f},
{-0.149780273f,-0.583190918f,0.149780273f,-0.383239746f,0.0f,1.0f},
{-0.44934082f,0.416564941f,-0.149780273f,0.616516113f,0.0f,1.0f},
{-0.44934082f,0.21661377f,-0.149780273f,0.416564941f,0.0f,1.0f},
{0.149780273f,-0.383239746f,0.44934082f,-0.183288574f,0.0f,1.0f},
{0.149780273f,-0.583190918f,0.44934082f,-0.383239746f,0.0f,1.0f},
{-0.748901367f,0.416564941f,-0.44934082f,0.616516113f,0.0f,1.0f},
{-0.748901367f,0.21661377f,-0.44934082f,0.416564941f,0.0f,1.0f},
{0.44934082f,-0.383239746f,0.748901367f,-0.183288574f,0.0f,1.0f},
{0.44934082f,-0.583190918f,0.748901367f,-0.383239746f,0.0f,1.0f},
{-1.04846191f,0.416564941f,-0.748901367f,0.616516113f,0.0f,1.0f},
{-1.04846191f,0.21661377f,-0.748901367f,0.416564941f,0.0f,1.0f},
{0.748901367f,-0.383239746f,1.04846191f,-0.183288574f,0.0f,1.0f},
{0.748901367f,-0.583190918f,1.04846191f,-0.383239746f,0.0f,1.0f},
{-1.04846191f,0.0166625977f,-0.748901367f,0.21661377f,0.0f,1.0f},
{-1.04846191f,-0.183288574f,-0.748901367f,0.0166625977f,0.0f,1.0f},
{0.748901367f,0.0166625977f,1.04846191f,0.21661377f,0.0f,1.0f},
{0.748901367f,-0.183288574f,1.04846191f,0.0166625977f,0.0f,1.0f},
{-0.748901367f,0.0166625977f,-0.44934082f,0.21661377f,0.0f,1.0f},
{-0.748901367f,-0.183288574f,-0.44934082f,0.0166625977f,0.0f,1.0f},
{0.44934082f,0.0166625977f,0.748901367f,0.21661377f,0.0f,1.0f},
{0.44934082f,-0.183288574f,0.748901367f,0.0166625977f,0.0f,1.0f},
{-0.44934082f,0.0166625977f,-0.149780273f,0.21661377f,0.0f,1.0f},
{-0.44934082f,-0.183288574f,-0.149780273f,0.0166625977f,0.0f,1.0f},
{0.149780273f,0.0166625977f,0.44934082f,0.21661377f,0.0f,1.0f},
{0.149780273f,-0.183288574f,0.44934082f,0.0166625977f,0.0f,1.0f},
{-0.149780273f,0.0166625977f,0.149780273f,0.21661377f,0.0f,1.0f},
{-0.149780273f,-0.183288574f,0.149780273f,0.0166625977f,0.0f,1.0f},
};

  {SPVertex points[6]{};struct CanvasParams{SPVertex*vertices;unsigned verticesCount;const void*elements=nullptr;unsigned elementsCount=0,elementsType=0x1403;} canvas{points,6};
   for(const auto&b:panelTiles){const unsigned ix[]={0,1,2,2,1,3};for(unsigned i=0;i<6;++i){points[i].x=ix[i]&1?b[2]:b[0];points[i].y=ix[i]&2?b[3]:b[1];points[i].z=b[4];points[i].w=b[5];points[i].a=1;}assert(rmgxr::overlay::HudTriangles(canvas));}
  }
  std::copy(projection,projection+16,&gSP.matrix.projection[0][0]);

  assert(rmgxr::overlay::SpriteRasterCanvasActive());gDP.otherMode._u64=0x888cff00504241ULL;
  QOpenGLShaderProgram actor;const auto vs=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;void main(){gl_Position=aPosition;gl_Position.xy=gl_Position.xy*vec2(160,-120)+vec2(160,120)*gl_Position.ww;gl_Position.xy=(gl_Position.xy-vec2(320)*gl_Position.ww)/320.;}");
  assert(actor.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));assert(actor.addShaderFromSourceCode(QOpenGLShader::Fragment,fragment.c_str()));assert(actor.link()&&actor.bind());actor.setUniformValue("uBlendAlphaMode",0);actor.setUniformValue("uCvgDest",0);actor.setUniformValue("solid",1);
  SPVertex v[4]{};u16 ix[]{0,1,2,2,1,3};mesh={v,4,ix,6,0x1403};float data[16]{};
  const auto upload=[&](bool foreground){for(unsigned i=0;i<4;++i){v[i].x=(i&1)?(foreground?-314.2771f:-134.690186f):-493.864014f;v[i].y=(i&2)?447.844849f:268.706909f;v[i].z=480.757324f;v[i].w=592;v[i].a=1;data[4*i]=v[i].x;data[4*i+1]=v[i].y;data[4*i+2]=v[i].z;data[4*i+3]=v[i].w;}gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(data),data,GL_STREAM_DRAW);gpu->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,0,nullptr);};
  upload(false);for(auto&point:v){point.x+=point.w*3;}assert(rmgxr::overlay::ScreenSpriteCanvasUI(mesh));upload(false);
  assert(rmgxr::overlay::ScreenSpriteCanvasUI(mesh)&&rmgxr::overlay::HudTriangles(mesh));
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[0]);gpu->glDisable(GL_SCISSOR_TEST);gpu->glClearColor(0,0,0,0);gpu->glClear(GL_COLOR_BUFFER_BIT);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);gpu->glViewport(0,0,128,96);gpu->glDisable(GL_DEPTH_TEST);
  unsigned sources=0,huds=0;const auto draw=[&]{GLint fb;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&fb);if(fb==GLint(fbo[0]))++huds;else ++sources;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);};
  gpu->glUniform4f(actor.uniformLocation("solidColor"),1,0,0,1);DrawHud(actor.programId(),draw,false,0,true,false);
  gDP.otherMode._u64=0xa0acff00000001ULL;assert(rmgxr::overlay::HudRect(46,84,78,116,true,false,false)&&!rmgxr::overlay::SharedBackdrop(46,84,78,116,true,false,false));
  upload(true);gpu->glUniform4f(actor.uniformLocation("solidColor"),0,0,1,1);DrawHud(actor.programId(),draw,false,0,true,false);
  assert(sources==2&&huds==2);auto front=read(20,77),character=read(39,77),outside=read(0,0);assert(front[2]>250&&front[0]==0&&character[0]>250&&character[2]==0&&outside[3]==0);
  // Font batches may contain only one triangle. Continue the same proved plane.
  upload(false);mesh.elements=nullptr;mesh.elementsCount=0;mesh.verticesCount=3;gDP.otherMode._u64=0x888cff00504241ULL;
  assert(rmgxr::overlay::ScreenSpriteCanvasUI(mesh)&&rmgxr::overlay::SpriteCanvasActive());
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);gpu->glUniform4f(actor.uniformLocation("solidColor"),0,1,0,1);
  DrawHud(actor.programId(),[&]{GLint fb;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&fb);if(fb==GLint(fbo[0]))++huds;else ++sources;gpu->glDrawArrays(GL_TRIANGLES,0,3);},false,0,true,false);
  assert(sources==3&&huds==3);auto glyph=read(20,77);assert(glyph[1]>250&&glyph[0]==0&&glyph[3]>250);
  std::cout<<"Single-triangle font GPU PASS: existing sprite plane, native HUD shader, visible glyph triangle, painter order and one original source draw\n";
  rmgxr::uniform_locations::Local().Remove(actor.programId());gSP=savedSP;gDP=savedDP;VI=savedVI;rmgxr::overlay::gSharedPhase=savedPhase;
  std::cout<<"Pixel-panel sprite composition GPU PASS: offscreen first quad retained stage, captured perspective sprite clip/W, source position and natural alpha, subsequent foreground stays same layer/painter order, original twice for2draws, transparent outside\n";
 }
 // Captured raster-only intro: full COPY UI canvas followed by four logo rows.
 {
  const auto savedSP=gSP;const auto savedDP=gDP;const auto savedVI=VI;const auto savedPhase=rmgxr::overlay::gSharedPhase;
  VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=4040704;gDP.depthImageAddress=0;
  gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=320;gDP.scissor.lry=240;
  gSP.matrix.projection[0][0]=.00624084473f;gSP.matrix.projection[1][1]=.00833129883f;gSP.matrix.projection[2][2]=-.001953125f;gSP.matrix.projection[3][3]=1;
  for(unsigned y=0;y<4;++y)for(unsigned x=0;x<4;++x)if(x!=y)gSP.matrix.projection[y][x]=0;
  rmgxr::overlay::gSharedPhase.Reset();gDP.otherMode._u64=0xa0acff00000001ULL;
  for(unsigned y=0;y<7;++y)for(unsigned x=0;x<10;++x)rmgxr::overlay::ObserveSpriteRasterCanvas(x?float(16+(x-1)*32):0.f,float(y*32),float(16+x*32),float(y*32+32),true,false);
  assert(rmgxr::overlay::RasterHudCanvasActive());gDP.otherMode._u64=0xa08cff00000001ULL;
  const float stalePerspective[]={2.80604553f,0,0,0,0,3.73204041f,0,0,0,0,-1.03173828f,-1,0,0,-130.031754f,0};std::copy(stalePerspective,stalePerspective+16,&gSP.matrix.projection[0][0]);

  assert(p.bind());p.setUniformValue("solid",1);p.setUniformValue("solidColor",QVector4D(0,1,0,1));
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[0]);gpu->glDisable(GL_SCISSOR_TEST);gpu->glClearColor(0,0,0,0);gpu->glClear(GL_COLOR_BUFFER_BIT);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);gpu->glDisable(GL_CULL_FACE);gpu->glDisable(GL_DEPTH_TEST);gpu->glDisable(GL_BLEND);
  unsigned sources=0,huds=0;
  for(unsigned row=0;row<4;++row){float top=68+row*24,bottom=top+24;
   assert(!rmgxr::overlay::SharedBackdrop(120,top,200,bottom,true,false,false)&&rmgxr::overlay::HudRect(120,top,200,bottom,true,false,false));
   const float data[]={120,top,200,top,120,bottom,200,bottom};gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(data),data,GL_STREAM_DRAW);gpu->glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,0,nullptr);
   DrawHud(p.programId(),[&]{GLint fb;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&fb);if(fb==GLint(fbo[0]))++huds;else ++sources;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true,false);
  }
  assert(sources==4&&huds==4);auto center=read(64,49),outside=read(20,49);assert(center[1]>250&&center[3]>250&&outside[3]==0);
  gSP=savedSP;gDP=savedDP;VI=savedVI;rmgxr::overlay::gSharedPhase=savedPhase;
  std::cout<<"Raster-only intro GPU PASS: captured four logo rows after COPY UI canvas stay HUD, continuous source footprint, transparent outside, source once per row\n";
 }
 // An early DMA menu backing and its 3D frame must share the text target.
 {
  const auto savedSP=gSP;const auto savedDP=gDP;const auto savedVI=VI;const auto savedPhase=rmgxr::overlay::gSharedPhase;
  gSP={};gDP={};VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=1024;gDP.depthImageAddress=2048;gSP.texture.on=1;gSP.geometryMode=516;gSP.matrix.rmgxrDmaMatrix[0]=gSP.matrix.rmgxrDmaMatrix[1]=true;
  for(unsigned i=0;i<16;++i)(&gSP.matrix.projection[0][0])[i]=i%5==0?1:0;
  gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=160;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=120;
  const float affine[]{1,0,0,0,0,1,0,0,0,0,0,0,0,0,0,160},stageCamera[]{-.585769653f,0,0,0,0,.781036377f,0,0,0,0,.380508423f,.380004883f,0,0,261.361572f,281};
  const auto bank=[&](unsigned index,const float*m){gSP.matrix.modelViewi=index;std::copy(m,m+16,&gSP.matrix.combined[0][0]);std::copy(m,m+16,&gSP.matrix.modelView[index][0][0]);};
  SPVertex pv[4]{};u16 ix[]{0,1,2,2,1,3};mesh={pv,4,ix,6,0x1403};
  const auto quad=[&](float x,float y,float z,float w){float data[16]{};for(unsigned i=0;i<4;++i){pv[i].x=i&1?x:-x;pv[i].y=i&2?y:-y;pv[i].z=z;pv[i].w=w;pv[i].a=1;data[i*4]=pv[i].x;data[i*4+1]=pv[i].y;data[i*4+2]=z;data[i*4+3]=w;}gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(data),data,GL_STREAM_DRAW);gpu->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,0,nullptr);};
  QOpenGLShaderProgram menu;const auto vs=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;uniform vec2 sourceScale;void main(){gl_Position=aPosition;gl_Position.xy=(aPosition.xy*sourceScale+vec2(160,120)*aPosition.w-vec2(320)*aPosition.w)/320.;}");
  assert(menu.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));assert(menu.addShaderFromSourceCode(QOpenGLShader::Fragment,fragment.c_str()));assert(menu.link()&&menu.bind());menu.setUniformValue("uBlendAlphaMode",0);menu.setUniformValue("uCvgDest",0);menu.setUniformValue("solid",1);
  GLuint depth;gpu->glGenRenderbuffers(1,&depth);gpu->glBindRenderbuffer(GL_RENDERBUFFER,depth);gpu->glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,128,96);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[0]);gpu->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth);assert(gpu->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glClearDepthf(1);gpu->glClearColor(0,0,0,0);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);
  unsigned sources=0,huds=0;const auto draw=[&](float r,float g,float b,bool sourceDepth){gpu->glUniform4f(menu.uniformLocation("solidColor"),r,g,b,1);DrawHud(menu.programId(),[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);if(f==GLint(fbo[0]))++huds;else if(f==GLint(fbo[1]))++sources;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true,sourceDepth);};
  rmgxr::overlay::gSharedPhase.Reset();gSP.viewport.vscale[1]=160;gpu->glUniform2f(menu.uniformLocation("sourceScale"),160,-160);bank(0,affine);gDP.otherMode._u64=0x80c0f0f0a4000ULL;quad(160,120,0,160);rmgxr::overlay::ObserveDmaMenuCanvas(mesh);assert(rmgxr::overlay::gSharedPhase.dmaMenuCanvas);gpu->glDisable(GL_DEPTH_TEST);gpu->glDepthMask(GL_FALSE);draw(0,0,.2f,false);
  gSP.viewport.vscale[1]=120;gpu->glUniform2f(menu.uniformLocation("sourceScale"),160,-120);bank(1,stageCamera);gDP.otherMode._u64=0x182c0fc8112078ULL;quad(100,60,261.361572f,281);assert(rmgxr::overlay::HudTriangles(mesh));gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthFunc(GL_LEQUAL);gpu->glDepthMask(GL_TRUE);draw(0,1,0,true);
  quad(100,60,281.388f,301);assert(rmgxr::overlay::HudTriangles(mesh));draw(0,0,1,true);assert(read(56,48)[1]==255); // later far panel stays behind
  bank(0,affine);gDP.otherMode._u64=0xc0f00504240ULL;quad(8,8,0,160);assert(rmgxr::overlay::DmaRasterUI(mesh));gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=320;gDP.scissor.lry=240;
  const bool glyphUi=rmgxr::overlay::HudRect(143,104,149,112,true,false,false),glyphBackdrop=rmgxr::overlay::SharedBackdrop(143,104,149,112,true,false,false);
  assert(glyphUi&&!glyphBackdrop&&rmgxr::two_d::Resolve({0,false,false,false,glyphBackdrop,glyphUi,false})==rmgxr::two_d::Role::Ui);gpu->glDisable(GL_DEPTH_TEST);gpu->glDepthMask(GL_FALSE);draw(1,1,0,false);
  auto text=read(64,48),frame=read(56,48),back=read(8,48);assert(text[0]==255&&text[1]==255&&frame[1]==255&&frame[0]==0&&back[2]>=50&&back[2]<=52);assert(read(0,0)[3]==255&&sources==4&&huds==4);
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[0]);gpu->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,0);gpu->glDeleteRenderbuffers(1,&depth);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);gpu->glDepthMask(GL_TRUE);rmgxr::uniform_locations::Local().Remove(menu.programId());gSP=savedSP;gDP=savedDP;VI=savedVI;rmgxr::overlay::gSharedPhase=savedPhase;
  std::cout<<"DMA menu layers GPU PASS: captured affine backing + perspective frame + source text share HUD footprint, far panel occluded, text on top, square320x320 backing to320x240 stage transition; captured RDP glyph routes only HUD (no backdrop conflict); source/HUD once per draw\n";
 }
 // Captured shifted W256 pixel-mapped font camera through the real HUD path.
 {
  VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=0x300000;gDP.depthImageAddress=0x350000;
  gSP.geometryMode=516;gSP.texture.on=1;gDP.otherMode._u64=0x80c3f00504240ULL;rmgxr::overlay::gSharedPhase.World();
  const float projection[16]={1.60501099f,0,0,0,0,-2.14225769f,0,0,0,0,-1,0,39.322876f,-1.07112122f,0,256};std::copy(projection,projection+16,ortho);
  QOpenGLShaderProgram text;
  const auto vs=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;void main(){gl_Position=aPosition;gl_Position.xy=gl_Position.xy*vec2(160,-120)+vec2(160,120)*gl_Position.ww;gl_Position.xy=(gl_Position.xy-vec2(320)*gl_Position.ww)/320.;}");
  assert(text.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));assert(text.addShaderFromSourceCode(QOpenGLShader::Fragment,fragment.c_str()));assert(text.link()&&text.bind());
  text.setUniformValue("uBlendAlphaMode",0);text.setUniformValue("uCvgDest",0);text.setUniformValue("solid",1);gpu->glUniform4f(text.uniformLocation("solidColor"),1,1,1,.75f);
  SPVertex pv[4]{};u16 ix[]{0,1,2,2,1,3};mesh={pv,4,ix,6,0x1403};float data[16]{};
  for(unsigned i=0;i<4;++i){pv[i].x=(i&1)?-129.203278f:-230.31897f;pv[i].y=(i&2)?58.9120941f:-7.49789429f;pv[i].z=10;pv[i].w=256;pv[i].a=0;data[4*i]=pv[i].x;data[4*i+1]=pv[i].y;data[4*i+2]=pv[i].z;data[4*i+3]=256;}
  assert(!rmgxr::overlay::PixelUI()&&rmgxr::overlay::HudTriangles(mesh));gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(data),data,GL_STREAM_DRAW);gpu->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,0,nullptr);
  clear();unsigned sources=0,huds=0;DrawHud(text.programId(),[&]{GLint t;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&t);if(t==GLint(fbo[0]))++huds;else if(t==GLint(fbo[1]))++sources;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true);assert(sources==1&&huds==1);
  const float left=(-230.31897f/256*160+160)/320*128,right=(-129.203278f/256*160+160)/320*128;
  const float bottom=(1-(-7.49789429f/256*-120+120)/240)*96,top=(1-(58.9120941f/256*-120+120)/240)*96;
  const auto framePixels=readFrame();
  unsigned visible=0;for(int y=0;y<96;++y)for(int x=0;x<128;++x){auto px=framePixels[y*128+x];bool inside=x+.5f>=left&&x+.5f<right&&y+.5f>=bottom&&y+.5f<top;if(inside){assert(std::abs(int(px[0])-191)<=2&&std::abs(int(px[3])-191)<=2);++visible;}else assert(px[3]==0);}assert(visible>0);
  // Same translated homogeneous UI camera, untextured shade-alpha plate.
  gSP.texture.on=0;gDP.otherMode._u64=0x82c3f00504340ULL;gDP.combine.mux=0x38fffffffffe793cULL;
  for(unsigned i=0;i<4;++i)pv[i].a=(i&1)?.627451003f:0;assert(rmgxr::overlay::CanvasAlphaUsesShade()&&rmgxr::overlay::HudTriangles(mesh));
  text.bind();gpu->glUniform4f(text.uniformLocation("solidColor"),.5f,.5f,.5f,.627451003f);clear();unsigned plateCalls=0;DrawHud(text.programId(),[&]{++plateCalls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true);assert(plateCalls==2);
  const auto plate=read(int((left+right)*.5f),int((bottom+top)*.5f));assert(std::abs(int(plate[3])-160)<=2&&std::abs(int(plate[0])-80)<=2);assert(read(127,95)[3]==0);
  std::cout<<"Shifted shade-alpha plate GPU PASS: captured alpha0..160/255 classifier, actual HUD natural translucent gray, transparent surround, source/HUD once\n";
  std::cout<<"Shifted W256 font GPU PASS: captured camera/quad bounds, correct HUD pixel footprint and natural alpha, transparent outside, source/HUD once\n";
 }
 // Captured DMA zero-depth W161 UI through normal source viewport/raster
 // conversion and production HUD alpha handling, not a perspective world eye.
 {
  VI.width=320;VI.height=239;gDP.colorImage.width=320;gDP.colorImage.address=1584960;gDP.depthImageAddress=1431296;
  gSP.geometryMode=66052;gDP.otherMode._u64=0x80c0f00504240ULL;gSP.matrix.modelViewi=2;gSP.matrix.rmgxrDmaMatrix[2]=true;gSP.changed=0;
  std::fill(ortho,ortho+16,0);ortho[0]=ortho[5]=ortho[10]=ortho[15]=1;
  std::copy(ortho,ortho+16,&gSP.matrix.combined[0][0]);std::copy(ortho,ortho+16,&gSP.matrix.modelView[2][0][0]);
  gSP.matrix.billboard=1;gSP.matrix.rmgxrDmaAnchorValid=true;gSP.matrix.rmgxrDmaAnchorZ=0;gSP.matrix.rmgxrDmaAnchorW=160;
  QOpenGLShaderProgram ui;
  const auto vs=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;void main(){gl_Position=aPosition;gl_Position.xy=gl_Position.xy*vec2(160,-160)+vec2(160,120)*gl_Position.ww;gl_Position.xy=floor(gl_Position.xy*4.)*.25;gl_Position.xy=(gl_Position.xy-vec2(320)*gl_Position.ww)/320.;}");
  assert(ui.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));assert(ui.addShaderFromSourceCode(QOpenGLShader::Fragment,fragment.c_str()));assert(ui.link()&&ui.bind());
  ui.setUniformValue("uBlendAlphaMode",0);ui.setUniformValue("uCvgDest",0);ui.setUniformValue("solid",1);gpu->glUniform4f(ui.uniformLocation("solidColor"),0,.5,1,140.f/255);
  SPVertex v[4]{};u16 ix[]{0,1,2,2,1,3};mesh={v,4,ix,6,0x1403};
  unsigned sources=0,huds=0;clear();
  for(auto b:{std::array<float,4>{-138,72,-111,103},std::array<float,4>{57,-98,136,-49}}){
   float data[16]{};for(unsigned i=0;i<4;++i){v[i]={};v[i].x=b[(i&1)?2:0];v[i].y=b[(i&2)?3:1];v[i].w=161;v[i].a=1;
    data[4*i]=v[i].x;data[4*i+1]=v[i].y;data[4*i+3]=161;}
   assert(rmgxr::overlay::DmaRasterUI(mesh));gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(data),data,GL_STREAM_DRAW);gpu->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,0,nullptr);
   DrawHud(ui.programId(),[&]{GLint target;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&target);if(target==GLint(fbo[0]))++huds;else if(target==GLint(fbo[1]))++sources;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true);
   const int x=int((160+(b[0]+b[2])*.5f/161*160)/320*128),y=int((239-(120-(b[1]+b[3])*.5f/161*160))/239*96);
   auto px=read(x,y);assert(px[3]>=139&&px[3]<=141&&px[2]>=139&&px[2]<=141&&px[0]==0);
  }
  assert(sources==2&&huds==2&&read(64,48)[3]==0);
  std::cout<<"DMA UI GPU PASS: captured balloon/map W161 positions with 160x160 source viewport scale, transparent HUD alpha and source once, no world/eye draw\n";
 }
 // Late S2DEX overlay with a synthetic sampled static/noise pattern and
 // transparent border. Exercise production HUD alpha before coverage replacement.
 {
  VI.width=640;VI.height=216;gDP.colorImage.width=640;gDP.colorImage.address=7774208;gDP.depthImageAddress=2373440;
  gDP.otherMode._u64=0x802cff005041c9ULL;gSP.textureTile[0]=&gDP.tiles[0];gDP.tiles[0].textureMode=TEXTUREMODE_BGIMAGE;
  rmgxr::overlay::gSharedPhase.World();SPVertex v[4]{};
  for(unsigned i=0;i<4;++i){v[i].x=(i&1)?247:71;v[i].y=(i&2)?81:21;v[i].w=1;v[i].z=-.999023438f;v[i].modify=MODIFY_ALL;}
  struct Image{SPVertex*vertices;unsigned verticesCount;const void*elements=nullptr;bool rmgxrScreenSpace=true,rmgxrScreenBackdrop=true;}image{v,4};assert(rmgxr::overlay::FilteredImageOverlay(image));
  GLuint staticTexture;gpu->glGenTextures(1,&staticTexture);gpu->glActiveTexture(GL_TEXTURE0);gpu->glBindTexture(GL_TEXTURE_2D,staticTexture);
  unsigned char pixels[8*8*4]{};for(unsigned y=1;y<7;++y)for(unsigned x=1;x<7;++x){auto i=(y*8+x)*4;pixels[i]=pixels[i+1]=pixels[i+2]=(x+y)%2?255:0;pixels[i+3]=255;}
  gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,8,8,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels);gpu->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);gpu->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
  QOpenGLShaderProgram overlayProgram;const auto vs=rmgxr::DirectProjectionVertex("#version 330 core\nout vec2 overlayUV;void main(){overlayUV=vec2(gl_VertexID&1,(gl_VertexID>>1)&1);vec2 xy=mix(vec2(71,21),vec2(247,81),overlayUV);gl_Position=vec4((xy-vec2(320))/320.,-.999023438,1);}");
  auto fs=fragment;fs.insert(fs.find("uniform sampler2D icon;"),"in vec2 overlayUV;\n");const auto sample=fs.find("texture(icon,vec2(");assert(sample!=std::string::npos);const auto semicolon=fs.find(';',sample);fs.replace(sample,semicolon-sample,"texture(icon,overlayUV)");
  assert(overlayProgram.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));assert(overlayProgram.addShaderFromSourceCode(QOpenGLShader::Fragment,fs.c_str()));assert(overlayProgram.link()&&overlayProgram.bind());overlayProgram.setUniformValue("uBlendAlphaMode",0);overlayProgram.setUniformValue("uCvgDest",0);overlayProgram.setUniformValue("solid",0);overlayProgram.setUniformValue("icon",0);
  auto render=[&](bool alpha){clear();DrawHud(overlayProgram.programId(),[&]{gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,alpha);};
  render(false);assert(read(15,70)[3]==255);render(true);assert(read(15,70)[3]==0&&read(0,0)[3]==0);
  const auto framePixels=readFrame();
  unsigned white=0,black=0;for(int y=65;y<84;++y)for(int x=19;x<45;++x){auto px=framePixels[y*128+x];if(px[3]==255){if(px[0]>200)++white;else if(px[0]<20)++black;}}
  assert(white>10&&black>10);gpu->glDeleteTextures(1,&staticTexture);gDP.tiles[0].textureMode=TEXTUREMODE_NORMAL;
  std::cout<<"Filtered overlay GPU PASS: coverage-alpha reproduces black border; natural HUD alpha removes it while sampled black/white static remains visible and outside stays transparent\n";
 }
 // Unmodified near clip quads share the very same HUD target as XY text.
 {
  VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=0x300000;gDP.depthImageAddress=0;
  gSP={};gSP.texture.on=1;gSP.geometryMode=8389127;gDP.otherMode._u64=0x18ac5f0f0a703dULL;
  auto*projection=&gSP.matrix.projection[0][0];projection[0]=.977416992f;projection[5]=1.30322266f;projection[10]=-1.00024414f;projection[11]=-1;projection[14]=-8.00099182f;
  std::copy(projection,projection+16,&gSP.matrix.combined[0][0]);for(unsigned i=0;i<16;++i)(&gSP.matrix.modelView[0][0][0])[i]=i%5==0?1:0;
  rmgxr::overlay::gSharedPhase.World();QOpenGLShaderProgram clipUI;
  const auto vs=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;void main(){gl_Position=aPosition;gl_Position.xy=gl_Position.xy*vec2(160,-120)+vec2(160,120)*gl_Position.ww;gl_Position.xy=floor(gl_Position.xy*4.)*.25;gl_Position.xy=(gl_Position.xy-vec2(320)*gl_Position.ww)/320.;}");
  assert(clipUI.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));assert(clipUI.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nout vec4 c;void main(){c=vec4(0,.5,1,.875);}"));assert(clipUI.link()&&clipUI.bind());
  unsigned sources=0,huds=0;
  for(auto b:{std::array<float,6>{121.199707f,-117.290039f,139.77063f,-78.1933594f,160,.15625f},std::array<float,6>{-134.883545f,101.651367f,124.131958f,148.567383f,157,.134155273f},std::array<float,6>{-132.928711f,101.651367f,-101.651367f,143.354492f,157,.134155273f}}){
   SPVertex v[4]{};u16 ix[]{0,1,2,2,1,3};mesh={v,4,ix,6,0x1403};float data[16]{};
   for(unsigned i=0;i<4;++i){v[i].x=b[i&1?2:0];v[i].y=b[i&2?3:1];v[i].w=b[4];v[i].z=b[5];data[4*i]=v[i].x;data[4*i+1]=v[i].y;data[4*i+2]=v[i].z;data[4*i+3]=v[i].w;}
   assert(rmgxr::overlay::PretransformedQuadUI(mesh));clear();gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(data),data,GL_STREAM_DRAW);gpu->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,0,nullptr);
   DrawHud(clipUI.programId(),[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);if(f==GLint(fbo[0]))++huds;else if(f==GLint(fbo[1]))++sources;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true);
   const int x=int((160+(b[0]+b[2])*.5f/b[4]*160)/320*128),y=int((240-(120-(b[1]+b[3])*.5f/b[4]*120))/240*96);
   auto pixel=read(x,y);assert(pixel[3]>=222&&pixel[3]<=224&&pixel[2]>=222&&read(0,0)[3]==0);
  }
  // The source renderer uses depth clamp for depthless UI before its near
  // plane. The HUD callback must preserve that source XY, opacity and clamp.
  gSP.geometryMode=516;gDP.otherMode._u64=0x8c2cff0f0a7009ULL;gDP.otherMode.depthCompare=gDP.otherMode.depthUpdate=0;
  for(unsigned i=0;i<16;++i)projection[i]=0;projection[0]=2.25062561f;projection[5]=-3.37593079f;projection[10]=1.22221375f;projection[11]=1;projection[14]=-2222.22217f;
  const bool previousClamp=gpu->glIsEnabled(GL_DEPTH_CLAMP);gpu->glEnable(GL_DEPTH_CLAMP);
  for(float w:{512.f,640.f}){
   SPVertex v[4]{};u16 ix[]{0,1,2,2,1,3};mesh={v,4,ix,6,0x1403};float data[16]{};
   for(unsigned i=0;i<4;++i){v[i].x=(i&1?.2f:-.2f)*w;v[i].y=(i&2?.1f:-.1f)*w;v[i].z=-3*w;v[i].w=w;data[4*i]=v[i].x;data[4*i+1]=v[i].y;data[4*i+2]=v[i].z;data[4*i+3]=w;}
   assert(rmgxr::overlay::NearClippedPlaneUI(mesh));clear();gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(data),data,GL_STREAM_DRAW);gpu->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,0,nullptr);
   DrawHud(clipUI.programId(),[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);if(f==GLint(fbo[0]))++huds;else if(f==GLint(fbo[1]))++sources;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true);
   auto pixel=read(64,48);assert(pixel[3]>=222&&pixel[3]<=224&&pixel[2]>=222&&read(0,0)[3]==0);assert(gpu->glIsEnabled(GL_DEPTH_CLAMP));
  }
  // Actual sloped health fill: source-normalized XY and partial alpha survive.
  {SPVertex v[4]{};float data[16]{};u16 ix[]{0,1,2,2,1,3};mesh={v,4,ix,6,0x1403};
   const float xy[][2]{{13.5037537f,357.848663f},{407.36322f,357.848663f},{42.7618866f,330.841217f},{407.36322f,330.841217f}};
   for(unsigned i=0;i<4;++i){v[i].x=data[4*i]=xy[i][0];v[i].y=data[4*i+1]=xy[i][1];v[i].z=data[4*i+2]=-1596.44873f;v[i].w=data[4*i+3]=512.f;}
   assert(rmgxr::overlay::NearClippedPlaneUI(mesh));clear();gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(data),data,GL_STREAM_DRAW);gpu->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,0,nullptr);
   DrawHud(clipUI.programId(),[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);if(f==GLint(fbo[0]))++huds;else if(f==GLint(fbo[1]))++sources;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true);
   auto pixel=read(90,80);assert(pixel[3]>=222&&pixel[3]<=224&&pixel[2]>=222&&read(0,0)[3]==0);
  }
  if(!previousClamp)gpu->glDisable(GL_DEPTH_CLAMP);
  assert(sources==6&&huds==6);gDP.otherMode.depthCompare=gDP.otherMode.depthUpdate=1;
  assert(sources==6&&huds==6&&gDP.otherMode.depthCompare&&gDP.otherMode.depthUpdate);
  std::cout<<"Pretransformed near UI GPU PASS: mushroom/dialog/portrait captured bounds, retained W157/160 cancels, original viewport/quantization, matching HUD placement and opacity, no eye geometry, source once\n";
 }
 // Same late texrect family must not disappear as its area crosses 50%.
 VI.width=292;VI.height=214;gDP.colorImage.width=292;gDP.colorImage.address=4023040;gDP.depthImageAddress=957824;gDP.otherMode._u64=0x2c0f00504844ULL;gDP.scissor.ulx=2;gDP.scissor.uly=0;gDP.scissor.lrx=290;gDP.scissor.lry=216;rmgxr::overlay::gSharedPhase.World();
 assert(p.bind());gpu->glBindVertexArray(vao);gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,0,nullptr);gpu->glDisable(GL_SCISSOR_TEST);
 for(float h:{90.f,105.f,109.f,115.f,119.f})for(float alpha:{140.f/255,1.f}){
  const bool hud=rmgxr::overlay::HudRect(3,0,290,h,true,false,false);assert(hud);
  const float plate[]={3,0,290,0,3,h,290,h};gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(plate),plate,GL_STREAM_DRAW);p.setUniformValue("solid",1);p.setUniformValue("solidColor",QVector4D(1,1,1,alpha));clear();gpu->glViewport(0,0,128,96);gpu->glDisable(GL_SCISSOR_TEST);
  unsigned sourceCalls=0,hudCalls=0;DrawHud(p.programId(),[&]{GLint target;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&target);if(target==GLint(fbo[0]))++hudCalls;else if(target==GLint(fbo[1]))++sourceCalls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,hud);
  assert(sourceCalls==1&&hudCalls==1);auto white=read(64,80);assert(std::abs(int(white[3])-int(alpha*255))<=1&&white[0]==white[3]&&white[1]==white[3]&&white[2]==white[3]);assert(read(64,10)[3]==0&&read(0,80)[3]==0);
 }
 // Pre-world menu words with the captured 8,6..311,233 visible scissor.
 for(bool inWorld:{false,true}){const auto savedDP=gDP;const auto savedVI=VI;const auto savedPhase=rmgxr::overlay::gSharedPhase;
  VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=1048576;gDP.depthImageAddress=0;gDP.otherMode._u64=0x80ac3f00553048ULL;
  gDP.scissor.ulx=8;gDP.scissor.uly=6;gDP.scissor.lrx=311;gDP.scissor.lry=233;rmgxr::overlay::gSharedPhase.Reset();if(inWorld)rmgxr::overlay::gSharedPhase.World();else rmgxr::overlay::gSharedPhase.Backdrop();
  assert(rmgxr::overlay::HudRect(43,40,399.25f,68.5f,true,false,false));
  const float verts[]={43,40,399.25f,40,43,68.5f,399.25f,68.5f};gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(verts),verts,GL_STREAM_DRAW);p.setUniformValue("solidColor",QVector4D(1,1,1,1));clear();gpu->glViewport(0,0,128,96);gpu->glEnable(GL_SCISSOR_TEST);gpu->glScissor(2,1,60,34);unsigned calls=0;
  DrawHud(p.programId(),[&]{++calls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true);assert(calls==2);
  assert(read(64,75)[0]==255&&read(64,75)[3]==255);assert(read(126,75)[3]==0&&read(5,75)[3]==0&&read(64,20)[3]==0);
  gpu->glDisable(GL_SCISSOR_TEST);gDP=savedDP;VI=savedVI;rmgxr::overlay::gSharedPhase=savedPhase;
  std::cout<<"Clipped source-text GPU PASS: captured oversize word row visible at original source position, inset scissor and transparent surround retained, source once\n";
 }
 // Crossing a source boundary clips the live quad, without shrinking/recentering.
 for(auto bounds:{std::array<float,4>{122,12,350,57},std::array<float,4>{-70,12,170,57},std::array<float,4>{122,-20,350,57},std::array<float,4>{122,190,350,250}}){
  assert(rmgxr::overlay::HudRect(bounds[0],bounds[1],bounds[2],bounds[3],true,false,false));
  const float plate[]={bounds[0],bounds[1],bounds[2],bounds[1],bounds[0],bounds[3],bounds[2],bounds[3]};gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(plate),plate,GL_STREAM_DRAW);p.setUniformValue("solidColor",QVector4D(1,1,1,.5f));clear();gpu->glViewport(0,0,128,96);gpu->glDisable(GL_SCISSOR_TEST);
  unsigned calls=0;DrawHud(p.programId(),[&]{++calls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true);assert(calls==2);
  gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);std::vector<unsigned char>pixels(128*96*4);gpu->glReadPixels(0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());unsigned checked=0;
  for(int y=0;y<96;++y)for(int x=0;x<128;++x){const float sx=(x+.5f)*292/128,sy=(1-(y+.5f)/96)*214;bool edge=false;for(float d:{sx-bounds[0],sx-bounds[2],sy-bounds[1],sy-bounds[3]})if(std::abs(d)<2)edge=true;if(edge)continue;const bool inside=sx>bounds[0]&&sx<bounds[2]&&sy>bounds[1]&&sy<bounds[3];const auto at=(y*128+x)*4;assert(inside?std::abs(int(pixels[at+3])-128)<=1:pixels[at+3]==0);assert(pixels[at]==pixels[at+3]);++checked;}assert(checked>10000);
 }
 std::cout<<"Clipped late raster GPU PASS: four offscreen edges retain visible pixels at authored position, outside transparent, half-alpha and exact callback count\n";
 std::cout<<"Late large raster HUD GPU PASS: captured292x214 plate stays visible through half-area crossing, original white and half-alpha retained, transparent outside, source and HUD exactly once\n";
 // Explicit-background staging sprites on an established flat screen.
 VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=3893504;gDP.depthImageAddress=1233408;gDP.otherMode._u64=0;
 gDP.scissor.ulx=gDP.scissor.uly=10;gDP.scissor.lrx=310;gDP.scissor.lry=230;rmgxr::overlay::gSharedPhase.Reset();rmgxr::overlay::gSharedPhase.Backdrop();
 for(auto box:{std::array<float,4>{38,132,101,182},std::array<float,4>{42,132,105,208},std::array<float,4>{87,70,102,93}}){
  assert(rmgxr::overlay::ExplicitBackdropUI(box[0],box[1],box[2],box[3],true,true,false));
  const float quad[]{box[0],box[1],box[2],box[1],box[0],box[3],box[2],box[3]};gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(quad),quad,GL_STREAM_DRAW);p.setUniformValue("solid",1);p.setUniformValue("solidColor",QVector4D(1,1,1,.5f));clear();gpu->glViewport(0,0,128,96);gpu->glDisable(GL_SCISSOR_TEST);
  unsigned callbacks=0;DrawHud(p.programId(),[&]{++callbacks;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true);assert(callbacks==2);
  const int x=int((box[0]+box[2])*.5f*128/320),y=int((1-(box[1]+box[3])*.5f/240)*96);auto pixel=read(x,y);assert(pixel[0]>=127&&pixel[0]<=128&&pixel[3]>=127&&pixel[3]<=128);assert(read(2,2)[3]==0);
 }
 std::cout<<"Explicit staging UI GPU PASS: three captured small-sprite bounds on shared HUD, source+HUD once, natural half-alpha, transparent outside\n";
 // Bottom dialogue canvas is separate from the upper native world aperture.
 rmgxr::overlay::gSharedPhase.Reset();rmgxr::overlay::gSharedPhase.WorldScissor(3893504,{10,10,310,182});rmgxr::overlay::gSharedPhase.World();clear();unsigned dialogueCalls=0;
 const auto dialogue=[&](const std::array<float,4>&box,const QVector4D&color){assert(rmgxr::overlay::ExplicitBackdropUI(box[0],box[1],box[2],box[3],true,true,false));const float q[]{box[0],box[1],box[2],box[1],box[0],box[3],box[2],box[3]};gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(q),q,GL_STREAM_DRAW);p.setUniformValue("solidColor",color);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);DrawHud(p.programId(),[&]{++dialogueCalls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true);};
 gDP.otherMode.cycleType=G_CYC_COPY;
 for(int y=182;y<230;y+=6)dialogue({10.f,float(y),310.f,float(y+6)},QVector4D(0,0,1,.5f));
 gDP.otherMode.cycleType=G_CYC_1CYCLE;dialogue({41,186,216,219},QVector4D(1,1,1,1));
 assert(dialogueCalls==18&&!rmgxr::overlay::gSharedPhase.PureRaster());auto boxPixel=read(8,10);assert(boxPixel[2]>=127&&boxPixel[3]>=127);auto wordPixel=read(40,15);assert(wordPixel[0]==255&&wordPixel[3]==255);assert(read(64,50)[3]==0);
 std::cout<<"Reserved dialogue band GPU PASS: eight COPY rows+text on shared HUD, upper native aperture transparent, natural box alpha, source+HUD once, no full-frame flattening\n";
 // Masked screen words may overlay the world itself, not only a reserved band.
 rmgxr::overlay::gSharedPhase.Reset();rmgxr::overlay::gSharedPhase.WorldScissor(3893504,{10,10,310,230});rmgxr::overlay::gSharedPhase.World();gDP.otherMode.alphaCompare=G_AC_THRESHOLD;
 for(auto box:{std::array<float,4>{137,183,231,202},std::array<float,4>{89,167,127,180},std::array<float,4>{88,180,231,183},std::array<float,4>{128,167,141,179}}){
  assert(rmgxr::overlay::ExplicitBackdropUI(box[0],box[1],box[2],box[3],true,true,false));
  const float q[]{box[0],box[1],box[2],box[1],box[0],box[3],box[2],box[3]};gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(q),q,GL_STREAM_DRAW);p.setUniformValue("solidColor",QVector4D(1,1,1,.5f));clear();gpu->glViewport(0,0,128,96);gpu->glDisable(GL_SCISSOR_TEST);
  unsigned calls=0;DrawHud(p.programId(),[&]{++calls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true);assert(calls==2&&!rmgxr::overlay::gSharedPhase.PureRaster());
  const int x=int((box[0]+box[2])*.5f*128/320),y=int((1-(box[1]+box[3])*.5f/240)*96);auto pixel=read(x,y);assert(pixel[0]>=127&&pixel[3]>=127);assert(read(2,2)[3]==0);
 }
 gDP.otherMode.alphaCompare=G_AC_NONE;
 std::cout<<"Masked world-overlay UI GPU PASS: four captured word/underline rectangles, natural alpha, transparent outside, source+HUD once; world is not a flat menu\n";
 // A screen-staged 3D preview uses the ordinary source viewport packing
 // and the existing HUD depth attachment; later far surfaces cannot cover it.
 {
 QOpenGLShaderProgram staged;
 const auto vs=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;uniform vec2 centre;void main(){vec2 raw=aPosition.xy/aPosition.w;vec2 pixel=raw*vec2(160,-120)+centre;gl_Position=vec4((pixel/320.0-1.0)*aPosition.w,aPosition.z,aPosition.w);}");
 assert(staged.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));assert(staged.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nuniform vec4 ink;out vec4 color;void main(){color=ink;}"));assert(staged.link()&&staged.bind());
 GLuint depth;gpu->glGenRenderbuffers(1,&depth);gpu->glBindRenderbuffer(GL_RENDERBUFFER,depth);gpu->glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,128,96);
 gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[0]);gpu->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth);assert(gpu->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
 gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glClearDepthf(1);gpu->glClearColor(0,0,0,0);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 VI.width=320;VI.height=240;gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);gpu->glViewport(0,0,128,96);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthFunc(GL_LESS);
 gpu->glBindVertexArray(vao);gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,0,nullptr);gpu->glEnableVertexAttribArray(0);
 staged.setUniformValue("centre",QVector2D(226,156));
 unsigned callbacks=0;
 for(unsigned layer=0;layer<3;++layer){float z=layer==0?.5f:layer==1?.2f:.8f;const float quad[]{-40,-40,z*200,200,40,-40,z*200,200,-40,40,z*200,200,40,40,z*200,200};gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(quad),quad,GL_STREAM_DRAW);
  staged.setUniformValue("ink",layer==0?QVector4D(1,0,0,1):layer==1?QVector4D(0,1,0,1):QVector4D(0,0,1,1));
  DrawHud(staged.programId(),[&]{++callbacks;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,false,true);
 }
 assert(callbacks==6);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);unsigned char rgba[4];gpu->glReadPixels(90,34,1,1,GL_RGBA,GL_UNSIGNED_BYTE,rgba);assert(rgba[0]==0&&rgba[1]==255&&rgba[2]==0&&rgba[3]==255);
 gpu->glReadPixels(2,2,1,1,GL_RGBA,GL_UNSIGNED_BYTE,rgba);assert(rgba[3]==0);
 // Same production HUD path, map aperture centred105,115 instead of card226,156.
 gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[0]);gpu->glDepthMask(GL_TRUE);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);
 staged.setUniformValue("centre",QVector2D(105,115));staged.setUniformValue("ink",QVector4D(0,1,0,1));
 DrawHud(staged.programId(),[&]{++callbacks;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,false,true);
 gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);gpu->glReadPixels(42,50,1,1,GL_RGBA,GL_UNSIGNED_BYTE,rgba);assert(rgba[1]==255&&rgba[3]==255);
 gpu->glReadPixels(90,34,1,1,GL_RGBA,GL_UNSIGNED_BYTE,rgba);assert(rgba[3]==0);assert(callbacks==8);
 // Captured centred-viewport model card with camera-baked perspective.
 gDP.colorImage.width=320;gDP.colorImage.address=4040704;gDP.depthImageAddress=0;gDP.otherMode._u64=0x82c3f00553079ULL;gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=160;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=120;
 gDP.scissor.ulx=30;gDP.scissor.uly=62;gDP.scissor.lrx=82;gDP.scissor.lry=172;
 const float modelLens[]={4.25344849f,0,0,0,0,5.50192738f,-.244469717f,-.242523193f,0,-1.37541687f,-.977925003f,-.97013855f,0,0,375.459167f,412.310547f};std::copy(modelLens,modelLens+16,&gSP.matrix.projection[0][0]);
 rmgxr::overlay::gSharedPhase.Reset();rmgxr::overlay::gSharedPhase.spriteRasterCells.set();rmgxr::overlay::gSharedPhase.spriteRasterScope=rmgxr::overlay::DmaMenuScope();rmgxr::overlay::gSharedPhase.spriteRasterHudCanvas=true;
 staged.setUniformValue("centre",QVector2D(160,120));gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[0]);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);
 unsigned modelCalls=0;for(unsigned layer=0;layer<3;++layer){const float z=layer==0?.9f:layer==1?.85f:.95f;SPVertex v[4]{};u16 ix[]={0,1,2,2,1,3};mesh={v,4,ix,6,0x1403};float data[16]{};
  for(unsigned i=0;i<4;++i){v[i].x=((i&1?72.f:40.f)/160-1)*418;v[i].y=(1-(i&2?160.f:82.f)/120)*418;v[i].w=418;v[i].z=z*418;v[i].a=1;data[4*i]=v[i].x;data[4*i+1]=v[i].y;data[4*i+2]=v[i].z;data[4*i+3]=v[i].w;}
  assert(rmgxr::overlay::RasterModelPanelUI(mesh));gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(data),data,GL_STREAM_DRAW);staged.setUniformValue("ink",layer==0?QVector4D(1,0,0,1):layer==1?QVector4D(0,1,0,1):QVector4D(0,0,1,1));DrawHud(staged.programId(),[&]{++modelCalls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,false,true);
 }
 auto model=read(22,49);assert(model[1]==255&&model[0]==0&&model[2]==0&&model[3]==255&&read(100,49)[3]==0&&modelCalls==6);
 std::cout<<"Raster model card GPU PASS: captured camera/scissor policy, original full viewport positions character inside left card; near model occludes far, transparent surround, source once per draw\n";
 // Captured640x474 menu uses a146x212 inset viewport, not a full lens.
 {QOpenGLShaderProgram insetProgram;const auto insetVs=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;void main(){vec2 pixel=aPosition.xy/aPosition.w*vec2(73,-106)+vec2(505,174);gl_Position=vec4((pixel/320.-1.)*aPosition.w,aPosition.z,aPosition.w);}");
  assert(insetProgram.addShaderFromSourceCode(QOpenGLShader::Vertex,insetVs.c_str()));assert(insetProgram.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nuniform vec4 ink;out vec4 color;void main(){color=ink;}"));assert(insetProgram.link()&&insetProgram.bind());
  VI.width=gDP.colorImage.width=640;VI.height=474;gDP.colorImage.address=6291456;gDP.depthImageAddress=7340032;gDP.otherMode._u64=0x18ac1f0c192078ULL;gSP.geometryMode=2228741;
  const float preview[]{8.65727234f,0,0,0,0,-7.64891052f,0,0,0,0,1.01004028f,1,0,-.0000305175781f,35.4522552f,55};std::copy_n(preview,16,&gSP.matrix.projection[0][0]);
  gSP.viewport.vscale[0]=73;gSP.viewport.vscale[1]=106;gSP.viewport.vtrans[0]=505;gSP.viewport.vtrans[1]=174;
  gDP.scissor.ulx=432;gDP.scissor.uly=68;gDP.scissor.lrx=578;gDP.scissor.lry=280;rmgxr::overlay::gSharedPhase.Reset();rmgxr::overlay::gSharedPhase.explicitUi=true;
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[0]);gpu->glDepthMask(GL_TRUE);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);unsigned insetCalls=0;
  for(unsigned layer=0;layer<2;++layer){SPVertex v[4]{};u16 ix[]{0,1,2,2,1,3};mesh={v,4,ix,6,0x1403};float data[16]{};for(unsigned i=0;i<4;++i){v[i].x=data[4*i]=(i&1?12.f:-12.f);v[i].y=data[4*i+1]=(i&2?37.f:-1.f);v[i].w=data[4*i+3]=54;v[i].z=data[4*i+2]=34+layer*4;v[i].a=1;}
   assert(rmgxr::overlay::StagedPerspectiveUI(mesh)&&rmgxr::overlay::HudTriangles(mesh));gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(data),data,GL_STREAM_DRAW);insetProgram.setUniformValue("ink",layer?QVector4D(0,0,1,1):QVector4D(0,1,0,1));DrawHud(insetProgram.programId(),[&]{++insetCalls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,false,true);
  }
  auto pixel=read(101,65);assert(pixel[1]==255&&pixel[2]==0&&pixel[3]==255&&read(64,65)[3]==0&&insetCalls==4);std::cout<<"Inset shifted-W preview GPU PASS: captured aperture maps inside right menu card, near surface occludes far, transparent outside, source once\n";
  VI.width=gDP.colorImage.width=320;VI.height=240;gDP.depthImageAddress=0;gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=160;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=120;assert(staged.bind());
 }
 // Inset pixel-ortho menu model, with genuine varying surface depth.
 const float orthoModel[]={.00624084473f,0,0,0,0,-.00833129883f,0,0,0,0,-.00048828125f,0,-1,1,0,1};std::copy(orthoModel,orthoModel+16,&gSP.matrix.projection[0][0]);
 rmgxr::overlay::gSharedPhase.Reset();auto&canvas=rmgxr::overlay::gSharedPhase;canvas.spriteRasterScope=rmgxr::overlay::DmaMenuScope();
 for(unsigned y=1;y<11;++y)for(unsigned x=1;x<15;++x)canvas.spriteRasterCells.set(y*16+x);
 gDP.scissor.ulx=gDP.scissor.uly=18;gDP.scissor.lrx=302;gDP.scissor.lry=222;gDP.otherMode._u64=0x8ac4f00552079ULL;gSP.texture.on=1;gSP.geometryMode=2229253;
 staged.setUniformValue("centre",QVector2D(160,120));gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[0]);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);
 unsigned orthoCalls=0;for(unsigned layer=0;layer<2;++layer){SPVertex v[4]{};u16 ix[]={0,1,2,2,1,3};mesh={v,4,ix,6,0x1403};float data[16]{};
  for(unsigned i=0;i<4;++i){v[i].x=(i&1)?-.3f:-.5f;v[i].y=(i&2)?-.1f:-.3f;v[i].w=1.00001526f;v[i].z=(i&1?-.006f:-.01f)+layer*.1f;v[i].a=1;data[i*4]=v[i].x;data[i*4+1]=v[i].y;data[i*4+2]=v[i].z;data[i*4+3]=v[i].w;}
  assert(rmgxr::overlay::RasterOrthoModelUI(mesh)&&rmgxr::overlay::HudTriangles(mesh));gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(data),data,GL_STREAM_DRAW);staged.setUniformValue("ink",layer?QVector4D(0,0,1,1):QVector4D(0,1,0,1));DrawHud(staged.programId(),[&]{++orthoCalls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true,true);
 }
 auto orthoPixel=read(38,38);assert(orthoPixel[0]==0&&orthoPixel[1]==255&&orthoPixel[2]==0&&orthoPixel[3]==255&&read(90,70)[3]==0&&orthoCalls==4);
 std::cout<<"Inset ortho menu model GPU PASS: classifier to actual HUD draw, source screen placement, varying vertex depth occludes later far surface, transparent surround, source once per draw\n";
 // Affine pixel-camera intro model after an actual source-pixel UI seed.
 {
  const float headerP[]={.00624084473f,0,0,0,0,.00833129883f,0,0,0,0,-.000396728516f,0,0,0,-.937667847f,1};
  const float affineP[]={.00624084473f,0,0,0,0,.00755062094f,-.000167660415f,0,0,-.00352086872f,-.000359553378f,0,0,-.151014328f,-.937488377f,1};
  rmgxr::overlay::gSharedPhase.Reset();gDP.scissor.ulx=0;gDP.scissor.uly=46;gDP.scissor.lrx=320;gDP.scissor.lry=193;gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=160;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=120;
  std::copy(headerP,headerP+16,&gSP.matrix.projection[0][0]);gDP.otherMode._u64=0x982c3f0c184240ULL;gSP.geometryMode=2098181;
  SPVertex seed[6]{};for(unsigned i=0;i<6;++i){seed[i].x=i&1?.499f:-.499f;seed[i].y=i&2?.533f:.3f;seed[i].z=-.937667847f;seed[i].w=1;}mesh={seed,6,nullptr,0,0x1403};assert(rmgxr::overlay::HudTriangles(mesh));
  std::copy(affineP,affineP+16,&gSP.matrix.projection[0][0]);gDP.otherMode._u64=0x982c3f0c192478ULL;gSP.geometryMode=2229253;
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[0]);gpu->glDepthMask(GL_TRUE);gpu->glDisable(GL_SCISSOR_TEST);gpu->glClearColor(0,0,0,0);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthFunc(GL_LESS);unsigned affineCalls=0;
  for(unsigned layer=0;layer<2;++layer){SPVertex v[4]{};u16 ix[]={0,1,2,2,1,3};mesh={v,4,ix,6,0x1403};float data[16]{};
   for(unsigned i=0;i<4;++i){v[i].x=i&1?.28f:-.28f;v[i].y=i&2?.23f:-.53f;v[i].z=(i&1?-.94f:-.95f)+layer*.03f;v[i].w=v[i].a=1;data[4*i]=v[i].x;data[4*i+1]=v[i].y;data[4*i+2]=v[i].z;data[4*i+3]=1;}
   assert(rmgxr::overlay::AffinePixelModelUI(mesh)&&rmgxr::overlay::HudTriangles(mesh));gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(data),data,GL_STREAM_DRAW);staged.setUniformValue("ink",layer?QVector4D(0,0,1,1):QVector4D(0,1,0,1));DrawHud(staged.programId(),[&]{++affineCalls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true,true);
  }
  const auto pixel=read(64,40);assert(pixel[1]==255&&pixel[2]==0&&pixel[3]==255&&read(110,70)[3]==0&&affineCalls==4);assert(!rmgxr::overlay::gSharedPhase.world);
  std::cout<<"Affine menu model GPU PASS: captured rotated orthographic lens follows pixel UI on HUD at source position; near sloping face occludes later far face; transparent surround, source once, world not seeded\n";
 }
 // A second reflected camera must change only its HUD aperture, never primary eyes.
 {
  QOpenGLShaderProgram mirror;const auto vs=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;void main(){vec2 pixel=aPosition.xy/aPosition.w*vec2(-62,-46.5)+vec2(160,31);gl_Position=vec4((pixel/320.-1.)*aPosition.w,aPosition.z,aPosition.w);}");assert(mirror.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));assert(mirror.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nuniform vec4 ink;out vec4 color;void main(){color=ink;}"));assert(mirror.link());
  GLuint sceneFbo[3],sceneTex[3],sceneDepth[3];gpu->glGenFramebuffers(3,sceneFbo);gpu->glGenTextures(3,sceneTex);gpu->glGenRenderbuffers(3,sceneDepth);
  std::array<std::vector<unsigned char>,2>eyeColour;std::array<std::vector<float>,2>eyeDepth;
  for(unsigned i=0;i<3;++i){const unsigned size=i?16:640;gpu->glBindTexture(GL_TEXTURE_2D,sceneTex[i]);gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,size,size,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);gpu->glBindFramebuffer(GL_FRAMEBUFFER,sceneFbo[i]);gpu->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,sceneTex[i],0);gpu->glBindRenderbuffer(GL_RENDERBUFFER,sceneDepth[i]);gpu->glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,size,size);gpu->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,sceneDepth[i]);assert(gpu->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glClearColor(.1f*i,.2f,.7f,1);gpu->glClearDepthf(i?.2f*i:1.f);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);if(i){eyeColour[i-1].resize(16*16*4);eyeDepth[i-1].resize(16*16);gpu->glReadPixels(0,0,16,16,GL_RGBA,GL_UNSIGNED_BYTE,eyeColour[i-1].data());gpu->glReadPixels(0,0,16,16,GL_DEPTH_COMPONENT,GL_FLOAT,eyeDepth[i-1].data());}}
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[0]);gpu->glClearColor(0,0,0,0);gpu->glClearDepthf(1);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);gpu->glBindFramebuffer(GL_FRAMEBUFFER,sceneFbo[0]);gpu->glViewport(0,0,640,640);gpu->glScissor(98,16,124,30);gpu->glEnable(GL_SCISSOR_TEST);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthFunc(GL_LESS);gpu->glDisable(GL_BLEND);assert(mirror.bind());
  unsigned mirrorCalls=0;for(unsigned i=0;i<101;++i)rmgxr::scene_viewport::Dispatch(1,[&]{DrawHud(mirror.programId(),[&]{++mirrorCalls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true,true);});assert(mirrorCalls==0);
  for(unsigned layer=0;layer<3;++layer){float data[16]{};for(unsigned i=0;i<4;++i){data[i*4]=(i&1)?(layer==1?0.f:1.f):(layer==1?-.8f:-1.f);data[i*4+1]=(i&2)?1.f:-1.f;data[i*4+2]=layer==0?.6f:layer==1?.1f:.9f;data[i*4+3]=1;}
   gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(data),data,GL_STREAM_DRAW);mirror.setUniformValue("ink",layer==0?QVector4D(0,0,1,1):layer==1?QVector4D(1,0,0,1):QVector4D(0,1,0,1));rmgxr::scene_viewport::Dispatch(layer==1?2:0,[&]{DrawHud(mirror.programId(),[&]{++mirrorCalls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true,true);});
  }
  assert(mirrorCalls==6);auto right=read(76,84),left=read(51,84);assert(right[0]==255&&right[1]==0&&left[2]==255&&read(76,70)[3]==0&&read(35,84)[3]==0);
  // Same camera, new captured moving horizon crop9..21: still a HUD-only pass.
  gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[0]);gpu->glClearColor(0,0,0,0);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);gpu->glBindFramebuffer(GL_FRAMEBUFFER,sceneFbo[0]);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);gpu->glViewport(0,0,640,640);gpu->glScissor(98,9,124,12);gpu->glEnable(GL_SCISSOR_TEST);
  for(unsigned layer=0;layer<2;++layer){float data[16]{};for(unsigned i=0;i<4;++i){data[i*4]=(i&1)?(layer?0.f:1.f):(layer?-.8f:-1.f);data[i*4+1]=(i&2)?1.f:-1.f;data[i*4+2]=layer?.1f:.6f;data[i*4+3]=1;}gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(data),data,GL_STREAM_DRAW);mirror.setUniformValue("ink",layer?QVector4D(1,0,0,1):QVector4D(0,0,1,1));rmgxr::scene_viewport::Dispatch(0,[&]{DrawHud(mirror.programId(),[&]{++mirrorCalls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true,true);});}
  assert(mirrorCalls==10&&read(76,90)[0]==255&&read(51,90)[2]==255&&read(76,84)[3]==0);
  for(unsigned i=0;i<2;++i){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,sceneFbo[i+1]);std::vector<unsigned char>colour(16*16*4);std::vector<float>depth(16*16);gpu->glReadPixels(0,0,16,16,GL_RGBA,GL_UNSIGNED_BYTE,colour.data());gpu->glReadPixels(0,0,16,16,GL_DEPTH_COMPONENT,GL_FLOAT,depth.data());assert(colour==eyeColour[i]&&depth==eyeDepth[i]);}
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);gpu->glViewport(0,0,128,96);gpu->glDisable(GL_SCISSOR_TEST);gpu->glClearDepthf(1);gpu->glDeleteFramebuffers(3,sceneFbo);gpu->glDeleteTextures(3,sceneTex);gpu->glDeleteRenderbuffers(3,sceneDepth);assert(staged.bind());
  std::cout<<"Secondary scene HUD GPU PASS:101eye-only callbacks suppressed; source+HUD once for normal/clipped mirror; reflected source placement/scissor and near/far occlusion correct across30px and12px crops; two primary color+depth images byte-identical\n";
 }
 // Captured late Edo label panel: source pixel camera, W1/Z0, compare and write.
 const float labelPixel[]={.00624084473f,0,0,0,0,-.00833129883f,0,0,0,0,-.00498962402f,0,-1,1,0,1};std::copy(labelPixel,labelPixel+16,&gSP.matrix.projection[0][0]);rmgxr::overlay::gSharedPhase.Reset();rmgxr::overlay::gSharedPhase.World();gSP.texture.on=1;gSP.geometryMode=2098181;gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=320;gDP.scissor.lry=240;
 SPVertex labelVerts[4]{};u16 labelIx[]={0,1,2,2,1,3};mesh={labelVerts,4,labelIx,6,0x1403};float labelData[16]{};
 for(unsigned i=0;i<4;++i){auto&v=labelVerts[i];v.x=(i&1)?.0671844482f:-.864261627f;v.y=(i&2)?.883361816f:.633422852f;v.w=1;v.z=0;v.a=1;labelData[4*i]=v.x;labelData[4*i+1]=v.y;labelData[4*i+2]=0;labelData[4*i+3]=1;}
 assert(rmgxr::overlay::LateDepthPixelMeshUI(mesh));gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[0]);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(labelData),labelData,GL_STREAM_DRAW);staged.setUniformValue("centre",QVector2D(160,120));staged.setUniformValue("ink",QVector4D(1,0,0,1));unsigned labelCalls=0;
 DrawHud(staged.programId(),[&]{++labelCalls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,false,true);auto label=read(30,84);assert(label[0]==255&&label[3]==255&&read(100,50)[3]==0&&labelCalls==2);
 // Irregular decorative wedge at the left of the captured Edo label.
 SPVertex wedge[3]{};const float wedgeData[]={-.864261627f,.633422852f,0,1,-.494491577f,.883361816f,0,1,-.494491577f,.633422852f,0,1};
 for(unsigned i=0;i<3;++i){wedge[i].x=wedgeData[4*i];wedge[i].y=wedgeData[4*i+1];wedge[i].z=0;wedge[i].w=1;wedge[i].a=1;}
 struct Wedge{SPVertex*vertices;unsigned verticesCount;const void*elements=nullptr;unsigned elementsCount=0,elementsType=0x1403;} wedgeMesh{wedge,3};assert(rmgxr::overlay::LateDepthPixelMeshUI(wedgeMesh));
 gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[0]);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(wedgeData),wedgeData,GL_STREAM_DRAW);unsigned wedgeCalls=0;
 DrawHud(staged.programId(),[&]{++wedgeCalls;gpu->glDrawArrays(GL_TRIANGLES,0,3);},false,0,false,true);auto wedgeInside=read(27,80),wedgeOutside=read(11,89);assert(wedgeInside[0]==255&&wedgeInside[3]==255&&wedgeOutside[3]==0&&wedgeCalls==2);
 std::cout<<"Irregular label edge GPU PASS: triangular pixels visible inside original shape, transparent outside its shape, source once and source depth retained\n";
 std::cout<<"Late depth-writing label GPU PASS: captured pixel-plane bounds, red panel visible on HUD, source once, transparent surround and original depth state retained\n";
 assert(gpu->glIsEnabled(GL_DEPTH_TEST));GLint current;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&current);assert(GLuint(current)==fbo[1]);rmgxr::uniform_locations::Local().Remove(staged.programId());gpu->glDeleteRenderbuffers(1,&depth);
 std::cout<<"Staged 3D HUD GPU PASS: captured translated source viewport applied once, near preview occludes far surfaces, transparent outside, original source callbacks once, depth state restored\n";
 }
 // Explicit small BGIMAGE source quad reaches actual HUD at pixel location.
 p.bind();gpu->glBindVertexArray(vao);gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,0,nullptr);gpu->glEnableVertexAttribArray(0);
 VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=154624;gDP.depthImageAddress=1048576;gDP.otherMode._u64=0x82c7f0f0a4001ULL;gSP.geometryMode=8389124;gSP.textureTile[0]=&gDP.tiles[0];gDP.tiles[0].textureMode=TEXTUREMODE_BGIMAGE;rmgxr::overlay::gSharedPhase.Reset();
 SPVertex iconVerts[4]{};for(unsigned i=0;i<4;++i){iconVerts[i].x=(i&1)?77:34;iconVerts[i].y=(i&2)?108:66;iconVerts[i].w=1;iconVerts[i].a=0;iconVerts[i].modify=MODIFY_ALL;}
 struct ScreenParams{bool rmgxrScreenSpace=true,rmgxrScreenBackdrop=false;SPVertex*vertices;unsigned verticesCount=4;void*elements=nullptr;}screenIcon{true,false,iconVerts};assert(rmgxr::overlay::ScreenBgImageUI(screenIcon));
 const float imageIcon[]={34,66,77,66,34,108,77,108};gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(imageIcon),imageIcon,GL_STREAM_DRAW);p.setUniformValue("solid",1);p.setUniformValue("solidColor",QVector4D(0,1,0,1));
 clear();gpu->glViewport(0,0,128,96);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDisable(GL_DEPTH_TEST);gpu->glDisable(GL_BLEND);unsigned screenCalls=0;DrawHud(p.programId(),[&]{++screenCalls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true);
 auto iconCenter=read(22,61);assert(iconCenter[1]==255&&iconCenter[3]==255&&read(100,50)[3]==0&&screenCalls==2);
 std::cout<<"Small BGIMAGE HUD GPU PASS: explicit source pixel icon classification, original placement and opaque combiner alpha despite vertex alpha0, transparent surround and source once\n";
 // Decoded normal-texture objects before any world geometry, captured Z0/W1
 // and unused primitive-depth source. No stale projection enters HUD mapping.
 gDP.colorImage.address=1432768;gDP.depthImageAddress=2128064;gDP.otherMode._u64=0xac3000504245ULL;gSP.geometryMode=0;
 gSP.textureTile[1]=&gDP.tiles[1];gDP.tiles[0].textureMode=gDP.tiles[1].textureMode=TEXTUREMODE_NORMAL;rmgxr::overlay::gSharedPhase.Reset();
 for(unsigned i=0;i<4;++i){iconVerts[i].x=(i&1)?287:32;iconVerts[i].y=(i&2)?84:77;iconVerts[i].z=0;}
 assert(rmgxr::overlay::ScreenObjectUI(screenIcon)&&rmgxr::overlay::ScreenQuadUI(screenIcon));
 const float objectStrip[]={32,77,287,77,32,84,287,84};gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(objectStrip),objectStrip,GL_STREAM_DRAW);
 p.setUniformValue("solidColor",QVector4D(1,0,0,1));clear();unsigned objectCalls=0;
 unsigned char objectSourceBefore[4];gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[1]);gpu->glReadPixels(64,64,1,1,GL_RGBA,GL_UNSIGNED_BYTE,objectSourceBefore);
 DrawHud(p.programId(),[&]{++objectCalls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true);
 auto stripPixel=read(64,64);assert(stripPixel[0]==255&&stripPixel[3]==255&&read(64,50)[3]==0&&objectCalls==2);
 gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[1]);gpu->glReadPixels(64,64,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(std::equal(pixel,pixel+4,objectSourceBefore));
 std::cout<<"Screen object HUD GPU PASS: captured normal-texture strip classified before world, unused primitive-depth ignored, source pixel placement and alpha0 vertex retained, transparent surround, source once\n";
 // Captured primitive near sentinel HUD plates retain screen placement.
 gSP.viewport.vscale[2]=gSP.viewport.vtrans[2]=.499023438f;gDP.primDepth.z=0;gDP.otherMode._u64=0x2c4f0055307dULL;gSP.geometryMode=8388609;gDP.tiles[0].textureMode=TEXTUREMODE_NORMAL;
 assert(rmgxr::overlay::HudRect(24,188,72,220,true,false,false));const float health[]={24,188,72,188,24,220,72,220};gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(health),health,GL_STREAM_DRAW);p.setUniformValue("solidColor",QVector4D(0,1,0,1));clear();unsigned healthCalls=0;
 DrawHud(p.programId(),[&]{++healthCalls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true,true);auto healthPixel=read(19,14);assert(healthPixel[1]==255&&healthPixel[3]==255&&read(100,50)[3]==0&&healthCalls==2);
 std::cout<<"Primitive near HUD GPU PASS: captured depth-enabled health plate routes to source pixel position on HUD, opaque details/transparent surround/source once retained\n";
 // Source copy ignores unused combiner alpha; reproduce the old blank HUD.
 gDP.otherMode._u64=0x802c0f0f0a4000ULL;gDP.combine.mux=0x39fffffffffcf87cULL;
 const auto&m=gDP.otherMode;const bool proof=rmgxr::hud_blend::SourceColorCopy(m.cycleType,m.alphaCompare,m.cvgXAlpha,m.alphaCvgSel,m.c1_m1a,m.c1_m1b,m.c1_m2a,m.c1_m2b);assert(proof);
 assert(p.bind());p.setUniformValue("sourceCopy",1);p.setUniformValue("solid",1);p.setUniformValue("solidColor",QVector4D(.2f,.6f,1,0));
 gpu->glBindVertexArray(vao);gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,0,nullptr);
 const float tile[]={32,32,64,32,32,64,64,64};gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(tile),tile,GL_STREAM_DRAW);gpu->glDisable(GL_DEPTH_TEST);gpu->glDisable(GL_BLEND);gpu->glDisable(GL_SCISSOR_TEST);gpu->glViewport(0,0,128,96);
 gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);gpu->glClearColor(0,0,0,0);gpu->glClear(GL_COLOR_BUFFER_BIT);clear();unsigned calls=0;
 DrawHud(p.programId(),[&]{++calls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true,false,false);
 assert(read(19,77)[3]==0&&calls==2);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[1]);unsigned char original[4];gpu->glReadPixels(9,7,1,1,GL_RGBA,GL_UNSIGNED_BYTE,original);assert(original[0]>=50&&original[1]>=152&&original[2]==255);
 clear();calls=0;DrawHud(p.programId(),[&]{++calls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true,false,proof);
 auto tilePixel=read(19,77);assert(tilePixel[0]>=50&&tilePixel[0]<=52&&tilePixel[1]>=152&&tilePixel[1]<=154&&tilePixel[2]==255&&tilePixel[3]==255&&read(80,50)[3]==0&&calls==2);
 gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[1]);gpu->glReadPixels(9,7,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(std::equal(pixel,pixel+4,original));
 GLint modeAfter=9;gpu->glGetUniformiv(p.programId(),gpu->glGetUniformLocation(p.programId(),"uRMGXRHudPass"),&modeAfter);assert(modeAfter==0);
 p.setUniformValue("sourceCopy",0);p.setUniformValue("solidColor",QVector4D(1,0,0,.5f));clear();
 DrawHud(p.programId(),[&]{gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true,false,false);assert(read(19,77)[3]>=127&&read(19,77)[3]<=129);
 std::cout<<"Source-copy alpha GPU PASS:source-visible alpha0 RGB disappears with old natural HUD;exact copy proof restores opaque tile at source position;source pixels/callback count unchanged, transparent surround, pass reset and ordinary half-alpha retained\n";
 // Captured depth-writing ortho model: combiner alpha0 but alphaCvgSel1.
 gDP.otherMode._u64=0x982c3f0c192478ULL;
 assert(rmgxr::hud_blend::SourceCoverageAlpha(gDP.otherMode.cycleType,gDP.otherMode.alphaCompare,gDP.otherMode.cvgXAlpha,gDP.otherMode.alphaCvgSel,gDP.otherMode.depthCompare,gDP.otherMode.depthUpdate));
 p.setUniformValue("sourceCopy",1);p.setUniformValue("solidColor",QVector4D(.2f,.6f,1,0));p.setUniformValue("partialCoverage",0);clear();calls=0;
 DrawHud(p.programId(),[&]{++calls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true,true,false);
 auto modelPixel=read(19,77);assert(modelPixel[0]>=50&&modelPixel[1]>=152&&modelPixel[2]==255&&modelPixel[3]==255&&read(80,50)[3]==0&&calls==2);
 gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[1]);gpu->glReadPixels(9,7,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(std::equal(pixel,pixel+4,original));
 p.setUniformValue("partialCoverage",1);clear();DrawHud(p.programId(),[&]{gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true,true,false);auto edgePixel=read(19,77);assert(edgePixel[0]>=25&&edgePixel[0]<=27&&edgePixel[3]>=127&&edgePixel[3]<=129);p.setUniformValue("partialCoverage",0);
 // The same mode without depth ownership must keep the intentionally zero alpha.
 clear();DrawHud(p.programId(),[&]{gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true,false,false);assert(read(19,77)[3]==0);
 gpu->glGetUniformiv(p.programId(),gpu->glGetUniformLocation(p.programId(),"uRMGXRHudPass"),&modeAfter);assert(modeAfter==0);
 std::cout<<"Depth model coverage GPU PASS: captured982c alpha0/source coverage admission restores visible RGB; half coverage remains half transparent; outside transparent, source unchanged, original callback once, no override for non-depth UI, shader reset.\n";
 {
  GLuint radarFbo=0,radarTex=0;gpu->glGenFramebuffers(1,&radarFbo);gpu->glGenTextures(1,&radarTex);gpu->glBindTexture(GL_TEXTURE_2D,radarTex);gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,640,480,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);gpu->glBindFramebuffer(GL_FRAMEBUFFER,radarFbo);gpu->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,radarTex,0);assert(gpu->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
  gHudFramebuffer=radarFbo;gHudWidth=640;gHudHeight=480;VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=920960;gDP.depthImageAddress=8235008;gDP.textureImage.format=0;gDP.textureImage.size=2;gDP.otherMode._u64=0x800c3f00442048ULL;
  const float rects[][4]={{264,43,266,45},{264,43,266,45},{256,51,258,53},{256,50,258,52}};
  auto radarRead=[&](int x,int y){std::array<unsigned char,4>v{};gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,radarFbo);gpu->glReadPixels(x,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,v.data());return v;};
  for(const auto&r:rects){RectVertex q[4]{};float points[8];for(unsigned i=0;i<4;++i){q[i].x=points[2*i]=r[i&1?2:0];q[i].y=points[2*i+1]=r[i&2?3:1];}graphics::Context::DrawRectParameters batch{};batch.texrect=true;batch.vertices=q;batch.verticesCount=4;gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(points),points,GL_STREAM_DRAW);p.setUniformValue("solidColor",QVector4D(1,.2f,.1f,0));
   auto resetRadar=[&]{gpu->glBindFramebuffer(GL_FRAMEBUFFER,radarFbo);gpu->glDisable(GL_SCISSOR_TEST);gpu->glClearColor(0,0,0,0);gpu->glClear(GL_COLOR_BUFFER_BIT);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);gpu->glViewport(0,0,128,96);gpu->glDisable(GL_DEPTH_TEST);gpu->glDisable(GL_BLEND);};
   int x=int((r[0]+r[2])),y=int(480-r[1]-r[3]);resetRadar();DrawHud(p.programId(),[&]{gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true);assert(radarRead(x,y)[3]==0);
   std::vector<unsigned char>before(128*96*4),after(before.size());gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[1]);gpu->glReadPixels(0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,before.data());resetRadar();calls=0;
   {RasterDotCoverageScope scope(batch);assert(gRasterDotCoverage);DrawHud(p.programId(),[&]{++calls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true);}
   assert(!gRasterDotCoverage);auto dot=radarRead(x,y);assert(dot[0]==255&&dot[3]==255&&radarRead(0,0)[3]==0&&calls==2);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[1]);gpu->glReadPixels(0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,after.data());assert(before==after);
   resetRadar();p.setUniformValue("partialCoverage",1);{RasterDotCoverageScope scope(batch);DrawHud(p.programId(),[&]{gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true);}dot=radarRead(x,y);assert(dot[0]>=127&&dot[0]<=129&&dot[3]>=127&&dot[3]<=129);p.setUniformValue("partialCoverage",0);
  }
  gHudFramebuffer=fbo[0];gHudWidth=128;gHudHeight=96;gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);gpu->glDeleteFramebuffers(1,&radarFbo);gpu->glDeleteTextures(1,&radarTex);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(tile),tile,GL_STREAM_DRAW);
  std::cout<<"Raster radar dot GPU PASS:4 captured pixel rectangles, alpha0 invisible before/coverage visible after, partial edges retained, transparent surround, desktop pixels unchanged, callbacks once and scope restored\n";
 }
 // Captured scaled avatars retain the existing one-cycle source-copy proof.
 gDP.otherMode._u64=0x803c0f0f0a4000ULL;
 const auto&two=gDP.otherMode;const bool twoProof=rmgxr::hud_blend::SourceColorCopy(two.cycleType,two.alphaCompare,two.cvgXAlpha,two.alphaCvgSel,two.c1_m1a,two.c1_m1b,two.c1_m2a,two.c1_m2b);assert(twoProof);
 p.setUniformValue("sourceCopy",1);p.setUniformValue("solidColor",QVector4D(.2f,.6f,1,0));clear();calls=0;
 DrawHud(p.programId(),[&]{++calls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true,false,twoProof);
 tilePixel=read(19,77);assert(tilePixel[0]>=50&&tilePixel[1]>=152&&tilePixel[2]==255&&tilePixel[3]==255&&read(80,50)[3]==0&&calls==2);
 gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[1]);gpu->glReadPixels(9,7,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(std::equal(pixel,pixel+4,original));
 gpu->glGetUniformiv(p.programId(),gpu->glGetUniformLocation(p.programId(),"uRMGXRHudPass"),&modeAfter);assert(modeAfter==0);
 std::cout<<"Avatar source-copy HUD GPU PASS: captured803c blender proof keeps alpha0 sourceRGB opaque onHUD; sourceRGB/callback count unchanged, transparent outside, override reset\n";
 assert(gpu->glGetError()==GL_NO_ERROR);
 assert(hudLocationQueries==5);rmgxr::uniform_locations::Local().Remove(p.programId());
 std::cout<<"HUD uniform lifetime GPU PASS: five source uniform lookups total across repeated HUD draws, including missing native uniform\n";
 std::cout<<"Shared role -> actual combiner coverage-alpha + DrawHud GPU PASS: no ROM whitelist; reproduced opaque border with pass OFF, transparent border ON, original black ink retained, pause and bounded panel alpha 140 retained, uniform reset before desktop; icon detail retained, icon border transparent, whole HUD outside icon transparent; transparent background, premultiplied half-alpha, original desktop draw, exact depth/cull/blend/viewport restoration\n";
 // Full source COPY samples a framebuffer background independently of desktop
 // viewport and producer storage size; ordinary framebuffer feedback declines.
 {QOpenGLShaderProgram sampled;const auto vs=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;out vec2 uv;void main(){uv=vec2(aPosition.x/320.,(aPosition.y-7.)/240.);gl_Position=vec4(aPosition.xy/320.-1.,0,1);}");
  assert(sampled.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));assert(sampled.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nuniform sampler2D image;in vec2 uv;out vec4 color;void main(){color=texture(image,uv);}"));assert(sampled.link()&&sampled.bind());sampled.setUniformValue("image",0);
  VI.width=gDP.colorImage.width=320;VI.height=237;gDP.colorImage.address=1;gDP.depthImageAddress=2;gSP.geometryMode=0;gDP.otherMode._u64=0x202cff00000001ULL;rmgxr::overlay::gSharedPhase.Reset();
  gDP.scissor.ulx=0;gDP.scissor.uly=7;gDP.scissor.lrx=320;gDP.scissor.lry=239;gDPTile tile{};tile.textureMode=TEXTUREMODE_FRAMEBUFFER_BG;tile.frameBufferAddress=3;gSP.textureTile[0]=&tile;
  SPVertex v[4]{};for(unsigned i=0;i<4;++i){v[i].x=i&1?320.f:0;v[i].y=i&2?239.f:7;v[i].s=i&1?320.f:0;v[i].t=i&2?232.f:0;v[i].w=1;v[i].modify=MODIFY_ALL;}
  struct ImageParams{SPVertex*vertices;unsigned verticesCount=4;const void*elements=nullptr;bool rmgxrScreenSpace=true,rmgxrScreenBackdrop=true;};ImageParams image{v};assert(rmgxr::overlay::SampledCopyBackground(image)&&!rmgxr::overlay::ScreenBgImageUI(image));
  gpu->glBindVertexArray(vao);gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);const float quad[]{0,7,320,7,0,239,320,239};gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(quad),quad,GL_STREAM_DRAW);gpu->glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,0,nullptr);gpu->glEnableVertexAttribArray(0);
  GLuint producer,producerFbo;gpu->glGenTextures(1,&producer);gpu->glGenFramebuffers(1,&producerFbo);std::vector<unsigned char>reference;
  unsigned pass=0;for(unsigned size:{32U,160U,320U}){const unsigned height=size*3/4;std::vector<unsigned char>rgba(size*height*4);for(unsigned y=0;y<height;++y)for(unsigned x=0;x<size;++x){const unsigned at=(y*size+x)*4;rgba[at]=x<size/2?255:0;rgba[at+1]=y<height/2?255:0;rgba[at+2]=x>=size/2?255:0;rgba[at+3]=255;}
   gpu->glActiveTexture(GL_TEXTURE0);gpu->glBindTexture(GL_TEXTURE_2D,producer);gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,size,height,0,GL_RGBA,GL_UNSIGNED_BYTE,rgba.data());gpu->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);gpu->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);gpu->glBindFramebuffer(GL_FRAMEBUFFER,producerFbo);gpu->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,producer,0);assert(gpu->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
   gpu->glDisable(GL_SCISSOR_TEST);gpu->glDisable(GL_DEPTH_TEST);gpu->glDisable(GL_CULL_FACE);gpu->glDisable(GL_BLEND);gpu->glClearColor(0,0,0,0);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[0]);gpu->glClear(GL_COLOR_BUFFER_BIT);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);gpu->glClear(GL_COLOR_BUFFER_BIT);const unsigned view=pass==0?96:pass==1?128:256;gpu->glViewport(0,0,view,view*3/4);
   auto draw=[&]{gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);};draw();std::vector<unsigned char>original(128*96*4);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[1]);gpu->glReadPixels(0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,original.data());gpu->glClear(GL_COLOR_BUFFER_BIT);unsigned calls=0;DrawHud(sampled.programId(),[&]{++calls;draw();},false,0,true);assert(calls==2);
   std::vector<unsigned char>current(128*96*4),hud(128*96*4);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[1]);gpu->glReadPixels(0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,current.data());assert(current==original);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);gpu->glReadPixels(0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,hud.data());if(reference.empty())reference=hud;else assert(hud==reference);assert(read(32,50)[3]==255&&read(64,95)[3]==0);++pass;
  }
  rmgxr::uniform_locations::Local().Remove(sampled.programId());gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);gpu->glDeleteFramebuffers(1,&producerFbo);gpu->glDeleteTextures(1,&producer);gSP.textureTile[0]=nullptr;assert(gpu->glGetError()==GL_NO_ERROR);std::cout<<"Explicit HUD compositor sampling GPU PASS (default route is background): three producer sizes and desktop viewports give identical opaque background, inset transparent, source pixels/callback once unchanged\n";
 }

 // Forced combined pixel lens with a zero ordinary projection: actual captured
 // name/meter panels must reach HUD at their original raster positions.
 {QOpenGLShaderProgram forced;
  const auto vertex=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;layout(location=1)in vec2 aUV;out vec2 uv;void main(){uv=aUV;gl_Position=vec4((aPosition.x*240.+240.)/320.-1.,(-aPosition.y*120.+120.)/320.-1.,0,1);}");
  assert(forced.addShaderFromSourceCode(QOpenGLShader::Vertex,vertex.c_str()));assert(forced.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nin vec2 uv;uniform vec4 shade;out vec4 color;void main(){color=shade;if(fract(uv.x*.25)<.05)color.a=0.;}"));assert(forced.link()&&forced.bind());
  VI.width=gDP.colorImage.width=480;VI.height=240;gDP.colorImage.address=3733504;gDP.depthImageAddress=1;gSP.texture.on=1;gSP.geometryMode=1028;gSP.matrix.modelViewi=0;gSP.matrix.rmgxrForcedCombined=true;
  std::fill_n(&gSP.matrix.projection[0][0],16,0);std::copy_n(forcedHudCombined,16,&gSP.matrix.combined[0][0]);for(unsigned i=0;i<16;++i)(&gSP.matrix.modelView[0][0][0])[i]=i%5==0?1:0;
  gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=240;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=120;gSP.textureTile[0]=gSP.textureTile[1]=nullptr;rmgxr::overlay::gSharedPhase.Reset();rmgxr::overlay::gSharedPhase.world=rmgxr::overlay::gSharedPhase.geometry=true;
  gpu->glBindVertexArray(vao);gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,10*sizeof(float),nullptr);gpu->glEnableVertexAttribArray(0);gpu->glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,10*sizeof(float),(void*)(4*sizeof(float)));gpu->glEnableVertexAttribArray(1);
  unsigned index=0;for(const auto&row:forcedHudVertices){gDP.otherMode._u64=forcedHudModes[index++];SPVertex v[6]{};for(unsigned i=0;i<6;++i){v[i].x=row[i][0];v[i].y=row[i][1];v[i].z=row[i][2];v[i].w=row[i][3];v[i].a=row[i][9];}
   struct Mesh{SPVertex*vertices;unsigned verticesCount=6;void*elements=nullptr;unsigned elementsCount=0,elementsType=0;};assert(rmgxr::overlay::HudTriangles(Mesh{v})&&!rmgxr::overlay::PixelUI());
   gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(row),row,GL_STREAM_DRAW);forced.setUniformValue("shade",QVector4D(row[0][6],row[0][7],row[0][8],row[0][9]));gpu->glDisable(GL_SCISSOR_TEST);gpu->glDisable(GL_DEPTH_TEST);gpu->glDisable(GL_CULL_FACE);gpu->glEnable(GL_BLEND);gpu->glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);gpu->glClearColor(0,0,0,0);
   for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glClear(GL_COLOR_BUFFER_BIT);}gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);gpu->glViewport(0,0,128,96);
   auto draw=[&]{gpu->glDrawArrays(GL_TRIANGLES,0,6);};draw();std::vector<unsigned char>original(128*96*4),after(original.size()),hud(original.size());gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[1]);gpu->glReadPixels(0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,original.data());gpu->glClear(GL_COLOR_BUFFER_BIT);unsigned originals=0,huds=0;
   DrawHud(forced.programId(),[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);if(f==GLint(fbo[0]))++huds;else ++originals;draw();},false,0,true);
   assert(originals==1&&huds==1);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[1]);gpu->glReadPixels(0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,after.data());assert(after==original);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);gpu->glReadPixels(0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,hud.data());
   float l=1,r=-1,b=1,t=-1;for(const auto&q:row){l=std::min(l,q[0]);r=std::max(r,q[0]);b=std::min(b,q[1]);t=std::max(t,q[1]);}unsigned visible=0;
   for(unsigned y=0;y<96;++y)for(unsigned x=0;x<128;++x)if(hud[(y*128+x)*4+3]){++visible;const float nx=(x+.5f)/64-1,ny=(y+.5f)/48-1;assert(nx>=l-.016f&&nx<=r+.016f&&ny>=b-.022f&&ny<=t+.022f);}assert(visible>0&&hud[3]==0);
  }
  rmgxr::uniform_locations::Local().Remove(forced.programId());gpu->glDisableVertexAttribArray(1);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);assert(gpu->glGetError()==GL_NO_ERROR);std::cout<<"Forced pixel HUD GPU PASS: seven captured name/meter/word panels visible at original480x240 raster positions, transparent outside, original source pixels unchanged and source/HUD once\n";
 }

 // Captured read-only depth font rectangles use the shared HUD at source XY.
 {
  QOpenGLShaderProgram glyph;
  const auto vertex=rmgxr::DirectProjectionVertex("#version 330 core\nuniform vec4 rect;out vec2 uv;void main(){uv=vec2(gl_VertexID&1,(gl_VertexID>>1)&1);vec2 xy=mix(rect.xy,rect.zw,uv);gl_Position=vec4((xy-vec2(320.))/320.,0,1);}");
  assert(glyph.addShaderFromSourceCode(QOpenGLShader::Vertex,vertex.c_str()));assert(glyph.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nin vec2 uv;out vec4 color;void main(){float a=(uv.x>.15&&uv.x<.85&&uv.y>.1&&uv.y<.9)?1.:0.;color=vec4(1,1,1,a);}"));assert(glyph.link()&&glyph.bind());
  VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=2097152;gDP.depthImageAddress=1943552;gDP.otherMode._u64=0x2c3f00504a50ULL;gDP.textureImage.format=G_IM_FMT_I;gSP.geometryMode=517;gSP.texture.on=1;gSP.matrix.rmgxrForcedCombined=false;
  const float lens[]={1.81065369f,0,0,0,0,2.41419983f,0,0,0,0,1.00802612f,1,0,0,-200.803207f,0};std::copy_n(lens,16,&gSP.matrix.projection[0][0]);gSP.viewport.vscale[2]=gSP.viewport.vtrans[2]=.499023438f;gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=320;gDP.scissor.lry=240;gSP.textureTile[0]=gSP.textureTile[1]=nullptr;rmgxr::overlay::gSharedPhase.Reset();rmgxr::overlay::gSharedPhase.World();
  gpu->glDisable(GL_SCISSOR_TEST);gpu->glDisable(GL_CULL_FACE);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthMask(GL_FALSE);gpu->glEnable(GL_BLEND);gpu->glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);gpu->glClearColor(0,0,0,0);
  for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glClear(GL_COLOR_BUFFER_BIT);}gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);gpu->glViewport(0,0,128,96);
  auto draw=[&]{gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);};
  for(const auto&r:readonlyGlyphRects){glyph.setUniformValue("rect",QVector4D(r[0],r[1],r[2],r[3]));draw();}
  std::vector<unsigned char>reference(128*96*4),after(reference.size()),hud(reference.size());gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[1]);gpu->glReadPixels(0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,reference.data());gpu->glClear(GL_COLOR_BUFFER_BIT);unsigned originals=0,huds=0;
  for(const auto&r:readonlyGlyphRects){assert(rmgxr::overlay::HudRect(r[0],r[1],r[2],r[3],true,false,false));glyph.setUniformValue("rect",QVector4D(r[0],r[1],r[2],r[3]));DrawHud(glyph.programId(),[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);if(f==GLint(fbo[0]))++huds;else ++originals;draw();},false,0,true,true);}
  assert(originals==std::size(readonlyGlyphRects)&&huds==originals);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[1]);gpu->glReadPixels(0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,after.data());assert(after==reference);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);gpu->glReadPixels(0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,hud.data());assert(hud[3]==0);
  for(const auto&r:readonlyGlyphRects){const int cx=int((r[0]+r[2])*.5f/320*128),cy=int((1-(r[1]+r[3])*.5f/240)*96);bool visible=false;for(int y=cy-1;y<=cy+1;++y)for(int x=cx-1;x<=cx+1;++x)if(x>=0&&y>=0&&x<128&&y<96)visible|=hud[(y*128+x)*4+3]>0;assert(visible);}
  assert(gpu->glIsEnabled(GL_DEPTH_TEST));GLboolean mask=1;gpu->glGetBooleanv(GL_DEPTH_WRITEMASK,&mask);assert(!mask);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);rmgxr::uniform_locations::Local().Remove(glyph.programId());assert(gpu->glGetError()==GL_NO_ERROR);
  std::cout<<"Read-only depth glyph GPU PASS:133 captured bounds onHUD with stale perspective, source pixels unchanged/source once, transparent surround, depth state restored\n";
 }

 // Padded near-depth picture rows and their late solid masks stay one canvas.
 {
  QOpenGLShaderProgram picture;
  const auto vertex=rmgxr::DirectProjectionVertex("#version 330 core\nuniform vec4 rect;out float x;void main(){vec2 q=vec2(gl_VertexID&1,(gl_VertexID>>1)&1);vec2 xy=mix(rect.xy,rect.zw,q);x=xy.x/320.;gl_Position=vec4((xy-vec2(320.))/320.,0,1);}");
  assert(picture.addShaderFromSourceCode(QOpenGLShader::Vertex,vertex.c_str()));assert(picture.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nin float x;uniform float row;uniform int mask;out vec4 color;void main(){color=mask!=0?vec4(0,0,0,1):vec4(x,row,1,1);}"));assert(picture.link()&&picture.bind());
  VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=2250752;gDP.depthImageAddress=1943552;gSP.geometryMode=517;gSP.texture.on=1;gSP.textureTile[0]=gSP.textureTile[1]=nullptr;gDP.primDepth.z=0;gDP.textureImage.format=G_IM_FMT_RGBA;gSP.viewport.vscale[2]=gSP.viewport.vtrans[2]=.499023438f;gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=320;gDP.scissor.lry=240;
  auto clearTargets=[&]{gpu->glDisable(GL_SCISSOR_TEST);gpu->glClearColor(0,0,0,0);for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glClear(GL_COLOR_BUFFER_BIT);}gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);gpu->glViewport(0,0,128,128);gpu->glScissor(0,0,64,48);gpu->glEnable(GL_SCISSOR_TEST);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthMask(GL_TRUE);gpu->glDisable(GL_CULL_FACE);gpu->glEnable(GL_BLEND);gpu->glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);};
  unsigned originals=0,huds=0;auto draw=[&]{gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);};
  auto scene=[&](bool native){rmgxr::overlay::gSharedPhase.Reset();rmgxr::overlay::gSharedPhase.World();gDP.otherMode._u64=0xc3f00504a55ULL;picture.setUniformValue("mask",0);
   auto dispatch=[&]{if(!native){draw();return;}DrawHud(picture.programId(),[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);if(f==GLint(fbo[0]))++huds;else ++originals;draw();},false,0,true,true);};
   for(unsigned row=0;row<40;++row){if(native)assert(rmgxr::overlay::HudRect(0,row*6,328,(row+1)*6,true,false,false));picture.setUniformValue("rect",QVector4D(0,row*6,328,(row+1)*6));picture.setUniformValue("row",(row+1)/40.f);dispatch();}
   gDP.otherMode._u64=0xc3f00552231ULL;gDP.combine.mux=0x39fffffffffdf6fbULL;gDP.primColor.a=1;picture.setUniformValue("mask",1);
   for(const auto&r:{QVector4D(0,0,319,30),QVector4D(0,210,319,239)}){if(native)assert(rmgxr::overlay::HudFillRect(r.x(),r.y(),r.z(),r.w()));picture.setUniformValue("rect",r);dispatch();}
  };
  clearTargets();scene(false);std::vector<unsigned char>reference(128*96*4),after(reference.size()),hud(reference.size());gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[1]);gpu->glReadPixels(0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,reference.data());
  clearTargets();scene(true);assert(originals==42&&huds==42);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[1]);gpu->glReadPixels(0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,after.data());assert(after==reference);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);gpu->glReadPixels(0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,hud.data());
  for(int x:{20,64,120})for(int y:{5,48,90}){auto at=(y*128+x)*4;assert(hud[at+3]==255);if(y==48){assert(hud[at+2]==255&&std::abs(int(hud[at])-int(std::lround((x+.5f)/128*255)))<=1&&std::abs(int(hud[at+1])-128)<=1);}else assert(hud[at]==0&&hud[at+1]==0&&hud[at+2]==0);}
  GLint viewport[4],scissor[4];gpu->glGetIntegerv(GL_VIEWPORT,viewport);gpu->glGetIntegerv(GL_SCISSOR_BOX,scissor);assert(viewport[2]==128&&viewport[3]==128&&scissor[2]==64&&scissor[3]==48);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);rmgxr::uniform_locations::Local().Remove(picture.programId());assert(gpu->glGetError()==GL_NO_ERROR);
  std::cout<<"Foreground picture GPU PASS:40 padded rows +2masks onHUD, exact source pixels/callback once, source scissor retained, horizontal artwork gradient unstretched and masks ordered above image\n";
 }

 // Captured primitive-only read-only-depth dialog panel and red selection.
 {
  QOpenGLShaderProgram panel;
  const auto vertex=rmgxr::DirectProjectionVertex("#version 330 core\n uniform vec4 rect;void main(){vec2 q=vec2(gl_VertexID&1,(gl_VertexID>>1)&1);vec2 xy=mix(rect.xy,rect.zw,q);gl_Position=vec4((xy-vec2(320.))/320.,0,1);}");
  assert(panel.addShaderFromSourceCode(QOpenGLShader::Vertex,vertex.c_str()));assert(panel.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\n uniform vec4 primitive;out vec4 color;void main(){color=primitive;}"));assert(panel.link()&&panel.bind());
  VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=3887104;gDP.depthImageAddress=1310720;gSP.geometryMode=2163717;gDP.otherMode._u64=0x82c0f005049d8ULL;gDP.combine.mux=0x39fffffffffdf6fbULL;gSP.viewport.vscale[2]=gSP.viewport.vtrans[2]=.499023438f;gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=320;gDP.scissor.lry=240;
  auto clear=[&]{gpu->glDisable(GL_SCISSOR_TEST);gpu->glDisable(GL_DEPTH_TEST);gpu->glClearColor(0,0,0,0);for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glClear(GL_COLOR_BUFFER_BIT);}gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);gpu->glViewport(0,0,128,128);gpu->glScissor(0,0,64,48);gpu->glEnable(GL_SCISSOR_TEST);gpu->glEnable(GL_BLEND);gpu->glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);gpu->glDepthMask(GL_FALSE);};
  unsigned sourceCalls=0,hudCalls=0;
  auto scene=[&](bool native){rmgxr::overlay::gSharedPhase.Reset();rmgxr::overlay::gSharedPhase.World();for(auto r:primitiveHudRects){if(r.a<=0||(r.x1-r.x0)*(r.y1-r.y0)>=320*240*.5f)continue;gDP.primColor.r=r.r;gDP.primColor.g=r.g;gDP.primColor.b=r.b;gDP.primColor.a=r.a;panel.setUniformValue("rect",QVector4D(r.x0,r.y0,r.x1,r.y1));panel.setUniformValue("primitive",QVector4D(r.r,r.g,r.b,r.a));if(!native){gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);continue;}assert(rmgxr::overlay::HudRect(r.x0,r.y0,r.x1,r.y1,true,false,false));DrawHud(panel.programId(),[&]{GLint target;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&target);if(target==GLint(fbo[0]))++hudCalls;else ++sourceCalls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true,true);}};
  std::vector<unsigned char>reference(128*96*4),actual(reference.size()),hud(reference.size());clear();scene(false);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[1]);gpu->glReadPixels(0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,reference.data());clear();scene(true);assert(sourceCalls==6&&hudCalls==6);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[1]);gpu->glReadPixels(0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,actual.data());assert(actual==reference);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);gpu->glReadPixels(0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,hud.data());
  const auto at=[&](int x,int y){return &hud[(y*128+x)*4];};assert(at(40,20)[0]==0&&std::abs(int(at(40,20)[3])-128)<=1);assert(std::abs(int(at(75,12)[0])-63)<=2&&std::abs(int(at(75,12)[3])-159)<=2);assert(at(64,60)[3]==0);
  GLboolean mask;gpu->glGetBooleanv(GL_DEPTH_WRITEMASK,&mask);assert(!mask);GLint viewport[4],scissor[4];gpu->glGetIntegerv(GL_VIEWPORT,viewport);gpu->glGetIntegerv(GL_SCISSOR_BOX,scissor);assert(viewport[2]==128&&viewport[3]==128&&scissor[2]==64&&scissor[3]==48);rmgxr::uniform_locations::Local().Remove(panel.programId());assert(gpu->glGetError()==GL_NO_ERROR);
  std::cout<<"Primitive dialog HUD GPU PASS:6captured panel/border/red rectangles, natural ordered alpha, transparent surround, original source pixels and source/HUD calls once, GL viewport/scissor/depthmask restored\n";
 }

 // Local affine map preserves its original small scissor on the HUD.
 {
  QOpenGLShaderProgram map;
  const auto vertex=rmgxr::DirectProjectionVertex("#version 330 core\n layout(location=0)in vec4 aPosition;void main(){gl_Position=aPosition;gl_Position.xy=gl_Position.xy*vec2(160,-120)+vec2(160,120)*gl_Position.ww;gl_Position.xy=(gl_Position.xy-vec2(320)*gl_Position.ww)/320.;}");
  assert(map.addShaderFromSourceCode(QOpenGLShader::Vertex,vertex.c_str()));assert(map.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\n out vec4 color;void main(){color=vec4(.1,.8,.3,.55);}"));assert(map.link()&&map.bind());
  VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=3887104;gDP.depthImageAddress=1310720;gDP.otherMode._u64=0x82cff00504340ULL;gSP.geometryMode=1024;gSP.textureTile[0]=gSP.textureTile[1]=nullptr;std::copy_n(localMapProjection,16,&gSP.matrix.projection[0][0]);gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=160;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=120;gDP.scissor.ulx=197;gDP.scissor.uly=143;gDP.scissor.lrx=277;gDP.scissor.lry=223;
  const int vp[]{0,0,128,128},clip[]{39,28,17,17};rmgxr::camera::Matrix identity{};identity[0]=identity[5]=identity[10]=identity[15]=1;const auto hudClip=rmgxr::raster_mapping::ProjectScissor(vp,clip,rmgxr::raster_mapping::SourceToNdc(320,240,false),identity.data(),128,96);
  auto clear=[&]{gpu->glDisable(GL_SCISSOR_TEST);gpu->glDisable(GL_DEPTH_TEST);gpu->glClearColor(0,0,0,0);for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glClear(GL_COLOR_BUFFER_BIT);}gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);gpu->glViewport(0,0,128,128);gpu->glScissor(39,28,17,17);gpu->glEnable(GL_SCISSOR_TEST);gpu->glEnable(GL_BLEND);gpu->glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);gpu->glDepthMask(GL_FALSE);};
  SPVertex points[4]{};u16 indices[]{0,1,2,2,1,3};struct MapParams{SPVertex*vertices;unsigned verticesCount;const void*elements;unsigned elementsCount,elementsType;};MapParams params{points,4,indices,6,0x1403};unsigned sourceCalls=0,hudCalls=0;
  auto scene=[&](bool native){rmgxr::overlay::gSharedPhase.Reset();rmgxr::overlay::gSharedPhase.World();for(auto batch:localMapBatches){float data[24]{};for(unsigned i=0;i<4;++i){auto&v=points[i];v.x=i&1?batch.x1:batch.x0;v.y=i&2?batch.y1:batch.y0;v.z=i&1?batch.z1:batch.z0;v.w=1;v.a=1;}for(unsigned i=0;i<6;++i){const auto&v=points[indices[i]];data[i*4]=v.x;data[i*4+1]=v.y;data[i*4+2]=v.z;data[i*4+3]=1;}gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(data),data,GL_STREAM_DRAW);gpu->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,0,nullptr);if(!native){gpu->glDrawArrays(GL_TRIANGLES,0,6);continue;}assert(rmgxr::overlay::LocalAffineMapUI(params));DrawHud(map.programId(),[&]{GLint target;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&target);if(target==GLint(fbo[0]))++hudCalls;else ++sourceCalls;gpu->glDrawArrays(GL_TRIANGLES,0,6);},false,0,true,false);}};
  std::vector<unsigned char>reference(128*96*4),actual(reference.size()),hud(reference.size());clear();scene(false);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[1]);gpu->glReadPixels(0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,reference.data());clear();scene(true);assert(sourceCalls==71&&hudCalls==71);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[1]);gpu->glReadPixels(0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,actual.data());assert(actual==reference);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);gpu->glReadPixels(0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,hud.data());unsigned visible=0;for(int y=0;y<96;++y)for(int x=0;x<128;++x){const auto at=(y*128+x)*4;if(hud[at+3]){++visible;assert(x>=hudClip[0]&&x<hudClip[0]+hudClip[2]&&y>=hudClip[1]&&y<hudClip[1]+hudClip[3]);assert(hud[at+1]>hud[at]);}}assert(visible>20);
  GLint restoredVp[4],restoredClip[4];gpu->glGetIntegerv(GL_VIEWPORT,restoredVp);gpu->glGetIntegerv(GL_SCISSOR_BOX,restoredClip);assert(restoredVp[2]==128&&restoredVp[3]==128&&restoredClip[0]==39&&restoredClip[1]==28&&restoredClip[2]==17&&restoredClip[3]==17);rmgxr::uniform_locations::Local().Remove(map.programId());assert(gpu->glGetError()==GL_NO_ERROR);
  std::cout<<"Local affine map GPU PASS:71synthetic quads at captured bounds/Z, measured rotated source lens, small scissor retained onHUD, original pixels/source/HUD callbacks once, transparent surround and GL state restored\n";
 }

 // Source-near scaled IA strips share the raster HUD, not world unprojection.
 {
  QOpenGLShaderProgram bars;const auto vertex=rmgxr::DirectProjectionVertex("#version 330 core\nuniform vec4 rect;void main(){vec2 q=vec2(gl_VertexID&1,(gl_VertexID>>1)&1);vec2 xy=mix(rect.xy,rect.zw,q);gl_Position=vec4((xy-vec2(320.))/320.,.00903320312,1);}");assert(bars.addShaderFromSourceCode(QOpenGLShader::Vertex,vertex.c_str()));assert(bars.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nout vec4 c;void main(){c=vec4(.2,.7,.9,.6);}"));assert(bars.link()&&bars.bind());
  VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=3887104;gDP.depthImageAddress=1024;gDP.otherMode._u64=0x2c7f00504a55ULL;gSP.geometryMode=2294789;gSP.textureTile[0]=gSP.textureTile[1]=nullptr;gSP.viewport.vscale[2]=gSP.viewport.vtrans[2]=.499023438f;gDP.scissor.ulx=gDP.scissor.uly=14;gDP.scissor.lrx=306;gDP.scissor.lry=230;
  auto clear=[&]{gpu->glDisable(GL_SCISSOR_TEST);gpu->glDisable(GL_DEPTH_TEST);gpu->glClearColor(0,0,0,0);for(auto target:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_FRAMEBUFFER,target);gpu->glClear(GL_COLOR_BUFFER_BIT);}gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);gpu->glViewport(0,0,128,128);gpu->glScissor(0,0,64,48);gpu->glEnable(GL_SCISSOR_TEST);gpu->glEnable(GL_BLEND);gpu->glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);};
  unsigned source=0,hud=0;auto scene=[&](bool native){rmgxr::overlay::gSharedPhase.Reset();rmgxr::overlay::gSharedPhase.World();for(auto rect:nearPrimitiveRects){gDP.primDepth.z=rect.z;gDP.textureImage.format=rect.format;bars.setUniformValue("rect",QVector4D(rect.x0,rect.y0,rect.x1,rect.y1));if(!native){gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);continue;}assert(rmgxr::overlay::NearScaledPrimitiveHud(rect.x0,rect.y0,rect.x1,rect.y1,true,false,false,rect.uv));DrawHud(bars.programId(),[&]{GLint target;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&target);if(target==GLint(fbo[0]))++hud;else ++source;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true,true);}};
  std::vector<unsigned char>reference(128*96*4),actual(reference.size()),pixels(reference.size());clear();scene(false);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[1]);gpu->glReadPixels(0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,reference.data());clear();scene(true);assert(source==5&&hud==5);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[1]);gpu->glReadPixels(0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,actual.data());assert(actual==reference);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);gpu->glReadPixels(0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());for(auto xy:{std::array<int,2>{100,8},{15,18},{26,12}})assert(pixels[(xy[1]*128+xy[0])*4+3]>0);assert(pixels[(48*128+64)*4+3]==0);rmgxr::uniform_locations::Local().Remove(bars.programId());assert(gpu->glGetError()==GL_NO_ERROR);
  // Source1179 modal: full IA backing and text must share one raster plane.
  auto modal=[&](bool native){rmgxr::overlay::gSharedPhase.Reset();
   for(unsigned y=0;y<8;++y)for(unsigned x=0;x<10;++x)rmgxr::overlay::gSharedPhase.farRaster.Tile(1,{14,14,306,230},float(x*32),float(y*32),float(x*32+32),float(y*32+32));
   assert(rmgxr::overlay::gSharedPhase.farRaster.Complete());
   const float uv[8]={0,0,.9375f,0,0,.9765625f,.9375f,.9765625f};gDP.primDepth.z=.0122070312f;gDP.textureImage.format=G_IM_FMT_IA;
   assert(rmgxr::overlay::NearScaledPrimitiveHud(0,0,320,200,true,false,false,uv));assert(rmgxr::overlay::gSharedPhase.PureRaster());
   for(auto r:{QVector4D(0,0,320,200),QVector4D(48,60,272,72)}){bars.setUniformValue("rect",r);if(native)DrawHud(bars.programId(),[&]{gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true,true);else gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);}
  };
  clear();modal(false);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[1]);gpu->glReadPixels(0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,reference.data());clear();modal(true);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[1]);gpu->glReadPixels(0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,actual.data());assert(actual==reference);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);gpu->glReadPixels(0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());assert(pixels[(60*128+64)*4+3]>0);assert(pixels[(8*128+64)*4+3]==0);
  std::cout<<"Near scaled HUD GPU PASS:5captured life/ammo/backing bounds, source bytes and callbacks unchanged, independent HUD at original positions with transparent outside\n";
 }


 // Read-only raster menu with zero projection: source pixels and natural alpha.
 {
  std::vector<unsigned char>reference(128*96*4),actual(reference.size()),pixels(reference.size());
  QOpenGLShaderProgram menu;const auto vs=rmgxr::DirectProjectionVertex("#version 330 core\nuniform vec4 rect;void main(){vec2 q=vec2(gl_VertexID&1,(gl_VertexID>>1)&1);vec2 xy=mix(rect.xy,rect.zw,q);gl_Position=vec4((xy-vec2(320))/320.,0,1);}");
  assert(menu.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));assert(menu.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nout vec4 color;void main(){color=vec4(.2,.7,.9,.75);}"));assert(menu.link()&&menu.bind());
  VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=154624;gDP.depthImageAddress=4040704;gDP.otherMode._u64=0x80bc3f00504a51ULL;gSP.geometryMode=517;std::fill_n(&gSP.matrix.projection[0][0],16,0);std::fill_n(&gSP.matrix.combined[0][0],16,0);gSP.textureTile[0]=gSP.textureTile[1]=nullptr;gSP.viewport.vscale[2]=gSP.viewport.vtrans[2]=.499023438f;gDP.scissor.ulx=22;gDP.scissor.uly=16;gDP.scissor.lrx=298;gDP.scissor.lry=224;rmgxr::overlay::gSharedPhase.Reset();
  auto clearMenu=[&]{gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glDisable(GL_CULL_FACE);gpu->glDisable(GL_DEPTH_TEST);gpu->glClearColor(0,0,0,0);for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glClear(GL_COLOR_BUFFER_BIT);}gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);gpu->glViewport(0,0,128,96);gpu->glEnable(GL_BLEND);gpu->glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);menu.bind();menu.setUniformValue("rect",QVector4D(22,16,298,22));};
  assert(rmgxr::overlay::HudRect(22,16,298,22,true,false,false));clearMenu();gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[1]);gpu->glReadPixels(0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,reference.data());clearMenu();unsigned sourceCalls=0,hudCalls=0;DrawHud(menu.programId(),[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);if(f==GLint(fbo[0]))++hudCalls;else ++sourceCalls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true,true);assert(sourceCalls==1&&hudCalls==1);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[1]);gpu->glReadPixels(0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,actual.data());assert(actual==reference);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);gpu->glReadPixels(0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());unsigned visible=0;for(unsigned i=3;i<pixels.size();i+=4)visible+=pixels[i]>0;assert(visible>100&&visible<500);
  std::cout<<"Unprojected read-only raster menu GPU PASS: captured row on HUD, natural alpha and transparent surround, source pixels unchanged/source+HUD once\n";
 }

 // Exact clip samples from the missing rotating vector reticle, not a quad
 // standing in for it. The original source draw remains byte-identical.
 {
  QOpenGLShaderProgram vector;
  auto vs=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;void main(){gl_Position=aPosition;}");
  assert(vector.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));
  assert(vector.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nout vec4 color;void main(){color=vec4(0,1,0,.898039281);}"));assert(vector.link()&&vector.bind());
  gHudWidth=512;gHudHeight=384;
  for(unsigned i=0;i<2;++i){gpu->glBindTexture(GL_TEXTURE_2D,tex[i]);gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,512,384,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);}
  gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,0,nullptr);
  VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=894976;gDP.depthImageAddress=1048576;gDP.otherMode._u64=0x2cbf005041c8ULL;gSP.geometryMode=2098181;gSP.texture.on=0;gSP.matrix.modelViewi=0;gSP.matrix.rmgxrForcedCombined=false;
  auto reset=[&]{gpu->glDisable(GL_SCISSOR_TEST);gpu->glDisable(GL_CULL_FACE);gpu->glDisable(GL_DEPTH_TEST);gpu->glDepthMask(GL_FALSE);gpu->glClearColor(0,0,0,0);for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glClear(GL_COLOR_BUFFER_BIT);}gpu->glViewport(0,0,512,384);gpu->glEnable(GL_BLEND);gpu->glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);};
  std::vector<unsigned char>reference(512*384*4),actual(reference.size()),overlay(reference.size());unsigned visible=0;
  for(const auto&r:vector_fixture::rows){
   SPVertex points[6]{};graphics::Context::DrawTriangleParameters batch{};batch.vertices=points;batch.verticesCount=6;
   for(unsigned i=0;i<6;++i){points[i].x=r.clip[i][0];points[i].y=r.clip[i][1];points[i].z=r.clip[i][2];points[i].w=r.clip[i][3];}
   std::copy_n(r.p,16,&gSP.matrix.projection[0][0]);std::copy_n(r.m,16,&gSP.matrix.modelView[0][0][0]);assert(rmgxr::overlay::EncodedVectorUI(batch));
   gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(r.clip),r.clip,GL_STATIC_DRAW);
   reset();gpu->glDrawArrays(GL_TRIANGLES,0,6);gpu->glReadPixels(0,0,512,384,GL_RGBA,GL_UNSIGNED_BYTE,reference.data());
   reset();unsigned source=0,hud=0;DrawHud(vector.programId(),[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);if(f==GLint(fbo[0]))++hud;else ++source;gpu->glDrawArrays(GL_TRIANGLES,0,6);},true,0,true);
   assert(source==1&&hud==1);gpu->glReadPixels(0,0,512,384,GL_RGBA,GL_UNSIGNED_BYTE,actual.data());assert(actual==reference);
   gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);gpu->glReadPixels(0,0,512,384,GL_RGBA,GL_UNSIGNED_BYTE,overlay.data());assert(overlay==reference);
   for(unsigned i=3;i<overlay.size();i+=4)visible+=overlay[i]>0;
   gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);
  }
  assert(visible>10);std::cout<<"Encoded vector HUD GPU PASS:16 captured clip samples retain source placement/green alpha/transparent outside; original bytes unchanged and source/HUD callbacks once\n";
  // Exact lower-right rotating indicator under a translated presentation lens.
  {
   QOpenGLShaderProgram arrow;assert(arrow.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));assert(arrow.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nout vec4 color;void main(){color=vec4(.709803939,.376470625,.0784313753,1);}"));assert(arrow.link()&&arrow.bind());
   float clips[3][4]={{75.2071838f,-58.3114014f,118.995819f,120.0f},{77.6500549f,-68.2304535f,118.995819f,120.0f},{81.3416595f,-64.7995148f,118.995819f,120.0f}};
   gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(clips),clips,GL_STATIC_DRAW);
   reset();arrow.bind();gpu->glDrawArrays(GL_TRIANGLES,0,3);gpu->glReadPixels(0,0,512,384,GL_RGBA,GL_UNSIGNED_BYTE,reference.data());
   reset();arrow.bind();unsigned source=0,hud=0;DrawHud(arrow.programId(),[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);if(f==GLint(fbo[0]))++hud;else ++source;gpu->glDrawArrays(GL_TRIANGLES,0,3);},true,0,true);assert(source==1&&hud==1);gpu->glReadPixels(0,0,512,384,GL_RGBA,GL_UNSIGNED_BYTE,actual.data());assert(actual==reference);
   gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);gpu->glReadPixels(0,0,512,384,GL_RGBA,GL_UNSIGNED_BYTE,overlay.data());assert(overlay==reference);unsigned visible=0;for(unsigned y=0;y<384;++y)for(unsigned x=0;x<512;++x){const auto at=(y*512+x)*4;if(overlay[at+3]){++visible;assert(x>384&&y<144);}}assert(visible>5);
   gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);vector.bind();
   std::cout<<"Translated indicator GPU PASS: exact3 clip vertices on lower-right HUD, primitive orange/opaque alpha, source+HUD byte-identical/source callback once\n";
  }
  // Relief panels retain source depth testing/writes within the UI surface.
  // A real depth attachment exercises this path, unlike the depth-free cursor.
  GLuint depth[2];gpu->glGenRenderbuffers(2,depth);
  for(unsigned i=0;i<2;++i){gpu->glBindRenderbuffer(GL_RENDERBUFFER,depth[i]);gpu->glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,512,384);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[i]);gpu->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth[i]);assert(gpu->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);}
  VI.height=220;gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=160;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=110;gSP.texture.on=1;gDP.otherMode.depthCompare=gDP.otherMode.depthUpdate=1;gDP.otherMode.depthSource=G_ZS_PIXEL;gDP.otherMode.cycleType=G_CYC_1CYCLE;gSP.textureTile[0]=gSP.textureTile[1]=nullptr;
  unsigned tested=0,lastFrame=0;std::array<float,16>lastModel{};rmgxr::overlay::gSharedPhase.Reset();
  for(const auto&r:relief_fixture::rows){if(r.frame==2856)continue;
   if(lastFrame!=r.frame){lastFrame=r.frame;lastModel={};rmgxr::overlay::gSharedPhase.Reset();}
   SPVertex points[9]{};graphics::Context::DrawTriangleParameters batch{};batch.vertices=points;batch.verticesCount=9;
   for(unsigned i=0;i<9;++i){points[i].x=r.clip[i][0];points[i].y=r.clip[i][1];points[i].z=r.clip[i][2];points[i].w=r.clip[i][3];}
   std::copy_n(r.p,16,&gSP.matrix.projection[0][0]);std::copy_n(r.m,16,&gSP.matrix.modelView[0][0][0]);gSP.geometryMode=r.geometry;gDP.otherMode.depthCompare=r.compare;gDP.otherMode.depthUpdate=r.update;
   bool ui=rmgxr::overlay::ReliefPanelUI(batch);assert(ui==r.expected);
   if(!ui||std::equal(lastModel.begin(),lastModel.end(),r.m))continue;std::copy_n(r.m,16,lastModel.begin());
   auto resetDepth=[&]{reset();gpu->glDepthMask(GL_TRUE);gpu->glClearDepthf(1);for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glClear(GL_DEPTH_BUFFER_BIT);}gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthFunc(GL_LESS);};
   gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(r.clip),r.clip,GL_STATIC_DRAW);
   resetDepth();gpu->glDrawArrays(GL_TRIANGLES,0,9);gpu->glReadPixels(0,0,512,384,GL_RGBA,GL_UNSIGNED_BYTE,reference.data());
   resetDepth();unsigned source=0,hud=0;DrawHud(vector.programId(),[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);if(f==GLint(fbo[0]))++hud;else ++source;gpu->glDrawArrays(GL_TRIANGLES,0,9);},true,0,true,true);
   assert(source==1&&hud==1&&gpu->glIsEnabled(GL_DEPTH_TEST));GLboolean mask;gpu->glGetBooleanv(GL_DEPTH_WRITEMASK,&mask);assert(mask);
   gpu->glReadPixels(0,0,512,384,GL_RGBA,GL_UNSIGNED_BYTE,actual.data());assert(actual==reference);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);gpu->glReadPixels(0,0,512,384,GL_RGBA,GL_UNSIGNED_BYTE,overlay.data());assert(overlay==reference);
   ++tested;gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);
  }
  assert(tested>=35);std::cout<<"Relief panel HUD GPU PASS:"<<tested<<" captured static/flipping button models at source placement; original pixels and UI pixels match with real depth buffers, source/HUD once, depth state retained\n";

  unsigned glyphFrames=0;lastFrame=0;gSP.textureTile[0]=&gDP.tiles[0];gDP.tiles[0].textureMode=TEXTUREMODE_NORMAL;
  for(const auto&r:relief_glyph::rows){if(!r.expected||r.frame==lastFrame)continue;lastFrame=r.frame;
   std::copy_n(r.p,16,&gSP.matrix.projection[0][0]);rmgxr::overlay::gSharedPhase.reliefPanel.Seed(gDP.colorImage.address,r.p,&gSP.matrix.modelView[0][0][0]);gDP.tiles[0].format=r.format;gDP.otherMode._u64=r.mode;
   assert(rmgxr::overlay::ReliefPanelGlyphUI(r.rect[0],r.rect[1],r.rect[2],r.rect[3],false));
   const unsigned ix[]={0,1,2,2,1,3};float clips[6][4];for(unsigned i=0;i<6;++i){unsigned k=ix[i];clips[i][0]=2*r.rect[k&1?2:0]/320-1;clips[i][1]=1-2*r.rect[k&2?3:1]/220;clips[i][2]=2*r.depth-1;clips[i][3]=1;}
   gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(clips),clips,GL_STATIC_DRAW);
   auto resetGlyph=[&]{reset();gpu->glDepthMask(GL_TRUE);gpu->glClearDepthf(1);for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glClear(GL_DEPTH_BUFFER_BIT);}gpu->glEnable(GL_DEPTH_TEST);};
   resetGlyph();gpu->glDrawArrays(GL_TRIANGLES,0,6);gpu->glReadPixels(0,0,512,384,GL_RGBA,GL_UNSIGNED_BYTE,reference.data());
   resetGlyph();unsigned source=0,hud=0;DrawHud(vector.programId(),[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);if(f==GLint(fbo[0]))++hud;else ++source;gpu->glDrawArrays(GL_TRIANGLES,0,6);},true,0,true,true);assert(source==1&&hud==1);gpu->glReadPixels(0,0,512,384,GL_RGBA,GL_UNSIGNED_BYTE,actual.data());assert(actual==reference);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);gpu->glReadPixels(0,0,512,384,GL_RGBA,GL_UNSIGNED_BYTE,overlay.data());assert(overlay==reference);++glyphFrames;
  }
  assert(glyphFrames==4);std::cout<<"Relief glyph HUD GPU PASS:4 menus actual glyph bounds/Z, independent source/HUD once with source depth retained and matching pixels\n";

  // Compact models wholly before the near plane need the source depth-clamp
  // contract. Render the exact captured triangles, including both winding orders.
  bool clampWas=gpu->glIsEnabled(GL_DEPTH_CLAMP);gpu->glEnable(GL_DEPTH_CLAMP);rmgxr::overlay::gSharedPhase.World();
  auto resetClamped=[&]{reset();gpu->glDepthMask(GL_TRUE);gpu->glClearDepthf(1);for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glClear(GL_DEPTH_BUFFER_BIT);}gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthFunc(GL_LESS);};
  unsigned coins=0,backings=0,coinPixels=0;
  for(const auto&r:clamped_fixture::models){if(!r.expected)continue;
   SPVertex points[6]{};graphics::Context::DrawTriangleParameters batch{};batch.vertices=points;batch.verticesCount=6;for(unsigned i=0;i<6;++i){points[i].x=r.clip[i][0];points[i].y=r.clip[i][1];points[i].z=r.clip[i][2];points[i].w=r.clip[i][3];}
   std::copy_n(r.p,16,&gSP.matrix.projection[0][0]);std::copy_n(r.m,16,&gSP.matrix.modelView[0][0][0]);gSP.geometryMode=r.geometry;gSP.texture.on=r.texture;gDP.otherMode._u64=r.mode;assert(rmgxr::overlay::ClampedNearModelUI(batch));
   gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(r.clip),r.clip,GL_STATIC_DRAW);resetClamped();gpu->glDrawArrays(GL_TRIANGLES,0,6);gpu->glReadPixels(0,0,512,384,GL_RGBA,GL_UNSIGNED_BYTE,reference.data());
   resetClamped();unsigned source=0,hud=0;DrawHud(vector.programId(),[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);if(f==GLint(fbo[0]))++hud;else ++source;gpu->glDrawArrays(GL_TRIANGLES,0,6);},true,0,true,true);assert(source==1&&hud==1&&gpu->glIsEnabled(GL_DEPTH_CLAMP));
   gpu->glReadPixels(0,0,512,384,GL_RGBA,GL_UNSIGNED_BYTE,actual.data());assert(actual==reference);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);gpu->glReadPixels(0,0,512,384,GL_RGBA,GL_UNSIGNED_BYTE,overlay.data());assert(overlay==reference);for(unsigned i=3;i<overlay.size();i+=4)coinPixels+=overlay[i]>0;++coins;
  }
  for(const auto&r:clamped_fixture::panels){if(!r.expected)continue;gDP.otherMode._u64=r.mode;gDP.textureImage.format=r.format;gDP.primDepth.z=r.z;assert(rmgxr::overlay::NearPrimitivePanelHud(r.rect[0],r.rect[1],r.rect[2],r.rect[3],true,false,false,r.uv));
   const unsigned ix[]={0,1,2,2,1,3};float clips[6][4];for(unsigned i=0;i<6;++i){unsigned k=ix[i];clips[i][0]=2*r.rect[k&1?2:0]/320-1;clips[i][1]=1-2*r.rect[k&2?3:1]/220;clips[i][2]=2*r.z-1;clips[i][3]=1;}
   gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(clips),clips,GL_STATIC_DRAW);resetClamped();gpu->glDrawArrays(GL_TRIANGLES,0,6);gpu->glReadPixels(0,0,512,384,GL_RGBA,GL_UNSIGNED_BYTE,reference.data());resetClamped();unsigned source=0,hud=0;DrawHud(vector.programId(),[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);if(f==GLint(fbo[0]))++hud;else ++source;gpu->glDrawArrays(GL_TRIANGLES,0,6);},true,0,true,true);assert(source==1&&hud==1);gpu->glReadPixels(0,0,512,384,GL_RGBA,GL_UNSIGNED_BYTE,actual.data());assert(actual==reference);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);gpu->glReadPixels(0,0,512,384,GL_RGBA,GL_UNSIGNED_BYTE,overlay.data());assert(overlay==reference);++backings;
  }
  assert(coins==30&&backings==10&&coinPixels>100);assert(gpu->glGetError()==GL_NO_ERROR);if(!clampWas)gpu->glDisable(GL_DEPTH_CLAMP);
  std::cout<<"Clamped HUD GPU PASS:30 exact rotating-coin clips and10 backing rectangles, source/HUD pixels equal and callbacks once, near-clamp/depth state retained\n";

  unsigned presentationModels=0;
  for(const auto&r:presentation_fixture::rows){if(!r.expected)continue;
   SPVertex points[9]{};graphics::Context::DrawTriangleParameters batch{};batch.vertices=points;batch.verticesCount=9;for(unsigned i=0;i<9;++i){points[i].x=r.clip[i][0];points[i].y=r.clip[i][1];points[i].z=r.clip[i][2];points[i].w=r.clip[i][3];}
   std::copy_n(r.p,16,&gSP.matrix.projection[0][0]);std::copy_n(r.m,16,&gSP.matrix.modelView[0][0][0]);gSP.geometryMode=r.geometry;gSP.texture.on=r.texture;gDP.otherMode._u64=r.mode;assert(rmgxr::overlay::PresentationIconUI(batch));
   gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(r.clip),r.clip,GL_STATIC_DRAW);resetClamped();gpu->glDrawArrays(GL_TRIANGLES,0,9);gpu->glReadPixels(0,0,512,384,GL_RGBA,GL_UNSIGNED_BYTE,reference.data());resetClamped();unsigned source=0,hud=0;DrawHud(vector.programId(),[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);if(f==GLint(fbo[0]))++hud;else ++source;gpu->glDrawArrays(GL_TRIANGLES,0,9);},true,0,true,true);assert(source==1&&hud==1);gpu->glReadPixels(0,0,512,384,GL_RGBA,GL_UNSIGNED_BYTE,actual.data());assert(actual==reference);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);gpu->glReadPixels(0,0,512,384,GL_RGBA,GL_UNSIGNED_BYTE,overlay.data());assert(overlay==reference);++presentationModels;
  }
  assert(presentationModels==152);std::cout<<"Presentation icon GPU PASS:152 rotating A/B/selector samples with captured bounds; source/HUD pixels match, original callback once, source depth/alpha retained\n";
  // Actual inset-camera title/borders must align with the texrect HUD raster.
  gSP.viewport.vscale[0]=145;gSP.viewport.vscale[1]=105;gSP.viewport.vtrans[0]=160;gSP.viewport.vtrans[1]=120;VI.width=320;VI.height=240;
  unsigned insetPanels=0;
  for(const auto&r:inset_panel_fixture::rows){gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(r.clip),r.clip,GL_STATIC_DRAW);
   const auto resetInset=[&]{reset();gpu->glDisable(GL_DEPTH_TEST);gpu->glViewport(24,24,464,336);gpu->glEnable(GL_SCISSOR_TEST);gpu->glScissor(26,26,460,332);};
   resetInset();gpu->glDrawArrays(GL_TRIANGLES,0,6);gpu->glReadPixels(0,0,512,384,GL_RGBA,GL_UNSIGNED_BYTE,reference.data());
   resetInset();unsigned source=0,hud=0;DrawHud(vector.programId(),[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);if(f==GLint(fbo[0]))++hud;else ++source;gpu->glDrawArrays(GL_TRIANGLES,0,6);},true,0,true,false,false,false,true);
   assert(source==1&&hud==1);gpu->glReadPixels(0,0,512,384,GL_RGBA,GL_UNSIGNED_BYTE,actual.data());assert(actual==reference);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);gpu->glReadPixels(0,0,512,384,GL_RGBA,GL_UNSIGNED_BYTE,overlay.data());if(overlay!=reference){unsigned mismatch=0;for(unsigned i=0;i<overlay.size();i+=4)if(!std::equal(overlay.begin()+i,overlay.begin()+i+4,reference.begin()+i)){if(mismatch<4)std::cout<<" mismatch panel="<<insetPanels<<" xy="<<(i/4)%512<<","<<(i/4)/512<<" hud="<<unsigned(overlay[i+1])<<","<<unsigned(overlay[i+3])<<" ref="<<unsigned(reference[i+1])<<","<<unsigned(reference[i+3])<<"\n";++mismatch;}std::cout<<"different pixels "<<mismatch<<"\n";}assert(overlay==reference);++insetPanels;
  }
  for(const auto&r:inset_marker_fixture::rows){gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(r.clip),r.clip,GL_STATIC_DRAW);
   const auto resetInset=[&]{reset();gpu->glDisable(GL_DEPTH_TEST);gpu->glViewport(24,24,464,336);gpu->glEnable(GL_SCISSOR_TEST);gpu->glScissor(26,26,460,332);};
   resetInset();gpu->glDrawArrays(GL_TRIANGLES,0,r.count);gpu->glReadPixels(0,0,512,384,GL_RGBA,GL_UNSIGNED_BYTE,reference.data());
   resetInset();unsigned source=0,hud=0;DrawHud(vector.programId(),[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);if(f==GLint(fbo[0]))++hud;else ++source;gpu->glDrawArrays(GL_TRIANGLES,0,r.count);},true,0,true,false,false,false,true);
   assert(source==1&&hud==1);gpu->glReadPixels(0,0,512,384,GL_RGBA,GL_UNSIGNED_BYTE,actual.data());assert(actual==reference);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);gpu->glReadPixels(0,0,512,384,GL_RGBA,GL_UNSIGNED_BYTE,overlay.data());assert(overlay==reference);
  }
  std::cout<<"Inset marker GPU PASS:19 exact triangular/translated/rotated HUD batches retain original source placement and alpha, HUD/source pixels equal\n";
  std::cout<<"Inset HUD GPU PASS: "<<insetPanels<<" exact captured title/border/panel clips retain source viewport/scissor placement, HUD/source pixels equal and callbacks once\n";

  {QOpenGLShaderProgram artwork;auto vertex=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;void main(){gl_Position=aPosition;}");assert(artwork.addShaderFromSourceCode(QOpenGLShader::Vertex,vertex.c_str()));assert(artwork.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nuniform vec4 tint;out vec4 c;void main(){c=tint;}"));assert(artwork.link()&&artwork.bind());
   VI.width=gDP.colorImage.width=512;VI.height=240;gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=256;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=120;
   const float glyph[6][4]={{-.3f,-.05f,0,1},{.3f,-.05f,0,1},{.3f,.05f,0,1},{-.3f,-.05f,0,1},{.3f,.05f,0,1},{-.3f,.05f,0,1}};
   unsigned source=0,hud=0;
   auto scene=[&](bool native){unsigned tile=0;for(const auto&r:overscan_pixel_fixture::rows){artwork.setUniformValue("tint",QVector4D(.3f+tile*.04f,.03f,.04f,.8f));gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(r.clip),r.clip,GL_STATIC_DRAW);auto draw=[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);if(f==GLint(fbo[0]))++hud;else ++source;gpu->glDrawArrays(GL_TRIANGLES,0,6);};if(native)DrawHud(artwork.programId(),draw,true,0,true);else draw();++tile;}
    artwork.setUniformValue("tint",QVector4D(1,1,1,1));gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(glyph),glyph,GL_STATIC_DRAW);auto text=[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);if(f==GLint(fbo[0]))++hud;else ++source;gpu->glDrawArrays(GL_TRIANGLES,0,6);};if(native)DrawHud(artwork.programId(),text,true,0,true);else text();
   };
   reset();scene(false);gpu->glReadPixels(0,0,512,384,GL_RGBA,GL_UNSIGNED_BYTE,reference.data());reset();source=hud=0;scene(true);assert(source==5&&hud==5);gpu->glReadPixels(0,0,512,384,GL_RGBA,GL_UNSIGNED_BYTE,actual.data());assert(actual==reference);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);gpu->glReadPixels(0,0,512,384,GL_RGBA,GL_UNSIGNED_BYTE,overlay.data());assert(overlay==reference);assert(overlay[(192*512+256)*4]==255&&overlay[3]==0);assert(overlay[(20*512+100)*4+3]>0);assert(gpu->glGetError()==GL_NO_ERROR);
   std::cout<<"Overscan pixel menu GPU PASS:4 captured artwork clips plus text, source/HUD pixel-identical, oversized edges clipped naturally, margins/alpha and background-before-text preserved, source/HUD callbacks once\n";
  }

  {QOpenGLShaderProgram map;auto vertex=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;void main(){gl_Position=aPosition;}");assert(map.addShaderFromSourceCode(QOpenGLShader::Vertex,vertex.c_str()));assert(map.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nuniform vec4 tint;out vec4 c;void main(){c=tint;}"));assert(map.link()&&map.bind());
   VI.width=gDP.colorImage.width=512;VI.height=240;gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=255.5f;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=119.5f;gHudWidth=512;gHudHeight=480;
   for(unsigned i=0;i<2;++i){gpu->glBindTexture(GL_TEXTURE_2D,tex[i]);gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,512,480,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[i]);gpu->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,0);assert(gpu->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);}
   auto resetMap=[&]{reset();gpu->glViewport(0,2,511,478);gpu->glScissor(8,20,247,222);gpu->glEnable(GL_SCISSOR_TEST);};unsigned source=0,hud=0;
   auto scene=[&](bool native){for(const auto&r:planar_map_fixture::rows){map.setUniformValue("tint",QVector4D(.6f,.8f,.7f,.7f));gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(r.clip),r.clip,GL_STATIC_DRAW);auto draw=[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);if(f==GLint(fbo[0]))++hud;else ++source;gpu->glDrawArrays(GL_TRIANGLES,0,6);};if(native)DrawHud(map.programId(),draw,true,0,true,false,false,false,true);else draw();}};
   std::vector<unsigned char>reference(512*480*4),actual(reference.size()),overlay(reference.size());resetMap();scene(false);gpu->glReadPixels(0,0,512,480,GL_RGBA,GL_UNSIGNED_BYTE,reference.data());resetMap();source=hud=0;scene(true);assert(source==13&&hud==13);gpu->glReadPixels(0,0,512,480,GL_RGBA,GL_UNSIGNED_BYTE,actual.data());assert(actual==reference);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);gpu->glReadPixels(0,0,512,480,GL_RGBA,GL_UNSIGNED_BYTE,overlay.data());assert(overlay==reference);unsigned pixels=0;for(unsigned i=3;i<overlay.size();i+=4)pixels+=overlay[i]>0;assert(pixels>50&&overlay[(300*512+300)*4+3]==0);assert(gpu->glGetError()==GL_NO_ERROR);
   std::cout<<"Planar tactical map GPU PASS:13 actual clipped lines/rotated icons at half-pixel viewport and private corner aperture, source/HUD pixels identical, alpha/private scissor retained, once-only callbacks\n";
   VI.width=gDP.colorImage.width=640;VI.height=480;gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=319.5f;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=239.5f;gHudWidth=640;gHudHeight=480;
   for(unsigned i=0;i<2;++i){gpu->glBindTexture(GL_TEXTURE_2D,tex[i]);gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,640,480,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);}
   auto resetPlan=[&]{reset();gpu->glViewport(0,1,639,479);gpu->glScissor(40,60,560,320);gpu->glEnable(GL_SCISSOR_TEST);};
   auto plan=[&](bool native){for(const auto&r:planning_fixture::rows){if(!r.triangle)continue;gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(r.clip),r.clip,GL_STATIC_DRAW);auto draw=[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);if(f==GLint(fbo[0]))++hud;else ++source;gpu->glDrawArrays(GL_TRIANGLES,0,6);};if(native)DrawHud(map.programId(),draw,true,0,true,false,false,false,true);else draw();}};
   reference.resize(640*480*4);actual.resize(reference.size());overlay.resize(reference.size());resetPlan();plan(false);gpu->glReadPixels(0,0,640,480,GL_RGBA,GL_UNSIGNED_BYTE,reference.data());resetPlan();source=hud=0;plan(true);assert(source==19&&hud==19);gpu->glReadPixels(0,0,640,480,GL_RGBA,GL_UNSIGNED_BYTE,actual.data());assert(actual==reference);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);gpu->glReadPixels(0,0,640,480,GL_RGBA,GL_UNSIGNED_BYTE,overlay.data());assert(overlay==reference);pixels=0;for(unsigned i=3;i<overlay.size();i+=4)pixels+=overlay[i]>0;assert(pixels>50&&gpu->glGetError()==GL_NO_ERROR);
   std::cout<<"Planning map GPU PASS:19 captured vector/marker batches; original source and HUD pixels identical with broad planning scissor and half-pixel viewport\n";
  }

 }

}
