#include "RMGXRUniformLocations.h"
#include <QGuiApplication>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLExtraFunctions>
#include <QOpenGLShaderProgram>
#include <cassert>
#include <iostream>
#include <vector>
#include "gSP.h"
#include "VI.h"
#include "N64.h"
#include "RMGXRNativeSkyMath.h"
gSPInfo gSP{};gDPInfo gDP{};u8*RDRAM=nullptr;u8*HEADER=nullptr;u32 RDRAMSize=0;
namespace sky=rmgxr::sky;
QOpenGLExtraFunctions*gpu=nullptr;
GLuint gHudFramebuffer=0;uint64_t gDirectHudDraws=0;
unsigned kEyeWidth=129,kEyeHeight=97,gRenderBank=0;
bool gNativeCamera=true,gExternalTargets=true,gSeenStereoGeometryThisFrame=false,gFrameHasDraws=false,available=true,clearPending=true;
uint64_t gDirectSerial=1,gDirectPairs=0;int ensures=0;
std::array<std::array<GLuint,2>,1>gEyeFramebuffers{};
std::array<sky::Matrix,2>gNativeClipFromGameView{};
bool EnsureTargets(){++ensures;return available;}
bool DirectEnabled(){return true;}bool Enabled(){return true;}
bool ClearTargetsIfNeeded(){
 if(!clearPending)return true;GLint saved=0;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&saved);
 GLboolean mask;gpu->glGetBooleanv(GL_DEPTH_WRITEMASK,&mask);const bool scissor=gpu->glIsEnabled(GL_SCISSOR_TEST);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);
 for(auto f:gEyeFramebuffers[0]){gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,f);gpu->glClearColor(0,0,0,0);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}
 gpu->glDepthMask(mask);if(scissor)gpu->glEnable(GL_SCISSOR_TEST);gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,saved);clearPending=false;return true;
}
#include "RMGXRNativeCameraMath.h"
#include "RMGXRStereoWindow.h"
#include "RMGXRGameCameraPolicy.h"
#include "RMGXRDirectRasterMapping.h"
#include "RMGXR2DSemantics.h"
#include "RMGXRDirectProjectionShader.h"

VIInfo VI;





std::array<rmgxr::camera::Matrix,2>gDirectProjection{};
namespace two_d=rmgxr::two_d;
namespace camera=rmgxr::camera;namespace camera_policy=rmgxr::camera_policy;namespace raster_mapping=rmgxr::raster_mapping;
void ResetStereoPass(GLint p){rmgxr::uniform_locations::Local().SetInteger(unsigned(p),rmgxr::uniform_locations::Slot::DirectProjectionEnabled,0,[](unsigned id,const char*n){return gpu->glGetUniformLocation(id,n);},[](int l,int v){gpu->glUniform1i(l,v);});}
#define LOG(...) ((void)0)
#define glActiveTexture gpu->glActiveTexture
#define glAttachShader gpu->glAttachShader
#define glBindBuffer gpu->glBindBuffer
#define glBindFramebuffer gpu->glBindFramebuffer
#define glBindTexture gpu->glBindTexture
#define glBindVertexArray gpu->glBindVertexArray
#define glColorMask gpu->glColorMask
#define glCompileShader gpu->glCompileShader
#define glCreateProgram gpu->glCreateProgram
#define glCreateShader gpu->glCreateShader
#define glDeleteProgram gpu->glDeleteProgram
#define glDeleteShader gpu->glDeleteShader
#define glDeleteTextures gpu->glDeleteTextures
#define glDeleteVertexArrays gpu->glDeleteVertexArrays
#define glDepthMask gpu->glDepthMask
#define glDisable gpu->glDisable
#define glDrawArrays gpu->glDrawArrays
#define glEnable gpu->glEnable
#define glGenTextures gpu->glGenTextures
#define glGenVertexArrays gpu->glGenVertexArrays
#define glGetBooleanv gpu->glGetBooleanv
#define glGetIntegerv gpu->glGetIntegerv
#define glGetProgramiv gpu->glGetProgramiv
#define glGetShaderiv gpu->glGetShaderiv
#define glGetUniformLocation gpu->glGetUniformLocation
#define glIsEnabled gpu->glIsEnabled
#define glLinkProgram gpu->glLinkProgram
#define glPixelStorei gpu->glPixelStorei
#define glShaderSource gpu->glShaderSource
#define glTexImage2D gpu->glTexImage2D
#define glTexParameteri gpu->glTexParameteri
#define glUniform1i gpu->glUniform1i
#define glUniform2f gpu->glUniform2f
#define glUniform3fv gpu->glUniform3fv
#define glUniform4fv gpu->glUniform4fv
#define glUseProgram gpu->glUseProgram
#define glViewport gpu->glViewport
#include "NativeSkyState.inl"
#define glDeleteFramebuffers gpu->glDeleteFramebuffers
#define glGenFramebuffers gpu->glGenFramebuffers
#define glFramebufferTexture2D gpu->glFramebufferTexture2D
#define glCheckFramebufferStatus gpu->glCheckFramebufferStatus
#define glGetFloatv gpu->glGetFloatv
#define glClearColor gpu->glClearColor
#define glClear gpu->glClear
#define glScissor gpu->glScissor
#define glReadPixels gpu->glReadPixels


#include "fixtures/uniform_write_bridge.h"
#include "NativeEyeVeil.inl"
GLint UniformLocation(GLint program,uniform_locations::Slot slot){return uniform_locations::Local().Get(unsigned(program),slot,[](unsigned id,const char*n){return glGetUniformLocation(id,n);});}
#include "NativeStereoWindow.inl"
#define glClearDepth gpu->glClearDepthf
#include "NativeSourceDepthClear.inl"
#undef glClearDepth
#undef glReadPixels
#undef glActiveTexture
#undef glAttachShader
#undef glBindBuffer
#undef glBindFramebuffer
#undef glBindTexture
#undef glBindVertexArray
#undef glColorMask
#undef glCompileShader
#undef glCreateProgram
#undef glCreateShader
#undef glDeleteProgram
#undef glDeleteShader
#undef glDeleteTextures
#undef glDeleteVertexArrays
#undef glDepthMask
#undef glDisable
#undef glDrawArrays
#undef glEnable
#undef glGenTextures
#undef glGenVertexArrays
#undef glGetBooleanv
#undef glGetIntegerv
#undef glGetProgramiv
#undef glGetShaderiv
#undef glGetUniformLocation
#undef glIsEnabled
#undef glLinkProgram
#undef glPixelStorei
#undef glShaderSource
#undef glTexImage2D
#undef glTexParameteri
#undef glUniform1i
#undef glUniform2f
#undef glUniform3fv
#undef glUniform4fv
#undef glUseProgram
#undef glViewport
#undef glDeleteFramebuffers
#undef glGenFramebuffers
#undef glFramebufferTexture2D
#undef glCheckFramebufferStatus
#undef glGetFloatv
#undef glClearColor
#undef glClear
#undef glScissor

int main(int argc,char**argv){
 _putenv_s("RMG_XR_DIRECT_EYES","1");_putenv_s("RMG_XR_OPENXR_STEREO_WINDOW","1");
 QGuiApplication app(argc,argv);QSurfaceFormat fmt;fmt.setVersion(3,3);fmt.setProfile(QSurfaceFormat::CoreProfile);QOffscreenSurface surface;surface.setFormat(fmt);surface.create();QOpenGLContext ctx;ctx.setFormat(fmt);assert(ctx.create()&&ctx.makeCurrent(&surface));gpu=ctx.extraFunctions();gpu->initializeOpenGLFunctions();
 gDP.colorImage.size=G_IM_SIZ_16b;
 VI.width=320;VI.height=240;gDP.scissor.ulx=0;gDP.scissor.uly=24;gDP.scissor.lrx=320;gDP.scissor.lry=216;
 const float p[]={4.69828606f,-2.52427411f,-.647471786f,-.647155762f,0,8.10828209f,-.403135598f,-.402938843f,-4.69828606f,-2.52427411f,-.647471786f,-.647155762f,0,0,79.9357681f,81.8962708f};std::copy(p,p+16,&gSP.matrix.projection[0][0]);
 QOpenGLShaderProgram shader;auto vs=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aRectPosition;void main(){gl_Position=aRectPosition;}");auto fs=rmgxr::DirectProjectionFragment("#version 330 core\nuniform vec4 colour;out vec4 fragColor;\nfloat writeDepth();\nvoid main(){fragColor=colour;gl_FragDepth=writeDepth();}\nfloat writeDepth(){return gl_FragCoord.z;}\n");assert(shader.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));assert(shader.addShaderFromSourceCode(QOpenGLShader::Fragment,fs.c_str()));assert(shader.link()&&shader.bind());
 GLuint fbo[3],texture[3],depth[3],vao,vbo;gpu->glGenFramebuffers(3,fbo);gpu->glGenTextures(3,texture);gpu->glGenRenderbuffers(3,depth);
 for(unsigned i=0;i<3;++i){gpu->glBindTexture(GL_TEXTURE_2D,texture[i]);gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,kEyeWidth,kEyeHeight,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[i]);gpu->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,texture[i],0);gpu->glBindRenderbuffer(GL_RENDERBUFFER,depth[i]);gpu->glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,kEyeWidth,kEyeHeight);gpu->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth[i]);assert(gpu->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);}
 gEyeFramebuffers[0]={fbo[0],fbo[1]};gpu->glGenVertexArrays(1,&vao);gpu->glBindVertexArray(vao);gpu->glGenBuffers(1,&vbo);gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,0,nullptr);gpu->glEnableVertexAttribArray(0);clearPending=false;
 auto clear=[&]{gpu->glDisable(GL_SCISSOR_TEST);gpu->glDisable(GL_BLEND);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthFunc(GL_LESS);gpu->glDepthMask(GL_TRUE);gpu->glClearColor(0,0,0,0);gpu->glClearDepthf(1);for(auto f:fbo){gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glViewport(0,0,kEyeWidth,kEyeHeight);gpu->glScissor(0,0,kEyeWidth,kEyeHeight);gpu->glEnable(GL_SCISSOR_TEST);};
 auto read=[&](GLuint f){std::vector<unsigned char>pixels(kEyeWidth*kEyeHeight*4);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,f);gpu->glReadPixels(0,0,kEyeWidth,kEyeHeight,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());return pixels;};
 auto scene=[&](bool window){unsigned calls=0;for(unsigned part=0;part<2;++part){const float z=part?p[14]/p[15]-.02f:.999f,a=part?.2f:1.f;const float vertices[]={-a,-a,z,1,a,-a,z,1,-a,a,z,1,a,a,z,1};gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(vertices),vertices,GL_STATIC_DRAW);shader.setUniformValue("colour",part?QVector4D(1,0,0,1):QVector4D(0,0,1,1));if(window)DrawStereoWindow(shader.programId(),[&]{++calls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},true,0,part!=0);else gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);}return calls;};
 clear();scene(false);const auto reference=read(fbo[2]);
 for(unsigned pose=0;pose<3;++pose){for(unsigned eye=0;eye<2;++eye){auto&m=gDirectProjection[eye];m={};m[0]=m[5]=.65f;m[15]=1;m[12]=float(pose)*.12f;m[13]=-float(pose)*.06f;m[3]=float(pose)*.06f;m[7]=-float(pose)*.03f;}
  clear();assert(scene(true)==6);assert(read(fbo[2])==reference);
  float center[2]{};for(unsigned eye=0;eye<2;++eye){auto pixels=read(fbo[eye]);unsigned red=0,blue=0;double total=0;for(unsigned y=0;y<kEyeHeight;++y)for(unsigned x=0;x<kEyeWidth;++x){auto at=(y*kEyeWidth+x)*4;if(pixels[at]>200){++red;total+=x;}if(pixels[at+2]>200)++blue;}assert(red>50&&blue>500);center[eye]=float(total/red);assert(pixels[3]==0);}
  assert(center[0]>center[1]);GLint restored=0;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&restored);assert(restored==GLint(fbo[2])&&gpu->glIsEnabled(GL_SCISSOR_TEST));GLfloat parameters[4]{};gpu->glGetUniformfv(shader.programId(),gpu->glGetUniformLocation(shader.programId(),"uRMGXRStereoWindow"),parameters);assert(parameters[2]==0);assert(gpu->glGetError()==GL_NO_ERROR);
 }
 // Source scissor must interpolate homogeneous XY/W, not divided vertex NDC.
 // Varying W across the same flat raster quad used to bend its clipped edges.
 for(unsigned depth=0;depth<2;++depth){
  clear();rmgxr::stereo_window::Set(1,depth?6.f:0.f);
  for(auto&m:gDirectProjection){m={};m[0]=m[5]=.65f;m[15]=1;}
  const float xs[]={-1.3f,1.3f,-1.3f,1.3f},ys[]={-1,-1,1,1},ws[]={1,8,2,9};float vertices[16];
  for(unsigned i=0;i<4;++i){vertices[i*4]=xs[i]*ws[i];vertices[i*4+1]=ys[i]*ws[i];vertices[i*4+2]=.1f*ws[i];vertices[i*4+3]=ws[i];}
  gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(vertices),vertices,GL_STATIC_DRAW);shader.setUniformValue("colour",QVector4D(1,0,0,1));
  gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);const auto source=read(fbo[2]);gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo[2]);
  unsigned calls=0;DrawStereoWindow(shader.programId(),[&]{++calls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},true,0,depth!=0);assert(calls==3&&read(fbo[2])==source);
  for(auto f:gEyeFramebuffers[0]){const auto image=read(f);for(unsigned y=0;y<kEyeHeight;++y)for(unsigned x=0;x<kEyeWidth;++x){
   const float sx=((x+.5f)/kEyeWidth*2-1)/.65f,sy=((y+.5f)/kEyeHeight*2-1)/.65f;const auto at=(y*kEyeWidth+x)*4;
   if(std::abs(sx)<.9f&&std::abs(sy)<.77f)assert(image[at]>200);
   if(std::abs(sx)>1.02f||std::abs(sy)>.82f)assert(image[at+3]==0);
  }}
 }
 assert(gpu->glGetError()==GL_NO_ERROR);
 // The road and terrain are tessellated differently. Tilting the nearby
 // window must not change which surface wins the original depth test.
 for(float tilt:{0.f,.72f}){
  clear();rmgxr::stereo_window::Set(1,0);
  for(auto& m:gDirectProjection){m={};m[0]=m[5]=.65f;m[15]=1;m[3]=tilt;}
  for(bool road:{false,true}){
   const float width=road?.25f:.65f, offset=road?-.015f:0.f;
   const float nearW=1.f,farW=4.f;
   const float vertices[]={-width*nearW,-.5f*nearW,(.5f*width+offset)*nearW,nearW,
     width*farW,-.5f*farW,(-.5f*width+offset)*farW,farW,
     -width*nearW,.5f*nearW,(.5f*width+offset)*nearW,nearW,
     width*farW,.5f*farW,(-.5f*width+offset)*farW,farW};
   gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(vertices),vertices,GL_STATIC_DRAW);
   shader.setUniformValue("colour",road?QVector4D(1,0,0,1):QVector4D(0,0,1,1));
   DrawStereoWindow(shader.programId(),[&]{gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},true,0,true);
  }
  const auto center=((kEyeHeight/2)*kEyeWidth+kEyeWidth/2)*4;
  for(auto f:fbo){const auto image=read(f);assert(image[center]>200&&image[center+2]<10);}
 }
 // An authored decal gets a stable bias in source depth, including when
 // terrain and decal differ by a small amount after vertex quantization.
 for(float tilt:{0.f,.72f})for(bool decal:{false,true}){
  clear();rmgxr::stereo_window::Set(1,0);
  for(auto& m:gDirectProjection){m={};m[0]=m[5]=.65f;m[15]=1;m[3]=tilt;}
  for(bool road:{false,true}){
   const float extent=road?.25f:.65f, depth=road?.0006f:0.f;
   const float vertices[]={-extent,-.5f,depth,1,extent,-.5f,depth,1,-extent,.5f,depth,1,extent,.5f,depth,1};
   gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(vertices),vertices,GL_STATIC_DRAW);
   gDP.otherMode.depthCompare=1;
   gDP.otherMode.depthMode=road&&decal?ZMODE_DEC:ZMODE_OPA;
   shader.setUniformValue("colour",road?QVector4D(1,0,0,1):QVector4D(0,0,1,1));
   DrawStereoWindow(shader.programId(),[&]{gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},true,0,true);
  }
  const auto center=((kEyeHeight/2)*kEyeWidth+kEyeWidth/2)*4;
  for(auto eye:gEyeFramebuffers[0]){const auto image=read(eye);assert(image[center+(decal?0:2)]>200);}
  assert(read(fbo[2])[center+2]>200);
 }
 gDP.otherMode.depthCompare=0;gDP.otherMode.depthMode=ZMODE_OPA;
 // Captured canonical SM64 camera: three geometry depths must produce
 // near/focus/far disparities, independent of room-window pose and HUD routing.
 const float mario[]={1.81065369f,0,0,0,0,2.41419983f,0,0,0,0,-1.01004028f,-1,0,0,-201.00502f,0};
 std::copy(mario,mario+16,&gSP.matrix.projection[0][0]);
 const float focusDistance=32*mario[14]/(mario[10]-1),distances[]={200,focusDistance,10000};
 std::array<std::vector<unsigned char>,2> flat;
 for(unsigned depth=0;depth<2;++depth){
  clear();rmgxr::stereo_window::Set(1,depth?2.f:0.f);
  for(auto&m:gDirectProjection){m={};m[0]=m[5]=.65f;m[15]=1;}
  for(unsigned part=0;part<3;++part){const float x=.1f,y=(1-int(part))*.45f,z=-mario[10]+mario[14]/distances[part],w=distances[part];
   const float vertices[]={-x*w,(y-x)*w,z*w,w,x*w,(y-x)*w,z*w,w,-x*w,(y+x)*w,z*w,w,x*w,(y+x)*w,z*w,w};
   gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(vertices),vertices,GL_STATIC_DRAW);shader.setUniformValue("colour",QVector4D(part==0,part==1,part==2,1));
   assert(DispatchStereoWindow(shader.programId(),[&]{gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},true,0,true,false,true));
  }
  std::array<std::array<double,3>,2> centers{};
  for(unsigned eye=0;eye<2;++eye){auto image=read(fbo[eye]);if(!depth)flat[eye]=image;else assert(image!=flat[eye]);
   for(unsigned part=0;part<3;++part){unsigned n=0;double sum=0;for(unsigned y=0;y<kEyeHeight;++y)for(unsigned x=0;x<kEyeWidth;++x)if(image[(y*kEyeWidth+x)*4+part]>200){++n;sum+=x;}assert(n>10);centers[eye][part]=sum/n;}
  }
  if(!depth)for(unsigned part=0;part<3;++part)assert(centers[0][part]==centers[1][part]);
  else {assert(centers[0][0]>centers[1][0]+1);assert(std::abs(centers[0][1]-centers[1][1])<.2);assert(centers[0][2]<centers[1][2]-1);}
 }
 // A depth-shifted world surface that reaches the window rails must
 // stay flush with the aperture in both eyes, even at strong stereo.
 gDP.scissor.ulx=0;gDP.scissor.uly=0;gDP.scissor.lrx=320;gDP.scissor.lry=240;
 for(float tilt:{0.f,.35f}){
  clear();rmgxr::stereo_window::Set(1,6.f);
  for(auto& m:gDirectProjection){m={};m[0]=m[5]=.65f;m[3]=tilt;m[15]=1;}
  const float w=200.f,z=(-mario[10]+mario[14]/w)*w;
  const float vertices[]={-w,-w,z,w,w,-w,z,w,-w,w,z,w,w,w,z,w};
  gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);
  gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(vertices),vertices,GL_STATIC_DRAW);
  shader.setUniformValue("colour",QVector4D(1,0,0,1));
  DrawStereoWindow(shader.programId(),[&]{gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},true,0,true);
  for(auto f:gEyeFramebuffers[0]){
   const auto pixels=read(f);
   const auto red=[&](unsigned x){return pixels[((kEyeHeight/2)*kEyeWidth+x)*4]>200;};
   for(float srcX:{-.985f,.985f}){
    const float projected=.65f*srcX/(1.f+tilt*srcX);
    const auto x=static_cast<unsigned>((projected+1.f)*.5f*kEyeWidth);
    assert(red(x));
   }
   const auto outside=static_cast<unsigned>((1.f+.65f*1.04f/(1.f+tilt*1.04f))*.5f*kEyeWidth);
   assert(!red(outside));
  }
 }
 // A triangle crossing the crop has no vertex on the edge. The horizontal
 // clip must follow the final projected position, including for inset games.
 for(int inset:{0,40}){
  gDP.scissor.ulx=inset;gDP.scissor.lrx=320-inset;
  const float edge=1.f-inset/160.f;
  for(float side:{-1.f,1.f}){
   clear();rmgxr::stereo_window::Set(1,6.f);
   for(auto&m:gDirectProjection){m={};m[0]=m[5]=.65f;m[15]=1;}
   const float w=200.f,z=-mario[10]*w+mario[14];
   const float a=side*(edge+.5f)*w,b=side*(edge-.2f)*w;
   const float vertices[]={a,-w,z,w,b,-w,z,w,a,w,z,w,b,w,z,w};
   gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);
   gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(vertices),vertices,GL_STATIC_DRAW);
   shader.setUniformValue("colour",QVector4D(1,0,0,1));
   DrawStereoWindow(shader.programId(),[&]{gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},true,0,true);
   for(auto f:gEyeFramebuffers[0]){
    const auto pixels=read(f);
    for(unsigned x=0;x<kEyeWidth;++x){
     const float pos=side*((x+.5f)*2.f/kEyeWidth-1.f)/.65f;
     if(pos<edge-.1f)continue;
     const bool red=pixels[((kEyeHeight/2)*kEyeWidth+x)*4]>200;
     assert(red==(pos<edge));
    }
   }
  }
 }
 gDP.scissor.ulx=0;gDP.scissor.lrx=320;
 // Banjo-Tooie frame 15634: after painting the world, draws 40-81
 // clear and fill an 8-bit mask with the same width as the main image.
 // Draws 82-83 sample it on the display target. Only those consumers
 // can paint over the scene in the eyes.
 VI.width=gDP.colorImage.width=304;VI.height=228;
 gDP.scissor.lrx=304;gDP.scissor.lry=228;
 for(unsigned size:{G_IM_SIZ_16b,G_IM_SIZ_32b}){
  clear();gpu->glDisable(GL_DEPTH_TEST);
  for(auto& m:gDirectProjection){m={};m[0]=m[5]=.65f;m[15]=1;}
  const auto paint=[&](unsigned bits,float radius,QVector4D colour,bool world){
   gDP.colorImage.size=bits;
   const float v[]={-radius,-radius,0,1,radius,-radius,0,1,-radius,radius,0,1,radius,radius,0,1};
   gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(v),v,GL_STATIC_DRAW);
   shader.setUniformValue("colour",colour);
   unsigned calls=0;
   assert(DispatchStereoWindow(shader.programId(),[&]{
    ++calls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);
   },true,0,gDP.colorImage.width==VI.width,false,world));
   return calls;
  };
  assert(paint(size,1,{0,1,0,1},true)==3);
  const auto left=read(fbo[0]),right=read(fbo[1]);
  const auto centre=((kEyeHeight/2)*kEyeWidth+kEyeWidth/2)*4;
  assert(left[centre+1]==255 && right[centre+1]==255);
  const auto before=gDirectPairs;
  assert(paint(G_IM_SIZ_8b,1,{1,1,1,1},false)==1);
  assert(read(fbo[2])[centre]==255);
  assert(paint(G_IM_SIZ_8b,.2f,{0,0,0,1},true)==1);
  assert(read(fbo[2])[centre]==0);
  assert(gDirectPairs==before && left==read(fbo[0]) && right==read(fbo[1]));
  assert(paint(size,.2f,{1,0,0,1},false)==3);
  for(auto f:gEyeFramebuffers[0]){
   const auto pixels=read(f);
   assert(pixels[centre]==255 && pixels[centre+4*24+1]==255);
  }
 }
 // Expansion, auxiliary/copy producers and the clipped source pass have
 // distinct ownership. No independent native/HUD fallback after dispatch.
 for(unsigned route=0;route<3;++route)for(unsigned role=0;role<3;++role){
  clear();unsigned callbacks=0;const bool handled=DispatchStereoWindow(shader.programId(),[&]{++callbacks;},true,route,role!=1,role==2,false);
  assert(handled&&callbacks==(route==1?0U:role==0?3U:1U));
 }
 rmgxr::stereo_window::Set(0,2);unsigned callbacks=0;assert(!DispatchStereoWindow(shader.programId(),[&]{++callbacks;},true,0,true,false,false)&&callbacks==0);
 std::cout<<"OpenXR stereo window GPU PASS: production shader/draw helper, source byte-identical and once, two eyes/three common window poses, stable background/actor placement, near/focus/far SM64 pure-lens disparity and zero-depth flat, homogeneous scissor with varying W, physical window bounds, expansion/source/copy ownership and disabled fallback, GL state/uniform reset\n";
}
