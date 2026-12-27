#include "RMGXRPresentedBitmap.h"
#include "RMGXRScreenGeometryMath.h"
#include "RMGXRUniformLocations.h"
#include "RMGXRInspectorRoutes.h"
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
#include "RMGXRTiledPanorama.h"
#include "RMGXRPerfTiming.h"
gSPInfo gSP{};gDPInfo gDP{};u8*RDRAM=nullptr;u8*HEADER=nullptr;u32 RDRAMSize=0;
namespace sky=rmgxr::sky;
QOpenGLExtraFunctions*gpu=nullptr;
unsigned kEyeWidth=129,kEyeHeight=97,gRenderBank=0;
bool gNativeCamera=true,gExternalTargets=true,gSeenStereoGeometryThisFrame=false,gFrameHasDraws=false,available=true,clearPending=true;
uint64_t gDirectSerial=1,gDirectPairs=0;int ensures=0;
std::array<std::array<GLuint,2>,1>gEyeFramebuffers{};
std::array<sky::Matrix,2>gNativeClipFromGameView{},gDirectProjection{};
bool EnsureTargets(){++ensures;return available;}
bool DirectEnabled(){return true;}bool Enabled(){return true;}
bool ClearTargetsIfNeeded(){
 if(!clearPending)return true;GLint saved=0;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&saved);
 GLboolean mask;gpu->glGetBooleanv(GL_DEPTH_WRITEMASK,&mask);const bool scissor=gpu->glIsEnabled(GL_SCISSOR_TEST);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);
 for(auto f:gEyeFramebuffers[0]){gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,f);gpu->glClearColor(0,0,0,0);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}
 gpu->glDepthMask(mask);if(scissor)gpu->glEnable(GL_SCISSOR_TEST);gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,saved);clearPending=false;return true;
}
#include "RMGXRNativeCameraMath.h"
#include "RMGXRGameCameraPolicy.h"
#include "RMGXRDirectRasterMapping.h"
#include "RMGXRNativeOverlayPolicy.h"
#include "RMGXRBackdropMath.h"
namespace overlay=rmgxr::overlay;namespace backdrop=rmgxr::backdrop;
#include "RMGXRDirectProjectionShader.h"

VIInfo VI;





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
#define glDepthFunc gpu->glDepthFunc
#define glDepthRangef gpu->glDepthRangef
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
inline void UploadPanoramaTiles(GLenum target,GLint level,GLint internal,GLsizei w,GLsizei h,GLsizei depth,GLint border,GLenum format,GLenum type,const void*p){gpu->glTexImage3D(target,level,internal,w,h,depth,border,format,type,p);}
inline auto ptrTexImage3D=&UploadPanoramaTiles;
namespace panorama=rmgxr::panorama;namespace two_d=rmgxr::two_d;
#include "RMGXRMixedReality.h"
unsigned gMixedRealityMode=0;bool gMixedRealityHideBackdrop=true;
#include "NativeSharedPanorama.inl"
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
backdrop::LensCache gSharedLens{};
uint64_t SharedRomKey(){return 0;}
#define glBlendFuncSeparate gpu->glBlendFuncSeparate
#define glBlendEquationSeparate gpu->glBlendEquationSeparate
#include "NativeStableClouds.inl"
namespace inspector=rmgxr::inspector;
#include "RMGXRStereoWindow.h"
#include "NativeSharedBackdrop.inl"
namespace manual_draw=rmgxr::manual_draw;
float gManualPlaneDistance=2.5f,gManualPlaneWidth=2.f,gManualGameUnits=100.f;
bool DirectProjectionReady(GLint){return true;}
GLint UniformLocation(GLint p,rmgxr::uniform_locations::Slot slot){return glGetUniformLocation(p,rmgxr::uniform_locations::Names[unsigned(slot)]);}
void CompatibilityNative(){}

inline void HunterGetDouble(GLenum name,GLdouble*values){GLfloat v[2]{};glGetFloatv(name,v);values[0]=v[0];values[1]=v[1];}
#define glGetDoublev HunterGetDouble
#define glDepthRangef gpu->glDepthRangef
#define glDepthFunc gpu->glDepthFunc
#include "NativeHunterDraw.inl"
#undef glGetDoublev
#undef glDepthRangef
#undef glDepthFunc
#undef glBlendFuncSeparate
#undef glBlendEquationSeparate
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

unsigned observedBackdropPixels=0;
std::array<camera::Matrix,2>capturedBackdropPlanes{};unsigned capturedPlaneCalls=0;
int main(int argc,char**argv){
 rmgxr::hud_interleave::pixelProbe=+[](unsigned stage,int,bool){if(stage==3)++observedBackdropPixels;};

 if(argc>1&&std::string(argv[1])=="--telephoto")_putenv_s("RMG_XR_EXPERIMENTAL_TELEPHOTO_FOCUS","9130.697265");
 QGuiApplication app(argc,argv);QSurfaceFormat fmt;fmt.setVersion(3,3);fmt.setProfile(QSurfaceFormat::CoreProfile);QOffscreenSurface surface;surface.setFormat(fmt);surface.create();QOpenGLContext ctx;ctx.setFormat(fmt);assert(ctx.create()&&ctx.makeCurrent(&surface));gpu=ctx.extraFunctions();gpu->initializeOpenGLFunctions();_putenv_s("RMG_XR_DIRECT_EYES","1");_putenv_s("RMG_XR_SHARED_2D","1");VI.width=320;VI.height=228;clearPending=false;
 // Exercise owned integer values against a real linked GL program.
 {QOpenGLShaderProgram flags;
  assert(flags.addShaderFromSourceCode(QOpenGLShader::Vertex,"#version 330 core\nvoid main(){gl_Position=vec4(0,0,0,1);}"));
  assert(flags.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nuniform int uRMGXRNativeSbsEnabled;uniform int uRMGXRScreenDepth;out vec4 c;void main(){c=vec4(float(uRMGXRNativeSbsEnabled),float(uRMGXRScreenDepth),0,1);}"));
  assert(flags.link()&&flags.bind());rmgxr::uniform_locations::Cache cache;cache.Register(flags.programId());unsigned uploads=0;
  auto query=[&](unsigned id,const char*name){return gpu->glGetUniformLocation(id,name);};
  auto upload=[&](int loc,int v){++uploads;gpu->glUniform1i(loc,v);};
  for(auto slot:{rmgxr::uniform_locations::Slot::NativeSbsEnabled,rmgxr::uniform_locations::Slot::ScreenDepth}){
   for(int value:{0,1,0}){for(unsigned i=0;i<1000;++i)cache.SetInteger(flags.programId(),slot,value,query,upload);
    GLint actual=-1;gpu->glGetUniformiv(flags.programId(),cache.Get(flags.programId(),slot,query),&actual);assert(actual==value);}
  }assert(uploads==6&&gpu->glGetError()==GL_NO_ERROR);
  cache.Remove(flags.programId());cache.Register(flags.programId());cache.SetInteger(flags.programId(),rmgxr::uniform_locations::Slot::ScreenDepth,0,query,upload);assert(uploads==7);
  std::cout<<"Owned integer GPU PASS: 6000 requests produce six GL uploads with exact 0/1/0 values and lifetime reset\n";
 }

 auto*projection=&gSP.matrix.projection[0][0];std::fill(projection,projection+16,0);projection[0]=projection[5]=1;projection[10]=-1.02f;projection[11]=-1;projection[14]=-2.02f;
 for(unsigned eye=0;eye<2;++eye){std::copy(projection,projection+16,gNativeClipFromGameView[eye].begin());gNativeClipFromGameView[eye][12]=eye?900:-500;gNativeClipFromGameView[eye][13]=400;}
 GLuint fbo[3],tex[3],depth[3];gpu->glGenFramebuffers(3,fbo);gpu->glGenTextures(3,tex);gpu->glGenRenderbuffers(3,depth);
 for(int i=0;i<3;++i){gpu->glBindTexture(GL_TEXTURE_2D,tex[i]);gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,kEyeWidth,kEyeHeight,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[i]);gpu->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex[i],0);gpu->glBindRenderbuffer(GL_RENDERBUFFER,depth[i]);gpu->glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,kEyeWidth,kEyeHeight);gpu->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth[i]);assert(gpu->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);gpu->glClearColor(1,1,1,1);gpu->glClearDepthf(.7);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}
 gEyeFramebuffers[0]={fbo[0],fbo[1]};QOpenGLShaderProgram p;auto vs=rmgxr::DirectProjectionVertex("#version 330 core\nuniform vec2 tile;uniform float drawZ;out vec2 diagnosticUV;void main(){vec2 q=vec2(gl_VertexID&1,(gl_VertexID>>1)&1);diagnosticUV=q;gl_Position=vec4(mix(tile.x,tile.y,q.x),q.y*2.-1.,drawZ,1);}");assert(p.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));assert(p.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nuniform sampler2D sourceImage;uniform float sampleU;uniform int checkUV;in vec2 diagnosticUV;out vec4 c;void main(){c=checkUV!=0?vec4(diagnosticUV,0,1):texture(sourceImage,vec2(sampleU,.5));}"));assert(p.link()&&p.bind());rmgxr::uniform_locations::Local().Register(p.programId());GLuint vao;gpu->glGenVertexArrays(1,&vao);gpu->glBindVertexArray(vao);
 GLuint image;gpu->glGenTextures(1,&image);gpu->glActiveTexture(GL_TEXTURE0);gpu->glBindTexture(GL_TEXTURE_2D,image);unsigned char colors[]={255,0,0,255,0,0,255,255};gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,2,1,0,GL_RGBA,GL_UNSIGNED_BYTE,colors);gpu->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);gpu->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);p.setUniformValue("sourceImage",0);
 gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glViewport(5,6,70,50);gpu->glScissor(5,6,70,50);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthMask(GL_TRUE);gpu->glEnable(GL_SCISSOR_TEST);gpu->glEnable(GL_CULL_FACE);gpu->glDisable(GL_BLEND);
 std::vector<GLint>targets;auto draw=[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);targets.push_back(f);gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);};
 p.setUniformValue("tile",QVector2D(-1,0));p.setUniformValue("sampleU",.25f);DrawSharedBackdrop(p.programId(),draw,true,0);
 p.setUniformValue("tile",QVector2D(0,1));p.setUniformValue("sampleU",.75f);DrawSharedBackdrop(p.programId(),draw,true,0);
 assert((targets==std::vector<GLint>{GLint(fbo[0]),GLint(fbo[1]),GLint(fbo[2]),GLint(fbo[0]),GLint(fbo[1]),GLint(fbo[2])}));assert(gDirectPairs==2&&gFrameHasDraws&&ensures==2);
 assert(gpu->glIsEnabled(GL_DEPTH_TEST)&&gpu->glIsEnabled(GL_SCISSOR_TEST)&&gpu->glIsEnabled(GL_CULL_FACE)&&!gpu->glIsEnabled(GL_BLEND));GLboolean mask;gpu->glGetBooleanv(GL_DEPTH_WRITEMASK,&mask);assert(mask);GLint vp[4],sc[4];gpu->glGetIntegerv(GL_VIEWPORT,vp);gpu->glGetIntegerv(GL_SCISSOR_BOX,sc);assert(vp[0]==5&&vp[1]==6&&vp[2]==70&&vp[3]==50);assert(sc[0]==5&&sc[1]==6&&sc[2]==70&&sc[3]==50);
 for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,f);for(int x:{1,32,63,65,96,127})for(int y:{1,48,95}){unsigned char pixel[4];gpu->glReadPixels(x,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[x<64?0:2]==255&&pixel[x<64?2:0]==0&&pixel[3]==255);float z;gpu->glReadPixels(x,y,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&z);assert(std::abs(z-.7)<.0001);}}
 overlay::gSharedPhase.World();DrawSharedBackdrop(p.programId(),draw,true,0);assert(targets.size()==7&&targets.back()==GLint(fbo[2])&&ensures==2&&gDirectPairs==2);
 overlay::gSharedPhase.Reset();std::fill(projection,projection+16,0);DrawSharedBackdrop(p.programId(),draw,true,0);assert(targets.size()==8&&ensures==3&&gDirectPairs==2);DrawSharedBackdrop(p.programId(),draw,true,1);assert(targets.size()==8&&ensures==4);
 camera::Matrix sourceLens{},inverseLens{};sourceLens[0]=sourceLens[5]=1;sourceLens[10]=-1.02f;sourceLens[11]=-1;sourceLens[14]=-2.02f;assert(camera::InversePerspective(sourceLens.data(),inverseLens));gSharedLens.Observe(0,inverseLens);
 std::fill(projection,projection+16,0);projection[0]=2.f/320;projection[5]=-2.f/240;projection[15]=1;
 p.setUniformValue("tile",QVector2D(-1,1));p.setUniformValue("sampleU",.25f);DrawSharedBackdrop(p.programId(),draw,true,0);assert(targets.size()==11&&ensures==5&&gDirectPairs==3);
 for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,f);for(int x:{1,64,127})for(int y:{1,48,95}){unsigned char pixel[4];gpu->glReadPixels(x,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[0]==255&&pixel[2]==0);float z;gpu->glReadPixels(x,y,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&z);assert(std::abs(z-.7)<.0001);}}
 gSharedLens.Reset();DrawSharedBackdrop(p.programId(),draw,true,0);assert(targets.size()==12&&ensures==6&&gDirectPairs==3);
 for(auto&plane:gDirectProjection){plane={};plane[0]=plane[5]=plane[10]=plane[15]=1;}
 DrawSharedBackdrop(p.programId(),draw,true,0);assert(targets.size()==15&&ensures==7&&gDirectPairs==4);
 for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,f);unsigned char pixel[4];gpu->glReadPixels(64,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[0]==255&&pixel[2]==0);}

 // Real linked shader locations: cache driver results, including absent slots,
 // without changing uniform values or rendering. Lifetime reset queries again.
 rmgxr::uniform_locations::Cache locations;locations.Register(p.programId());unsigned locationQueries=0;auto queryLocation=[&](unsigned id,const char*name){++locationQueries;return gpu->glGetUniformLocation(id,name);};
 const auto enabledSlot=rmgxr::uniform_locations::Slot::DirectProjectionEnabled;const int enabledRaw=gpu->glGetUniformLocation(p.programId(),"uRMGXRDirectProjectionEnabled");
 for(unsigned i=0;i<2000;++i)assert(locations.Get(p.programId(),enabledSlot,queryLocation)==enabledRaw);assert(locationQueries==1);
 const auto absentSlot=rmgxr::uniform_locations::Slot::NativeCameraEnabled;assert(locations.Get(p.programId(),absentSlot,queryLocation)==-1);assert(locations.Get(p.programId(),absentSlot,queryLocation)==-1&&locationQueries==2);
 locations.Remove(p.programId());locations.Register(p.programId());assert(locations.Get(p.programId(),enabledSlot,queryLocation)==enabledRaw&&locationQueries==3);
 std::cout<<"Uniform location GPU PASS: real linked shader cached and raw locations match across 2000 repeated lookups; absent uniform and lifetime reset handled without changing pixels\n";
 // A later world fragment must remain in front of the background.
 unsigned char green[]={0,255,0,255};gpu->glBindTexture(GL_TEXTURE_2D,image);gpu->glTexSubImage2D(GL_TEXTURE_2D,0,0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,green);
 p.setUniformValue("tile",QVector2D(-.25f,.25f));gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthMask(GL_TRUE);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDisable(GL_CULL_FACE);
 for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glViewport(0,0,kEyeWidth,kEyeHeight);gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);unsigned char pixel[4];gpu->glReadPixels(64,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[0]==0&&pixel[1]==255);gpu->glReadPixels(8,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[0]==255&&pixel[1]==0);}
 gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);overlay::gSharedPhase.World();DrawSharedBackdrop(p.programId(),draw,true,0);assert(targets.size()==16&&gDirectPairs==4&&ensures==7);
 GLint enabled;gpu->glGetUniformiv(p.programId(),gpu->glGetUniformLocation(p.programId(),"uRMGXRDirectProjectionEnabled"),&enabled);assert(enabled==0);assert(gpu->glGetError()==GL_NO_ERROR);
 // Explicit source image follows proxy geometry: replace colors, keep depth,
 // then allow a later closer actor. Ordinary late backdrops remain rejected above.
 std::copy(sourceLens.begin(),sourceLens.end(),projection);p.setUniformValue("tile",QVector2D(-.5f,.5f));p.setUniformValue("sampleU",.75f);
 const auto before=targets.size();DrawSharedBackdrop(p.programId(),draw,true,0,nullptr,true,true);assert(targets.size()==before+3&&gDirectPairs==5);
 for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,f);unsigned char pixel[4];gpu->glReadPixels(64,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[2]==255&&pixel[1]==0);gpu->glReadPixels(8,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[0]==0&&pixel[1]==0&&pixel[2]==0&&pixel[3]==255);float z;gpu->glReadPixels(64,48,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&z);assert(std::abs(z-.5f)<.0001f);}
 p.setUniformValue("tile",QVector2D(-.25f,.25f));p.setUniformValue("sampleU",.25f);p.setUniformValue("drawZ",-.5f);
 for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glViewport(0,0,kEyeWidth,kEyeHeight);gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);unsigned char pixel[4];gpu->glReadPixels(64,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[1]==255&&pixel[2]==0);gpu->glReadPixels(8,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[2]==0&&pixel[1]==0&&pixel[0]==0);}
 std::cout<<"Explicit late image GPU PASS: source once, both eyes, image replaces proxy colors without depth writes; later closer actor remains visible; ordinary late background still rejected\n";
 // Captured auxiliary producer shape: 64-wide target versus 292-wide VI.
 // Keep original raster production and later sampling, without writing eyes.
 unsigned char eyeBefore[2][4];for(unsigned e=0;e<2;++e){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[e]);gpu->glReadPixels(64,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,eyeBefore[e]);}
 GLuint auxiliaryFbo=0,auxiliaryTexture=0;gpu->glGenFramebuffers(1,&auxiliaryFbo);gpu->glGenTextures(1,&auxiliaryTexture);gpu->glBindTexture(GL_TEXTURE_2D,auxiliaryTexture);gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,64,64,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);gpu->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);gpu->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);gpu->glBindFramebuffer(GL_FRAMEBUFFER,auxiliaryFbo);gpu->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,auxiliaryTexture,0);assert(gpu->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
 QOpenGLShaderProgram producer;assert(producer.addShaderFromSourceCode(QOpenGLShader::Vertex,"#version 330 core\nvoid main(){vec2 q=vec2(gl_VertexID&1,(gl_VertexID>>1)&1);gl_Position=vec4((q*2.-1.)*.5,0,1);}"));assert(producer.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nout vec4 c;void main(){c=vec4(0,0,0,1);}"));assert(producer.link()&&producer.bind());gpu->glViewport(0,0,64,64);gpu->glDisable(GL_DEPTH_TEST);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDisable(GL_BLEND);gpu->glClearColor(0,0,0,0);gpu->glClear(GL_COLOR_BUFFER_BIT);
 unsigned producerCalls=0;auto produce=[&]{++producerCalls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);};
 assert(rmgxr::two_d::RouteSourceOnlyTarget(292,64,1,produce)&&producerCalls==0);assert(rmgxr::two_d::RouteSourceOnlyTarget(292,64,2,produce)&&producerCalls==1);
 unsigned char generated[4];gpu->glReadPixels(32,32,1,1,GL_RGBA,GL_UNSIGNED_BYTE,generated);assert(generated[0]==0&&generated[3]==255);
 for(unsigned e=0;e<2;++e){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[e]);unsigned char px[4];gpu->glReadPixels(64,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);assert(std::equal(px,px+4,eyeBefore[e]));}
 QOpenGLShaderProgram consumer;assert(consumer.addShaderFromSourceCode(QOpenGLShader::Vertex,"#version 330 core\nout vec2 uv;void main(){uv=vec2(gl_VertexID&1,(gl_VertexID>>1)&1);gl_Position=vec4(uv*2.-1.,0,1);}"));assert(consumer.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nuniform sampler2D producerImage;in vec2 uv;out vec4 c;void main(){c=texture(producerImage,uv);}"));assert(consumer.link()&&consumer.bind());gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glViewport(0,0,kEyeWidth,kEyeHeight);gpu->glActiveTexture(GL_TEXTURE0);gpu->glBindTexture(GL_TEXTURE_2D,auxiliaryTexture);consumer.setUniformValue("producerImage",0);gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);gpu->glReadPixels(64,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,generated);assert(generated[0]==0&&generated[3]==255);gpu->glReadPixels(1,1,1,1,GL_RGBA,GL_UNSIGNED_BYTE,generated);assert(generated[3]==0);
 // A full-width depth-producing pass must also stay off eye color AND depth.
 float eyeDepthBefore[2]{};unsigned char depthEyeColor[2][4];
 for(unsigned e=0;e<2;++e){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[e]);gpu->glReadPixels(64,48,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&eyeDepthBefore[e]);gpu->glReadPixels(64,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,depthEyeColor[e]);}
 QOpenGLShaderProgram depthProducer;assert(depthProducer.addShaderFromSourceCode(QOpenGLShader::Vertex,"#version 330 core\nvoid main(){vec2 q=vec2(gl_VertexID&1,(gl_VertexID>>1)&1);gl_Position=vec4(q*2.-1.,0,1);}"));assert(depthProducer.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nout vec4 c;void main(){gl_FragDepth=.1;c=vec4(0,0,0,.6);}"));assert(depthProducer.link()&&depthProducer.bind());
 GLuint probeDepth=0;gpu->glGenRenderbuffers(1,&probeDepth);gpu->glBindRenderbuffer(GL_RENDERBUFFER,probeDepth);gpu->glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,64,64);gpu->glBindFramebuffer(GL_FRAMEBUFFER,auxiliaryFbo);gpu->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,probeDepth);assert(gpu->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);gpu->glViewport(0,0,64,64);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthFunc(GL_ALWAYS);gpu->glDepthMask(GL_TRUE);gpu->glDisable(GL_BLEND);
 unsigned depthCalls=0;auto writeDepth=[&]{++depthCalls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);};
 assert(rmgxr::two_d::RouteSourceOnlyTarget(320,320,1,writeDepth,4040704,4040704)&&depthCalls==0);
 assert(rmgxr::two_d::RouteSourceOnlyTarget(320,320,2,writeDepth,4040704,4040704)&&depthCalls==1);
 float writtenDepth=0;gpu->glReadPixels(32,32,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&writtenDepth);assert(std::abs(writtenDepth-.1f)<.0001f);
 for(unsigned e=0;e<2;++e){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[e]);float z=0;unsigned char rgba[4];gpu->glReadPixels(64,48,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&z);gpu->glReadPixels(64,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,rgba);assert(z==eyeDepthBefore[e]&&std::equal(rgba,rgba+4,depthEyeColor[e]));}
 gpu->glDisable(GL_DEPTH_TEST);gpu->glDepthFunc(GL_LESS);gpu->glDeleteRenderbuffers(1,&probeDepth);gpu->glDeleteFramebuffers(1,&auxiliaryFbo);gpu->glDeleteTextures(1,&auxiliaryTexture);assert(gpu->glGetError()==GL_NO_ERROR);
 std::cout<<"Full-size depth producer GPU PASS: preclip skipped, source depth written once, both eye color/depth unchanged\n";
 std::cout<<"Auxiliary image producer GPU PASS: preclip skipped, original source executed once into 64x64 image; both eye colors unchanged; later texture sampling retains opaque silhouette and transparent border\n";
 // Original FILL pixel dots use the live backdrop path, not HUD or a clear.
 kEyeWidth=320;kEyeHeight=240;VI.width=320;VI.height=240;available=true;clearPending=false;gNativeCamera=gExternalTargets=true;overlay::gSharedPhase.Reset();
 gDP.colorImage.width=320;gDP.colorImage.address=4040704;gDP.depthImageAddress=2629632;gDP.otherMode._u64=0x382c200f0a4000ULL;gDP.scissor.ulx=8;gDP.scissor.uly=8;gDP.scissor.lrx=312;gDP.scissor.lry=232;
 const camera::Matrix starsLens{1.81065369f,0,0,0,0,2.41419983f,0,0,0,0,-1.0015564f,-1,0,0,-20.015625f,0};std::copy(starsLens.begin(),starsLens.end(),projection);
 GLuint sf[3],st[3],sd[3];gpu->glGenFramebuffers(3,sf);gpu->glGenTextures(3,st);gpu->glGenRenderbuffers(3,sd);
 for(unsigned i=0;i<3;++i){gpu->glBindTexture(GL_TEXTURE_2D,st[i]);gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,320,240,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);gpu->glBindFramebuffer(GL_FRAMEBUFFER,sf[i]);gpu->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,st[i],0);gpu->glBindRenderbuffer(GL_RENDERBUFFER,sd[i]);gpu->glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,320,240);gpu->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,sd[i]);assert(gpu->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);}
 gEyeFramebuffers[0]={sf[0],sf[1]};QOpenGLShaderProgram dots;const auto dotsVertex=rmgxr::DirectProjectionVertex("#version 330 core\nuniform vec4 pixelRect;void main(){vec2 q=vec2(gl_VertexID&1,(gl_VertexID>>1)&1);gl_Position=vec4(mix(pixelRect.xy,pixelRect.zw,q)/320.-1.,0,1);}");assert(dots.addShaderFromSourceCode(QOpenGLShader::Vertex,dotsVertex.c_str()));assert(dots.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nuniform vec4 dotColor;out vec4 c;void main(){c=dotColor;}"));assert(dots.link()&&dots.bind());
 const std::array<std::array<int,2>,3>positions{{{64,50},{200,80},{160,120}}};const std::array<std::array<int,3>,3>dotColors{{{255,255,255},{255,80,20},{40,100,255}}};
 auto starRender=[&](float moved,float yaw,bool surround=false,float pitch=0,bool supported=true,float pan=0,float compensate=0){
  rmgxr::sparse_sky::RasterScope sparseScope(surround,supported);
  for(unsigned i=0;i<3;++i){gpu->glBindFramebuffer(GL_FRAMEBUFFER,sf[i]);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glClearColor(0,0,0,1);gpu->glClearDepthf(.65f);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}
  camera::Matrix view{};view[0]=view[10]=std::cos(yaw);view[2]=-std::sin(yaw);view[8]=std::sin(yaw);view[5]=view[15]=1;camera::Matrix tilt{};tilt[0]=tilt[15]=1;tilt[5]=tilt[10]=std::cos(pitch);tilt[6]=std::sin(pitch);tilt[9]=-std::sin(pitch);view=camera::Multiply(view,tilt);camera::Matrix cancel{};cancel[0]=cancel[10]=std::cos(compensate);cancel[2]=-std::sin(compensate);cancel[8]=std::sin(compensate);cancel[5]=cancel[15]=1;view=camera::Multiply(view,cancel);view[12]=moved;view[13]=moved*.3f;view[14]=moved*.7f;
  for(unsigned e=0;e<2;++e){gNativeClipFromGameView[e]=camera::Multiply(starsLens,view);gNativeClipFromGameView[e][12]+=e?30:-30;}
  unsigned eyeCalls=0,sourceCalls=0;
  for(unsigned i=0;i<positions.size();++i){const std::array<float,2>xy{positions[i][0]+pan,float(positions[i][1])};assert(overlay::SharedPixelBackdrop(xy[0],xy[1],xy[0]+1,xy[1]+1));dots.setUniformValue("pixelRect",QVector4D(xy[0],xy[1],xy[0]+1,xy[1]+1));dots.setUniformValue("dotColor",QVector4D(dotColors[i][0]/255.f,dotColors[i][1]/255.f,dotColors[i][2]/255.f,1));gpu->glBindFramebuffer(GL_FRAMEBUFFER,sf[2]);gpu->glViewport(0,0,640,640);gpu->glScissor(8,8,304,224);gpu->glEnable(GL_SCISSOR_TEST);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthFunc(GL_LESS);gpu->glDepthMask(GL_TRUE);gpu->glDisable(GL_BLEND);
   rmgxr::sparse_sky::RasterScope markScope(surround,supported,{xy[0]+.5f,xy[1]+.5f});DrawSharedBackdrop(dots.programId(),[&]{GLint target;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&target);if(target==GLint(sf[2]))++sourceCalls;else ++eyeCalls;gpu->glDrawArraysInstanced(GL_TRIANGLE_STRIP,0,4,rmgxr::sparse_sky::dispatch.instances);},false,0,nullptr,false,false,true);
   GLint vp[4];gpu->glGetIntegerv(GL_VIEWPORT,vp);assert(vp[2]==640&&vp[3]==640&&gpu->glIsEnabled(GL_DEPTH_TEST)&&gpu->glIsEnabled(GL_SCISSOR_TEST));unsigned char sourcePixel[4];gpu->glReadPixels(xy[0],xy[1],1,1,GL_RGBA,GL_UNSIGNED_BYTE,sourcePixel);for(unsigned c=0;c<3;++c)assert(sourcePixel[c]==dotColors[i][c]);
  }
  assert(eyeCalls==6&&sourceCalls==3&&rmgxr::sparse_sky::dispatch.instances==1);std::vector<unsigned char>result;
  for(unsigned e=0;e<2;++e){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,sf[e]);std::vector<unsigned char>pixels(320*240*4);gpu->glReadPixels(0,0,320,240,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());if(!yaw&&pitch==0&&!surround){for(unsigned i=0;i<positions.size();++i){const auto at=((239-positions[i][1])*320+positions[i][0])*4;for(unsigned c=0;c<3;++c)assert(pixels[at+c]==dotColors[i][c]);}assert(pixels[(10*320+10)*4]==0);}float z;gpu->glReadPixels(160,119,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&z);assert(std::abs(z-.65f)<.0001f);result.insert(result.end(),pixels.begin(),pixels.end());}return result;
 };
 const auto stars=starRender(0,0);assert(starRender(100,0)==stars);assert(starRender(-200,0)==stars);assert(starRender(0,.15f)!=stars);starRender(0,0);
 const auto surrounding=starRender(0,0,true);assert(starRender(100,0,true)==surrounding);assert(starRender(-200,0,true)==surrounding);assert(starRender(0,0,true,0,false)==stars);
 const float delta=(2.f*4/320)*3.14159265359f/7;assert(starRender(0,delta,true,0,true,4)==surrounding);assert(starRender(0,-delta,true,0,true,-4)==surrounding);
 unsigned views=0;for(float yaw:{0.f,.78539816f,1.57079633f,2.35619449f,3.14159265f,3.92699082f,4.71238898f,5.49778714f})for(float pitch:{-1.57079633f,-1.04719755f,0.f,1.04719755f,1.57079633f}){
  const auto image=starRender(0,yaw,true,pitch);assert(starRender(0,yaw,true,pitch,true,4,delta)==image);assert(starRender(0,yaw,true,pitch,true,-4,-delta)==image);unsigned lit=0;for(unsigned i=0;i<image.size();i+=4)lit+=image[i]||image[i+1]||image[i+2];assert(lit>0&&lit<4000);assert(std::equal(image.begin(),image.begin()+320*240*4,image.begin()+320*240*4));++views;
 }
 assert(views==40&&!rmgxr::sparse_sky::dispatch.pixel&&rmgxr::sparse_sky::dispatch.instances==1);starRender(0,0,true);
 std::cout<<"Sparse sky sphere GPU PASS:40 yaw/pitch views incl rear/poles retain original colored marks, both eyes equal; coherent source-pan/yaw compensation and source once, bounded instancing callbacks, head/IPD invariant, unavailable-instancing fallback and scope/GL/depth restoration\n";
 QOpenGLShaderProgram foreground;assert(foreground.addShaderFromSourceCode(QOpenGLShader::Vertex,"#version 330 core\nvoid main(){vec2 p=vec2(gl_VertexID&1,(gl_VertexID>>1)&1)*.08-.04;gl_Position=vec4(p,0,1);}"));assert(foreground.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nout vec4 c;void main(){c=vec4(0,1,0,1);}"));assert(foreground.link()&&foreground.bind());gpu->glDisable(GL_SCISSOR_TEST);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthMask(GL_TRUE);for(unsigned e=0;e<2;++e){gpu->glBindFramebuffer(GL_FRAMEBUFFER,sf[e]);gpu->glViewport(0,0,320,240);gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);unsigned char pixel[4];gpu->glReadPixels(160,119,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[0]==0&&pixel[1]==255&&pixel[2]==0);}
 assert(gpu->glGetError()==GL_NO_ERROR);std::cout<<"Solid pixel backdrop GPU PASS: three original colored1px fills in both eyes and source once, black surround, head/IPD translation invariant, yaw retained, stored eye depth and source GL state retained, later foreground occludes\n";
 std::cout<<"Shared direct backdrop GPU PASS: two original live sampled tiles -> both eye buffers, no merge target; desktop once per tile; no head/IPD parallax, unchanged depth, scissor/viewport/depth/cull/blend restored; late-world and invalid-lens fallback do not acquire eyes; ortho source uses observed cached perspective lens, cache reset uses runtime plane for pixel UI; invalid plane declines without eye writes; foreground world pixels occlude backdrop and late background cannot overwrite\n";
 // User-controlled finite background plane: original image aspect/UVs, no
 // edge extension, per-eye displacement, unchanged depth and desktop output.
 kEyeWidth=129;kEyeHeight=97;VI.width=320;VI.height=240;gEyeFramebuffers[0]={fbo[0],fbo[1]};
 gSharedLens.Reset();overlay::gSharedPhase.Reset();std::fill(projection,projection+16,0);projection[0]=projection[5]=projection[15]=1;
 p.bind();gpu->glBindVertexArray(vao);gpu->glBindTexture(GL_TEXTURE_2D,image);p.setUniformValue("tile",QVector2D(-1,1));p.setUniformValue("sampleU",.75f);
 unsigned controlledSamples=0;
 for(float scale:{.25f,.5f,.75f}){
  float control[2][16]{};for(unsigned e=0;e<2;++e){control[e][0]=control[e][5]=scale;control[e][10]=control[e][15]=1;control[e][12]=e?.1f:-.1f;}
  rmgxr::backdrop_screen::Set(true,control);assert(rmgxr::backdrop_screen::current.enabled);
  for(unsigned e=0;e<2;++e){gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[e]);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glClearColor(1,1,1,1);gpu->glClearDepthf(.7f);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glViewport(0,0,129,97);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthMask(GL_TRUE);gpu->glDisable(GL_CULL_FACE);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDisable(GL_BLEND);
  unsigned calls=0;DrawSharedBackdrop(p.programId(),[&]{++calls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},true,0,nullptr,false,false,true);assert(calls==3);
  for(unsigned e=0;e<2;++e){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[e]);std::vector<unsigned char>pixels(129*97*4);gpu->glReadPixels(0,0,129,97,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
   for(unsigned y=0;y<97;++y)for(unsigned x=0;x<129;++x){const float nx=2*(x+.5f)/129-1,ny=2*(y+.5f)/97-1;const bool inside=std::abs(nx-(e?.1f:-.1f))<scale&&std::abs(ny)<scale;const auto i=(y*129+x)*4;
    assert(pixels[i]==(inside?0:255)&&pixels[i+1]==(inside?0:255)&&pixels[i+2]==255);++controlledSamples;}
   float z;gpu->glReadPixels(64,48,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&z);assert(std::abs(z-.7f)<.0001f);
  }
  gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[2]);unsigned char desktop[4];gpu->glReadPixels(64,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,desktop);assert(desktop[0]==0&&desktop[2]==255);
 }
 float invalid[2][16]{};rmgxr::backdrop_screen::Set(true,invalid);assert(!rmgxr::backdrop_screen::current.enabled);
 invalid[0][0]=NAN;rmgxr::backdrop_screen::Set(true,invalid);assert(!rmgxr::backdrop_screen::current.enabled);
 assert(gpu->glGetError()==GL_NO_ERROR);
 std::cout<<"Background screen GPU PASS: "<<controlledSamples<<" independent rectangle pixels; three scales, distinct eye planes, no edge stretching, depth unchanged, desktop once, invalid matrices decline\n";
 if(::rmgxr::telephoto::RuntimeFocus()>0){
  const camera::Matrix sourceLens{28.6413422f,0,0,0,0,38.1884613f,0,0,0,0,-4.13844299f,-1,0,0,-32253.6113f,0};
  camera::Matrix inverse;assert(camera::InversePerspective(sourceLens.data(),inverse));gSharedLens.Observe(SharedRomKey(),inverse);
  overlay::gSharedPhase.Reset();std::fill(projection,projection+16,0);projection[0]=projection[5]=projection[15]=1;
  p.bind();gpu->glBindVertexArray(vao);gpu->glBindTexture(GL_TEXTURE_2D,image);p.setUniformValue("tile",QVector2D(-1,1));p.setUniformValue("sampleU",.75f);
  unsigned samples=0;constexpr float focus=9130.697265f;
  const float halfW=focus/28.6413422f/100,halfH=focus/38.1884613f/100,distance=halfW;
  for(float head:{-.2f,0.f,.2f}){
   for(unsigned e=0;e<2;++e){const float hx=head+(e?.032f:-.032f);auto&m=gNativeClipFromGameView[e];m={};m[0]=.01f;m[5]=.013333333f;m[10]=-.010002f;m[11]=-.01f;m[14]=-.10001f;m[12]=-hx;
    gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[e]);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glClearColor(1,1,1,1);gpu->glClearDepthf(.7f);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}
   gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glViewport(0,0,129,97);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDisable(GL_BLEND);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthMask(GL_TRUE);
   unsigned calls=0;DrawSharedBackdrop(p.programId(),[&]{++calls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},true,0,nullptr,false,false,true);assert(calls==3);
   for(unsigned e=0;e<2;++e){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[e]);std::vector<unsigned char>pixels(129*97*4);gpu->glReadPixels(0,0,129,97,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
    const float hx=head+(e?.032f:-.032f);
    for(unsigned y=0;y<97;++y)for(unsigned x=0;x<129;++x){const float nx=2*(x+.5f)/129-1,ny=2*(y+.5f)/97-1;
     const bool inside=nx>(-halfW-hx)/distance&&nx<(halfW-hx)/distance&&std::abs(ny)<halfH/distance*1.3333333f;const auto i=(y*129+x)*4;
     assert(pixels[i]==(inside?0:255)&&pixels[i+1]==(inside?0:255)&&pixels[i+2]==255);++samples;}
    float z;gpu->glReadPixels(64,48,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&z);assert(std::abs(z-.7f)<.0001f);
   }
  }
  std::cout<<"Telephoto direct backdrop GPU PASS: "<<samples<<" independent finite-plane pixels, six eye/head offsets, original callbacks once per target and depth preserved\n";
  ::rmgxr::inspector::ViewPlaneEvidence floor;floor.valid=true;floor.normal={0,.705548138,.708661997};floor.distance=6574.18659;floor.span=20;
  for(unsigned frame=0;frame<2;++frame){for(unsigned i=0;i<12;++i){floor.center={double(i)*40,-120,-9150};::rmgxr::telephoto::ground.Observe(inverse,floor);}::rmgxr::telephoto::ground.EndFrame();}
  for(unsigned empty=0;empty<12;++empty)::rmgxr::telephoto::ground.EndFrame(false); // Same source image: no plane aging.
  ::rmgxr::telephoto::Plan fit;assert(::rmgxr::telephoto::Make(inverse,focus,fit));camera::Matrix surface;assert(::rmgxr::telephoto::ground.Get(inverse,fit,surface));
  unsigned groundSamples=0;
  for(bool viewportMapped:{false,true}){
   p.setUniformValue("checkUV",viewportMapped?1:0);
   camera::Matrix screenLens=inverse;
   if(viewportMapped){camera::Matrix viewport;const float scale[3]={576,432,0},translate[3]={-213.25f,-126,0};assert(::rmgxr::telephoto::ViewportInverse(scale,translate,320,240,viewport));screenLens=camera::Multiply(inverse,viewport);::rmgxr::telephoto::framing.Observe(inverse,screenLens);}
   else ::rmgxr::telephoto::framing.Reset();
   assert(::rmgxr::telephoto::Make(screenLens,focus,fit));

  for(float head:{-.2f,0.f,.2f}){
   for(unsigned e=0;e<2;++e){const float hx=head+(e?.032f:-.032f);auto&m=gNativeClipFromGameView[e];m={};m[0]=.01f;m[5]=.013333333f;m[10]=-.010002f;m[11]=-.01f;m[14]=-.10001f;m[12]=-hx;
    gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[e]);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glClearColor(1,1,1,1);gpu->glClearDepthf(.7f);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}
   gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glViewport(0,0,129,97);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDisable(GL_BLEND);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthMask(GL_TRUE);
   unsigned calls=0;DrawSharedBackdrop(p.programId(),[&]{++calls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},true,0,nullptr,false,false,true);assert(calls==3);
   for(unsigned e=0;e<2;++e){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[e]);std::vector<unsigned char>pixels(129*97*4);gpu->glReadPixels(0,0,129,97,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
    const double hx=(head+(e?.032f:-.032f))*100;
    for(unsigned y=0;y<97;++y)for(unsigned x=0;x<129;++x){const double nx=2*(x+.5)/129-1,ny=2*(y+.5)/97-1;
     const double dx=nx,dy=ny/1.3333333,dz=-1;
     const double den=floor.normal[0]*dx+floor.normal[1]*dy+floor.normal[2]*dz;
     const double ox=hx-fit.shiftX,oy=-fit.shiftY,oz=-fit.shift;
     const double t=-(floor.normal[0]*ox+floor.normal[1]*oy+floor.normal[2]*oz+floor.distance)/den;
     const double z=oz-t;double u=28.6413422*(ox+t*dx)/-z,v=38.1884613*(oy+t*dy)/-z;
     if(viewportMapped){u=3.6*u-2.3328125;v=3.6*v+2.05;}
     if(std::abs(std::abs(u)-1)<.0002||std::abs(std::abs(v)-1)<.0002)continue;
     const bool inside=t>0&&std::abs(u)<1&&std::abs(v)<1;const auto at=(y*129+x)*4;
     if(viewportMapped&&inside){assert(std::abs(int(pixels[at])-int(std::lround((u+1)*127.5)))<=2&&std::abs(int(pixels[at+1])-int(std::lround((v+1)*127.5)))<=2&&pixels[at+2]==0);}
     else assert(pixels[at]==(inside?0:255)&&pixels[at+1]==(inside?0:255)&&pixels[at+2]==255);++groundSamples;}
    float z;gpu->glReadPixels(64,48,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&z);assert(std::abs(z-.7f)<.0001f);
   }
  }
  }
  ::rmgxr::telephoto::framing.Reset();
  ::rmgxr::telephoto::ground.Reset();std::cout<<"Sloped ground GPU PASS: "<<groundSamples<<" independent ray/plane/UV pixels, full and captured shifted viewport, twelve eye/head views, same callbacks and retained depth\n";
 }
 // Captured reflected, camera-translated projection inherited by RDP menu
 // tiles: old full-matrix inverse places artwork far outside the eye FOV.
 {
 const camera::Matrix inherited{-1.75337219f,0,0,0,0,2.33782959f,0,0,0,0,-1.02104187f,-1,0,-478.790405f,-32.3368378f,0};
 std::copy(inherited.begin(),inherited.end(),projection);camera::Matrix oldInverse{},rays{};assert(camera::InversePerspective(projection,oldInverse));
 camera::Matrix eye{};eye[0]=eye[5]=1;eye[10]=-1.002f;eye[11]=-1;eye[14]=-.2f;
 assert(backdrop::RotationOnly(oldInverse,eye,rays));assert(std::abs(rays[13]/rays[15])>5);
 gSharedLens.Reset();overlay::gSharedPhase.Reset();::rmgxr::backdrop_screen::current={};
 ::rmgxr::telephoto::framing.Reset();::rmgxr::telephoto::ground.Reset();VI.width=480;VI.height=360;
 for(unsigned e=0;e<2;++e){gNativeClipFromGameView[e]=eye;gNativeClipFromGameView[e][12]=e?40.f:-40.f;
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[e]);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glClearColor(0,0,0,1);gpu->glClearDepthf(.7f);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 }
 gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glViewport(0,0,129,97);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDisable(GL_CULL_FACE);gpu->glDisable(GL_BLEND);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthMask(GL_TRUE);
 gpu->glBindVertexArray(vao);p.bind();gpu->glActiveTexture(GL_TEXTURE0);gpu->glBindTexture(GL_TEXTURE_2D,image);p.setUniformValue("tile",QVector2D(-1,1));p.setUniformValue("checkUV",1);p.setUniformValue("drawZ",0.f);
 unsigned calls=0;DrawSharedBackdrop(p.programId(),[&]{++calls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},true,0,nullptr,false,false,true);assert(calls==3);
 for(unsigned e=0;e<2;++e){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[e]);unsigned char center[4],left[4],right[4];
  gpu->glReadPixels(64,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,center);gpu->glReadPixels(44,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,left);gpu->glReadPixels(84,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,right);
  assert(center[0]>110&&center[0]<145&&center[1]>110&&center[1]<145);assert(left[0]<center[0]&&right[0]>center[0]);
  float z=0;gpu->glReadPixels(64,48,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&z);assert(std::abs(z-.7f)<.0001f);
 }
 assert(gpu->glGetError()==GL_NO_ERROR);
 std::cout<<"Inherited raster camera GPU PASS: captured mirrored/translated source projection reproduces >5-FOV displacement under old inverse; factored artwork centered/upright in both eyes, source once and depth unchanged\n";
 }
 assert(observedBackdropPixels>0);rmgxr::hud_interleave::pixelProbe=nullptr;
 std::cout<<"Background pixel-probe GPU PASS: actual backdrop eye callback observed without changing source/depth/state or image\n";
 // Explicit World raster sprites: adjustable physical distance keeps all
 // strips on one game-view plane instead of the independent HUD.
 {const float sourceLens[]{2.5319519f,0,0,0,0,3.37593079f,0,0,0,0,-1.00019836f,-1,0,0,-4.00039673f,0};
  p.bind();gpu->glBindVertexArray(vao);p.setUniformValue("tile",QVector2D(-.5f,.5f));p.setUniformValue("checkUV",1);p.setUniformValue("drawZ",0.f);
  double disparities[2]{};unsigned pass=0;
  for(float distance:{2.f,6.f}){
   camera::Matrix plane;assert(rmgxr::screen_geometry::ManualRasterPlane(sourceLens,distance,1,100,plane));std::array<camera::Matrix,2>clips;
   for(unsigned e=0;e<2;++e){camera::Matrix eye{};eye[0]=eye[5]=1;eye[10]=-1.0002f;eye[11]=-1;eye[14]=-.02f;eye[12]=e?-3.2f:3.2f;clips[e]=camera::Multiply(eye,plane);
    gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[e]);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glClearColor(0,0,1,1);gpu->glClearDepthf(.7f);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
   }
   gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glViewport(0,0,129,97);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDisable(GL_CULL_FACE);gpu->glDisable(GL_DEPTH_TEST);
   unsigned counts[3]{};assert(DrawHunterPlane(p.programId(),[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);++counts[f==GLint(fbo[0])?0:f==GLint(fbo[1])?1:2];gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},true,0,{9,distance,1},&clips));assert(counts[0]==1&&counts[1]==1&&counts[2]==1);
   double center[2]{};for(unsigned e=0;e<2;++e){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[e]);std::vector<unsigned char>pixels(129*97*4);gpu->glReadPixels(0,0,129,97,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());unsigned n=0;for(unsigned y=0;y<97;++y)for(unsigned x=0;x<129;++x)if(pixels[(y*129+x)*4+2]<250){center[e]+=x;++n;}assert(n>100);center[e]/=n;float depth;gpu->glReadPixels(64,48,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depth);assert(std::abs(depth-.7f)<.0001f);}
   disparities[pass++]=std::abs(center[0]-center[1]);
  }
  assert(disparities[0]>disparities[1]);assert(gpu->glGetError()==GL_NO_ERROR);std::cout<<"Manual World raster GPU PASS: two physical distances give distinct stereo disparity, same-plane strips, both eyes/source once, original eye depth unchanged\n";
 }
 // Explicit Hunter planes: actual production helper, two eye callbacks and one source.
 gNativeCamera=gExternalTargets=true;available=true;clearPending=false;
 p.bind();p.setUniformValue("tile",QVector2D(-1,1));p.setUniformValue("checkUV",1);p.setUniformValue("drawZ",0.f);
 gpu->glBindVertexArray(vao);
 for(auto&m:gDirectProjection){m={};m[0]=1;m[5]=.75f;m[10]=-1.0002f;m[11]=-1;m[14]=2.480498f;m[15]=2.5f;}
 auto manualRun=[&](unsigned mode,float scale,float distance,float clearDepth){
  for(unsigned eye=0;eye<2;++eye){gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[eye]);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glClearColor(0,0,1,1);gpu->glClearDepthf(clearDepth);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glViewport(7,8,70,50);gpu->glScissor(7,8,70,50);gpu->glEnable(GL_SCISSOR_TEST);gpu->glEnable(GL_CULL_FACE);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthMask(GL_TRUE);gpu->glDepthFunc(GL_GREATER);
  unsigned source=0,left=0,right=0;auto drawManual=[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);if(f==GLint(fbo[0]))++left;else if(f==GLint(fbo[1]))++right;else ++source;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);};
  assert(DrawHunterPlane(p.programId(),drawManual,true,0,{mode,distance,scale}));assert(source==1&&left==1&&right==1);
  GLint function=0;gpu->glGetIntegerv(GL_DEPTH_FUNC,&function);assert(function==GL_GREATER);assert(gpu->glIsEnabled(GL_CULL_FACE)&&gpu->glIsEnabled(GL_SCISSOR_TEST));
  GLint view[4]{};gpu->glGetIntegerv(GL_VIEWPORT,view);assert(view[0]==7&&view[1]==8&&view[2]==70&&view[3]==50);
  unsigned visible=0;
  for(unsigned eye=0;eye<2;++eye){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[eye]);std::vector<unsigned char>pixels(129*97*4);gpu->glReadPixels(0,0,129,97,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());for(unsigned i=0;i<129*97;++i)visible+=pixels[i*4+2]<250;float z;gpu->glReadPixels(64,48,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&z);assert(std::abs(z-clearDepth)<.0001f);}
  return visible;
 };
 const auto ordinary=manualRun(8,1,1.5f,.7f),large=manualRun(8,2,1.5f,.7f),far=manualRun(8,1,3,.7f);
 assert(ordinary>0&&large>ordinary&&far<ordinary);assert(manualRun(10,1,1.5f,.7f)==0);assert(manualRun(10,1,1.5f,1)>0);assert(gpu->glGetError()==GL_NO_ERROR);
 std::cout<<"Hunter manual planes GPU PASS: live size/depth pixels, HUD overlay, background behind geometry, two same-frame eye callbacks and one restored source, retained depth/function/viewport/cull/scissor\n";
 // Actual N64 shader output is source-raster clip, even for world triangles.
 // It packs320x240 into640x640; the VI then flipsY. A manual plane must use
 // raster mapping rather than treating stereo/world intent as native NDC.
 {
  VI.width=320;VI.height=240;GLuint planeVao=0,planeVbo=0;gpu->glGenVertexArrays(1,&planeVao);gpu->glBindVertexArray(planeVao);gpu->glGenBuffers(1,&planeVbo);gpu->glBindBuffer(GL_ARRAY_BUFFER,planeVbo);const float corners[]{-1,-1,1,-1,-1,1,1,1};gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(corners),corners,GL_STATIC_DRAW);gpu->glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,0,nullptr);gpu->glEnableVertexAttribArray(0);QOpenGLShaderProgram rasterPlane;
  const auto vs=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec2 position;out vec2 authored;void main(){authored=(position+1)*.5;vec2 pixel=mix(vec2(40,40),vec2(280,200),authored);gl_Position=vec4((pixel-vec2(320))/320.,0,1);}");
  assert(rasterPlane.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));assert(rasterPlane.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nin vec2 authored;out vec4 c;void main(){c=authored.y<.5?vec4(1,0,0,1):vec4(0,1,0,1);}"));assert(rasterPlane.link()&&rasterPlane.bind());
  const auto run=[&](bool ndc){for(unsigned e=0;e<3;++e){gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[e]);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glClearDepthf(1);gpu->glClearColor(0,0,0,1);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glViewport(0,0,129,97);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDisable(GL_CULL_FACE);gpu->glDisable(GL_DEPTH_TEST);gpu->glBindVertexArray(planeVao);rasterPlane.bind();unsigned calls=0;assert(DrawHunterPlane(rasterPlane.programId(),[&]{++calls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},ndc,0,{10,20,7.4f}));assert(calls==3);std::array<std::vector<unsigned char>,3> images;for(unsigned e=0;e<3;++e){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[e]);images[e].resize(129*97*4);gpu->glReadPixels(0,0,129,97,GL_RGBA,GL_UNSIGNED_BYTE,images[e].data());}return images;};
  const auto wrong=run(true),upright=run(false);assert(wrong[2]==upright[2]);
  for(unsigned e=0;e<2;++e){double yRed=0,yGreen=0;unsigned red=0,green=0;for(unsigned y=0;y<97;++y)for(unsigned x=0;x<129;++x){const auto at=(y*129+x)*4;const auto&im=upright[e];if(im[at]>250&&im[at+1]<3){yRed+=y;++red;}if(im[at+1]>250&&im[at]<3){yGreen+=y;++green;}}std::cerr<<"plane-eye="<<e<<" red="<<red<<" green="<<green<<" y="<<(red?yRed/red:0)<<","<<(green?yGreen/green:0)<<"\n";assert(red>5&&green>5&&yRed/red>yGreen/green);assert(upright[e]!=wrong[e]);}
  gpu->glDeleteBuffers(1,&planeVbo);gpu->glDeleteVertexArrays(1,&planeVao);gpu->glBindVertexArray(vao);assert(gpu->glGetError()==GL_NO_ERROR);std::cout<<"Manual source-raster plane GPU PASS: authored top red above bottom green in both eyes at20m/7.4; old NDC intent reproduces wrong placement; source pixels identical, source once\n";
 }
 // The captured room's complete 40-row COPY command stays in authored order.
 // First row clears proxy color once; all following rows survive, actor draws later.
 {
  QOpenGLShaderProgram room;
  assert(room.addShaderFromSourceCode(QOpenGLShader::Vertex,QString::fromStdString(rmgxr::DirectProjectionVertex("#version 330 core\nuniform vec4 rowBounds;void main(){vec2 uv=vec2(gl_VertexID&1,(gl_VertexID>>1)&1);gl_Position=vec4(mix(rowBounds.xy,rowBounds.zw,uv)/320.-1.,0,1);}"))));
  assert(room.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nuniform vec4 ink;out vec4 color;void main(){color=ink;}"));assert(room.link()&&room.bind());
  gSharedLens.Reset();std::fill(projection,projection+16,0);VI.width=320;VI.height=240;overlay::gSharedPhase.World();::rmgxr::telephoto::framing.Reset();::rmgxr::telephoto::ground.Reset();
  ::rmgxr::backdrop_screen::current={};::rmgxr::backdrop_screen::current.enabled=true;
  for(auto& m : ::rmgxr::backdrop_screen::current.clip){m={};m[0]=m[5]=m[10]=m[15]=1;}
  for(unsigned eye=0;eye<2;++eye){gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[eye]);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glClearColor(0,1,0,1);gpu->glClearDepthf(.7f);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glViewport(0,0,129,97);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDisable(GL_CULL_FACE);gpu->glDisable(GL_BLEND);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthMask(GL_TRUE);gpu->glDepthFunc(GL_LESS);
  unsigned sourceCalls=0,leftCalls=0,rightCalls=0;
  for(unsigned y=0;y<240;y+=6){room.setUniformValue("rowBounds",QVector4D(0,y,320,y+6));room.setUniformValue("ink",QVector4D((y/6+1)/40.f,0,1,1));
   DrawSharedBackdrop(room.programId(),[&]{GLint target=0;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&target);if(target==GLint(fbo[0]))++leftCalls;else if(target==GLint(fbo[1]))++rightCalls;else ++sourceCalls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,nullptr,true,y==0,true);
  }
  assert(sourceCalls==40&&leftCalls==40&&rightCalls==40);
  for(unsigned eye=0;eye<2;++eye){gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[eye]);gpu->glViewport(0,0,129,97);room.setUniformValue("rowBounds",QVector4D(256,256,384,384));room.setUniformValue("ink",QVector4D(0,1,0,1));gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);
   unsigned char center[4]{};gpu->glReadPixels(64,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,center);assert(center[0]==0&&center[1]==255&&center[2]==0);
   for(unsigned y=0;y<97;++y){unsigned char pixel[4]{};gpu->glReadPixels(4,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);const float rowCoordinate=(96.5f-y)*40/97;if(std::abs(rowCoordinate-std::round(rowCoordinate))<.00001f)continue;const unsigned row=unsigned(rowCoordinate);if(!(std::abs(int(pixel[0])-int(std::lround((row+1)*255.f/40)))<=1&&pixel[1]==0&&pixel[2]==255)){std::cerr<<"strip eye="<<eye<<" y="<<y<<" row="<<row<<" actual="<<int(pixel[0])<<","<<int(pixel[1])<<","<<int(pixel[2])<<"\n";return 2;}}
  }
  ::rmgxr::backdrop_screen::current={};assert(gpu->glGetError()==GL_NO_ERROR);
  std::cout<<"Full COPY strip image GPU PASS: 40 live source rows retained in both eyes, first-strip color reset only once, proxy colors replaced and later actor visible; source once per strip\n";
 }
 // Stale 512 register must not suppress an explicitly proved 320x240 display image.
 {
  SPVertex vertices[4]{};for(unsigned i=0;i<4;++i){vertices[i].x=(i&1)?320:0;vertices[i].y=(i&2)?240:0;vertices[i].w=1;}
  struct ImageParams{bool rmgxrScreenSpace=true,rmgxrScreenBackdrop=true;SPVertex*vertices=nullptr;unsigned verticesCount=4;void*elements=nullptr;}params;params.vertices=vertices;
  ::rmgxr::presented_bitmap::Target target{320,240,512,6545408,1612288,6545408,6699007,320,240,2,fbo[2],true,false,320,240,237};
  assert(::rmgxr::presented_bitmap::Prove(target,params,true,2,false,false));
  gDP.colorImage.width=512;gDP.colorImage.address=target.color;gDP.depthImageAddress=target.depth;VI.width=320;VI.height=240;gSharedLens.Reset();overlay::gSharedPhase.Reset();
  for(auto&m:gDirectProjection){m={};m[0]=m[5]=.8f;m[10]=m[15]=1;}
  p.bind();p.setUniformValue("tile",QVector2D(-1,1));p.setUniformValue("checkUV",0);p.setUniformValue("sampleU",.5f);p.setUniformValue("drawZ",0.f);gpu->glActiveTexture(GL_TEXTURE0);gpu->glBindTexture(GL_TEXTURE_2D,image);const unsigned char orange[4]={255,96,0,255};gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,orange);gpu->glBindVertexArray(vao);
  for(bool validBinding:{false,true}){
   for(unsigned eye=0;eye<2;++eye){gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[eye]);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glClearColor(0,0,1,1);gpu->glClearDepthf(.7f);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}
   gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glViewport(0,0,129,97);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDisable(GL_CULL_FACE);gpu->glDisable(GL_BLEND);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthMask(GL_TRUE);gpu->glDepthFunc(GL_LESS);
   unsigned source=0,left=0,right=0;auto imageDraw=[&]{GLint actual=0;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&actual);if(actual==GLint(fbo[0]))++left;else if(actual==GLint(fbo[1]))++right;else ++source;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);};
   const bool selected=::rmgxr::presented_bitmap::Bound(target.framebuffer,validBinding?fbo[2]:fbo[0]);
   if(!selected&&::rmgxr::two_d::SourceOnlyTarget(VI.width,gDP.colorImage.width,gDP.colorImage.address,gDP.depthImageAddress))imageDraw();
   else DrawSharedBackdrop(p.programId(),imageDraw,true,0,nullptr,true,true,true,true);
   assert(source==1&&left==unsigned(validBinding)&&right==unsigned(validBinding));
   for(unsigned eye=0;eye<2;++eye){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[eye]);unsigned char pixel[4]{};gpu->glReadPixels(64,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);if(validBinding)assert(pixel[0]==255&&pixel[1]==96&&pixel[2]==0);else assert(pixel[0]==0&&pixel[2]==255);float z;gpu->glReadPixels(64,48,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&z);assert(std::abs(z-.7f)<.0001f);}
  }
  assert(gpu->glGetError()==GL_NO_ERROR);std::cout<<"Presented GPU bitmap PASS: stale512/actual320 image reaches both eyes through actual bitmap projection, original source once, wrong FBO stays source-only and eye depth retained\n";
 }
 // Actual fractional gameplay image geometry, not an integer-height substitute.
 {
  for(bool dynamicScene:{false,true}){
  const unsigned imageWidth=dynamicScene?412:328,viHeight=dynamicScene?266:216,touched=dynamicScene?249:215;const float imageBottom=dynamicScene?268.427185f:215.414627f;
  QOpenGLShaderProgram photo;
  assert(photo.addShaderFromSourceCode(QOpenGLShader::Vertex,QString::fromStdString(rmgxr::DirectProjectionVertex("#version 330 core\nuniform vec4 bounds;void main(){vec2 uv=vec2(gl_VertexID&1,(gl_VertexID>>1)&1);gl_Position=vec4(mix(bounds.xy,bounds.zw,uv)/320.-1.,0,1);}"))));
  assert(photo.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nout vec4 color;void main(){color=vec4(0.25,0.5,0.75,1);}"));assert(photo.link()&&photo.bind());photo.setUniformValue("bounds",QVector4D(0,0,imageWidth,imageBottom));
  SPVertex vertices[4]{};for(unsigned i=0;i<4;++i){vertices[i].x=(i&1)?float(imageWidth):0;vertices[i].y=(i&2)?imageBottom:0;vertices[i].w=1;}
  struct P{bool rmgxrScreenSpace=true,rmgxrScreenBackdrop=true;SPVertex*vertices=nullptr;unsigned verticesCount=4;void*elements=nullptr;}params;params.vertices=vertices;
  const ::rmgxr::presented_bitmap::Target target{imageWidth,viHeight,512,7774208,1612288,7774208,7774208+imageWidth*touched*2-1,imageWidth,touched,2,fbo[2],true,false,imageWidth,480,viHeight-2};assert(::rmgxr::presented_bitmap::Prove(target,params,true,2,false,false));
  VI.width=imageWidth;VI.height=viHeight;gDP.colorImage.width=512;gDP.colorImage.address=target.color;gDP.depthImageAddress=target.depth;gSharedLens.Reset();
  for(auto&m:gDirectProjection){m={};m[0]=m[5]=.8f;m[10]=m[15]=1;}
  for(unsigned eye=0;eye<2;++eye){gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[eye]);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glClearColor(0,0,0,1);gpu->glClearDepthf(.7f);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glViewport(0,0,129,97);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDisable(GL_CULL_FACE);gpu->glDisable(GL_BLEND);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthMask(GL_TRUE);
  unsigned source=0,left=0,right=0;DrawSharedBackdrop(photo.programId(),[&]{GLint f=0;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);if(f==GLint(fbo[0]))++left;else if(f==GLint(fbo[1]))++right;else ++source;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,nullptr,true,true,true,true);
  assert(source==1&&left==1&&right==1);
  for(unsigned eye=0;eye<2;++eye){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[eye]);for(int y:{16,48,80}){unsigned char pixel[4]{};gpu->glReadPixels(64,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(std::abs(int(pixel[0])-64)<=1&&std::abs(int(pixel[1])-128)<=1&&std::abs(int(pixel[2])-191)<=1);}float depth;gpu->glReadPixels(64,48,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depth);assert(std::abs(depth-.7f)<.0001f);}
  assert(gpu->glGetError()==GL_NO_ERROR);std::cout<<"Dynamic gameplay bitmap GPU PASS: actual captured geometry with attachment-capacity proof, both-eye pixels and source once; depth retained\n";
  }
 }
 // Legacy Sprite2D whole image: source-pixel BGIMAGE without background tag.
 {
  VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=751664;gDP.depthImageAddress=1072;
  gDP.otherMode._u64=0x82c7f005041c8ULL;gSP.textureTile[0]=&gDP.tiles[0];gDP.tiles[0].textureMode=TEXTUREMODE_BGIMAGE;
  gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=320;gDP.scissor.lry=240;overlay::gSharedPhase.Reset();gSharedLens.Reset();
  SPVertex vertices[4]{};for(unsigned i=0;i<4;++i){vertices[i].x=(i&1)?322.5f:2.5f;vertices[i].y=(i&2)?240:0;vertices[i].w=1;vertices[i].modify=MODIFY_ALL;vertices[i].a=0;}
  struct P{bool rmgxrScreenSpace=true,rmgxrScreenBackdrop=false;SPVertex*vertices=nullptr;unsigned verticesCount=4;void*elements=nullptr;}params;params.vertices=vertices;
  assert(overlay::SharedImageBackground(params));
  const float stale[]={1.73760426f,-.0614453927f,-.280109853f,-.279998779f,0,2.40425372f,-.0905815735f,-.0905456543f,-.509052932f,-.209791079f,-.956098139f,-.955718994f,0,-1232.10522f,1292.84705f,1304.33203f};std::copy(stale,stale+16,&gSP.matrix.projection[0][0]);
  float control[2][16]{};for(auto&m:control){m[0]=m[5]=.8f;m[10]=m[15]=1;}rmgxr::backdrop_screen::Set(true,control);
  QOpenGLShaderProgram photo;assert(photo.addShaderFromSourceCode(QOpenGLShader::Vertex,QString::fromStdString(rmgxr::DirectProjectionVertex("#version 330 core\nvoid main(){vec2 uv=vec2(gl_VertexID&1,(gl_VertexID>>1)&1);gl_Position=vec4(mix(vec2(2.5,0),vec2(322.5,240),uv)/320.-1.,0,1);}"))));
  assert(photo.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nout vec4 color;void main(){color=vec4(.25,.5,.75,1);}"));assert(photo.link()&&photo.bind());
  for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glClearColor(0,0,0,1);gpu->glClearDepthf(.7f);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glViewport(0,0,129,97);gpu->glDisable(GL_CULL_FACE);gpu->glDisable(GL_BLEND);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthMask(GL_TRUE);
  unsigned source=0,left=0,right=0;DrawSharedBackdrop(photo.programId(),[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);if(f==GLint(fbo[0]))++left;else if(f==GLint(fbo[1]))++right;else ++source;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,nullptr,true,false);
  assert(source==1&&left==1&&right==1);
  for(unsigned eye=0;eye<2;++eye){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[eye]);for(int y:{16,48,80}){unsigned char pixel[4]{};gpu->glReadPixels(64,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(std::abs(int(pixel[0])-64)<=1&&std::abs(int(pixel[1])-128)<=1&&std::abs(int(pixel[2])-191)<=1);}float depth;gpu->glReadPixels(64,48,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depth);assert(std::abs(depth-.7f)<.0001f);}
  // Verify the production image renderer hands its final selected matrices to sky.
  overlay::gSharedPhase.Reset();overlay::gSharedPhase.solidGradient.complete=true;overlay::gSharedPhase.solidGradient.scope=overlay::DmaMenuScope();
  const float currentLens[]={2.80604553f,0,0,0,0,3.73204041f,0,0,0,0,-1.03173828f,-1,0,0,-130.031754f,0};std::copy(currentLens,currentLens+16,&gSP.matrix.projection[0][0]);
  rmgxr::hud_interleave::beforeBackdropPlanes=+[](const camera::Matrix&,const std::array<camera::Matrix,2>&planes){capturedBackdropPlanes=planes;++capturedPlaneCalls;overlay::gSharedPhase.solidGradient.drained=true;return true;};
  DrawSharedBackdrop(photo.programId(),[&]{gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,nullptr,true,false,true);
  assert(capturedPlaneCalls==1);for(unsigned e=0;e<2;++e)for(unsigned i=0;i<16;++i)assert(capturedBackdropPlanes[e][i]==rmgxr::backdrop_screen::current.clip[e][i]);
  rmgxr::hud_interleave::beforeBackdropPlanes=nullptr;std::cout<<"Backdrop producer plane GPU PASS: actual image renderer passes its final selected matrices to earlier sky once, matches image control matrices exactly\n";
  // Tilted source plane: one or more scissor corners cross behind the eye,
  // but its central portion remains visible. Source callback once, both eyes.
  for(unsigned axis=0;axis<3;++axis){
   overlay::gSharedPhase.Reset();float tilted[2][16]{};
   for(auto&m:tilted){m[0]=m[5]=.3f;m[10]=1;m[15]=.6f;if(axis==0)m[3]=1.2f;else if(axis==1)m[7]=1.2f;else m[3]=m[7]=.85f;}
   rmgxr::backdrop_screen::Set(true,tilted);
   for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glClearColor(0,0,0,1);gpu->glClearDepthf(.7f);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}
   photo.bind();gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glViewport(0,0,640,640);gpu->glEnable(GL_SCISSOR_TEST);gpu->glScissor(0,0,320,240);
   unsigned original=0,eyes=0;DrawSharedBackdrop(photo.programId(),[&]{GLint f=0;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);if(f==GLint(fbo[2]))++original;else ++eyes;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,nullptr,true,false,true);
   assert(original==1&&eyes==2);
   for(unsigned eye=0;eye<2;++eye){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[eye]);unsigned char pixel[4]{};gpu->glReadPixels(64,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(std::abs(int(pixel[2])-191)<=1);float depth;gpu->glReadPixels(64,48,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depth);assert(std::abs(depth-.7f)<.0001f);}
   GLint restored[4]{};gpu->glGetIntegerv(GL_SCISSOR_BOX,restored);assert(restored[0]==0&&restored[1]==0&&restored[2]==320&&restored[3]==240&&gpu->glIsEnabled(GL_SCISSOR_TEST));
  }
  std::cout<<"Tilted backdrop clipping GPU PASS: visible center survives near-eye corner crossing on yaw/pitch/combined planes, both eyes, source once, depth and source scissor restored\n";
  // Full BGIMAGE artwork with original8pixel symmetric source border.
  overlay::gSharedPhase.Reset();for(unsigned i=0;i<4;++i){vertices[i].x=(i&1)?320:0;vertices[i].y=(i&2)?240:0;}
  gDP.colorImage.address=1024;gDP.depthImageAddress=1048576;gDP.otherMode._u64=0x83c7f0f0a4001ULL;gDP.scissor.ulx=gDP.scissor.uly=8;gDP.scissor.lrx=312;gDP.scissor.lry=232;
  assert(overlay::SharedImageBackground(params));for(auto&m:control){std::fill(m,m+16,0);m[0]=m[5]=.8f;m[10]=m[15]=1;}rmgxr::backdrop_screen::Set(true,control);
  for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glClearColor(0,0,0,1);gpu->glClearDepthf(.7f);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}
  photo.bind();gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glViewport(0,0,640,640);gpu->glEnable(GL_SCISSOR_TEST);gpu->glScissor(8,8,304,224);unsigned insetSource=0,insetEyes=0;
  DrawSharedBackdrop(photo.programId(),[&]{GLint f=0;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);if(f==GLint(fbo[2]))++insetSource;else ++insetEyes;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,nullptr,true,false,true);
  assert(insetSource==1&&insetEyes==2);
  for(unsigned eye=0;eye<2;++eye){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[eye]);unsigned char center[4]{},border[4]{};gpu->glReadPixels(64,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,center);gpu->glReadPixels(1,1,1,1,GL_RGBA,GL_UNSIGNED_BYTE,border);assert(std::abs(int(center[0])-64)<=1&&std::abs(int(center[1])-128)<=1&&std::abs(int(center[2])-191)<=1&&border[0]==0&&border[1]==0&&border[2]==0);float depth;gpu->glReadPixels(64,48,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depth);assert(std::abs(depth-.7f)<.0001f);}
  std::cout<<"Inset BGIMAGE GPU PASS: full source bitmap with8pixel symmetric scissor admitted independent of stale camera, source once/both eyes, image colors/source border/depth retained\n";
  // Captured decoded COPY from a separate framebuffer stays on a native
  // background plane. Full image replacement clears old eye colors, not depth.
  overlay::gSharedPhase.Reset();gSP.geometryMode=0;gDP.otherMode._u64=0x202cff00000001ULL;
  gDP.scissor.ulx=0;gDP.scissor.uly=7;gDP.scissor.lrx=320;gDP.scissor.lry=239;
  gDP.tiles[0].textureMode=TEXTUREMODE_FRAMEBUFFER_BG;gDP.tiles[0].frameBufferAddress=2543984;
  for(unsigned i=0;i<4;++i){auto&v=vertices[i];v.x=i&1?320.f:0;v.y=i&2?239.f:7;v.s=i&1?320.f:0;v.t=i&2?232.f:0;v.z=0;v.w=1;v.modify=MODIFY_ALL;}
  assert(overlay::SampledCopyBackground(params)&&overlay::FullImageBackground(params)&&!overlay::ScreenBgImageUI(params));
  for(unsigned eye=0;eye<2;++eye){control[eye][12]=eye?.12f:-.12f;gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[eye]);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glClearColor(1,0,1,1);gpu->glClearDepthf(.7f);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}
  rmgxr::backdrop_screen::Set(true,control);photo.bind();gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glViewport(0,0,640,640);gpu->glEnable(GL_SCISSOR_TEST);gpu->glScissor(0,1,320,232);
  unsigned sampledSource=0,sampledEyes=0;
  DrawSharedBackdrop(photo.programId(),[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);if(f==GLint(fbo[2]))++sampledSource;else ++sampledEyes;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,nullptr,true,true);
  assert(sampledSource==1&&sampledEyes==2);
  std::array<std::vector<unsigned char>,2>sampledPixels;
  for(unsigned eye=0;eye<2;++eye){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[eye]);sampledPixels[eye].resize(kEyeWidth*kEyeHeight*4);gpu->glReadPixels(0,0,kEyeWidth,kEyeHeight,GL_RGBA,GL_UNSIGNED_BYTE,sampledPixels[eye].data());unsigned char center[4]{},border[4]{};gpu->glReadPixels(64,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,center);gpu->glReadPixels(1,1,1,1,GL_RGBA,GL_UNSIGNED_BYTE,border);assert(std::abs(int(center[2])-191)<=1&&border[0]==0&&border[1]==0&&border[2]==0);float depth;gpu->glReadPixels(64,48,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depth);assert(std::abs(depth-.7f)<.0001f);}
  assert(sampledPixels[0]!=sampledPixels[1]);
  // A later complete cached COPY can be an alpha-tested overlay. Pixels it
  // does not cover must keep the earlier complete background, not clear again.
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glViewport(0,0,640,640);unsigned overlayCalls=0;
  DrawSharedBackdrop(photo.programId(),[&]{++overlayCalls;},false,0,nullptr,true,true);
  assert(overlayCalls==3);
  for(unsigned eye=0;eye<2;++eye){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[eye]);std::vector<unsigned char>after(kEyeWidth*kEyeHeight*4);gpu->glReadPixels(0,0,kEyeWidth,kEyeHeight,GL_RGBA,GL_UNSIGNED_BYTE,after.data());assert(after==sampledPixels[eye]);}

  std::cout<<"Sampled COPY native background GPU PASS: separate controlled eye planes, old eye colors replaced, depth retained, source once/both eyes; no automatic HUD flattening\n";
  // Restore the ordinary BGIMAGE setup for the remaining depth regression.
  gDP.tiles[0].textureMode=TEXTUREMODE_BGIMAGE;gDP.scissor.ulx=gDP.scissor.uly=8;gDP.scissor.lrx=312;gDP.scissor.lry=232;for(auto&m:control)m[12]=0;rmgxr::backdrop_screen::Set(true,control);
  // A late depth-tested BGIMAGE must fill only behind already rendered world.
  overlay::gSharedPhase.World();for(unsigned i=0;i<4;++i){vertices[i].x=(i&1)?320:0;vertices[i].y=(i&2)?241.384903f:0;vertices[i].z=.999969482f;}
  gDP.otherMode._u64=0x83c7f0055307dULL;assert(overlay::LateDepthScreenImage(params)==2);
  for(unsigned writeDepth:{0U,1U}){gDP.otherMode.depthUpdate=writeDepth;
  for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glClearColor(0,0,0,1);gpu->glClearDepthf(1);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);gpu->glEnable(GL_SCISSOR_TEST);gpu->glScissor(56,40,16,16);gpu->glClearColor(1,0,0,1);gpu->glClearDepthf(.25f);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}
  photo.bind();gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glViewport(0,0,640,640);gpu->glScissor(8,8,304,224);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthFunc(GL_LESS);gpu->glDepthRangef(.1f,.9f);gpu->glDepthMask(GL_TRUE);
  unsigned lateSource=0,lateEyes=0;DrawSharedBackdrop(photo.programId(),[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);if(f==GLint(fbo[2]))++lateSource;else ++lateEyes;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,nullptr,true,false,true);
  assert(lateSource==1&&lateEyes==2);for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,f);unsigned char actor[4]{},sky[4]{};gpu->glReadPixels(64,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,actor);gpu->glReadPixels(90,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,sky);assert(actor[0]==255&&actor[1]==0&&actor[2]==0&&std::abs(int(sky[2])-191)<=1);float centerDepth=0,skyDepth=0;gpu->glReadPixels(64,48,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&centerDepth);gpu->glReadPixels(90,48,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&skyDepth);assert(std::abs(centerDepth-.25f)<.0001f&&std::abs(skyDepth-1)<.0001f);}
  GLfloat restoredRange[2]{};GLint restoredFunction=0;gpu->glGetFloatv(GL_DEPTH_RANGE,restoredRange);gpu->glGetIntegerv(GL_DEPTH_FUNC,&restoredFunction);assert(restoredFunction==GL_LESS&&std::abs(restoredRange[0]-.1f)<.0001f&&std::abs(restoredRange[1]-.9f)<.0001f&&gpu->glIsEnabled(GL_DEPTH_TEST));gpu->glDepthRangef(0,1);
  }
  std::cout<<"Late depth BGIMAGE GPU PASS: background with/without source depth writes fills both eyes behind preexisting red actor, actor depth and clear depth retained, source once, depth function/range restored\n";
  // Captured source screen overscan, retained geometry/UVs and original scissor.
  overlay::gSharedPhase.Reset();gDP.otherMode._u64=0x83c7f0f0a4001ULL;for(unsigned i=0;i<4;++i){vertices[i].x=(i&1)?328.008118f:-5;vertices[i].y=(i&2)?243.051636f:-1;vertices[i].z=0;}
  assert(overlay::SharedImageBackground(params));
  QOpenGLShaderProgram overscan;const auto overVertex=rmgxr::DirectProjectionVertex("#version 330 core\nout vec2 sourceUV;void main(){sourceUV=vec2(gl_VertexID&1,(gl_VertexID>>1)&1);gl_Position=vec4(mix(vec2(-5,-1),vec2(328.008118,243.051636),sourceUV)/320.-1.,0,1);}");
  assert(overscan.addShaderFromSourceCode(QOpenGLShader::Vertex,overVertex.c_str()));assert(overscan.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nin vec2 sourceUV;out vec4 color;void main(){color=vec4(sourceUV,0,1);}"));assert(overscan.link()&&overscan.bind());
  for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glClearColor(0,0,0,1);gpu->glClearDepthf(.7f);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glViewport(0,0,640,640);gpu->glEnable(GL_SCISSOR_TEST);gpu->glScissor(8,8,304,224);unsigned overscanSource=0,overscanEyes=0;
  DrawSharedBackdrop(overscan.programId(),[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);if(f==GLint(fbo[2]))++overscanSource;else ++overscanEyes;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,nullptr,true,false,true);
  assert(overscanSource==1&&overscanEyes==2);for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,f);unsigned char center[4]{},right[4]{},outside[4]{};gpu->glReadPixels(64,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,center);gpu->glReadPixels(90,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,right);gpu->glReadPixels(1,1,1,1,GL_RGBA,GL_UNSIGNED_BYTE,outside);assert(center[0]>=124&&center[0]<=129&&center[1]>=124&&center[1]<=129&&right[0]>=185&&right[0]<=191&&outside[0]==0&&outside[1]==0);float depth;gpu->glReadPixels(64,48,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depth);assert(std::abs(depth-.7f)<.0001f);}
  std::cout<<"Source overscan BGIMAGE GPU PASS: captured negative origin and333x244 rectangle admitted, original UV crop retained, source scissor clips edges, both eyes/source once/depth retained\n";
  assert(gpu->glGetError()==GL_NO_ERROR);std::cout<<"Sprite2D full image GPU PASS: captured offset/modified quad, stale perspective camera, original once/both eyes, source image plane and eye depth retained\n";
 }


 // Captured XYSCREEN startup tiles retain homogeneous W157/geometric Z94.
 {
  QOpenGLShaderProgram canvas;
  assert(canvas.addShaderFromSourceCode(QOpenGLShader::Vertex,QString::fromStdString(rmgxr::DirectProjectionVertex("#version 330 core\nuniform vec4 tile;void main(){vec2 q=vec2(gl_VertexID&1,(gl_VertexID>>1)&1);vec2 pixel=mix(tile.xy,tile.zw,q);gl_Position=vec4((pixel/320.-1.)*157.,94.254715,157.);}"))));
  assert(canvas.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nout vec4 color;void main(){color=vec4(.25,.5,.75,1);}"));assert(canvas.link()&&canvas.bind());
  const float lens[]{.977416992f,0,0,0,0,1.30322266f,0,0,0,0,-1.01004028f,-1,0,0,-64.3216095f,0};std::copy_n(lens,16,&gSP.matrix.projection[0][0]);
  VI.width=gDP.colorImage.width=320;VI.height=240;gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=320;gDP.scissor.lry=240;overlay::gSharedPhase={};gSharedLens.Reset();
  float controls[2][16]{};for(auto&m:controls){m[0]=m[5]=.8f;m[10]=m[15]=1;}controls[0][12]=-.04f;controls[1][12]=.04f;rmgxr::backdrop_screen::Set(true,controls);
  for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glClearColor(0,0,0,1);gpu->glClearDepthf(.7f);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}
  canvas.bind();gpu->glBindVertexArray(vao);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glViewport(0,0,640,640);gpu->glScissor(0,0,320,240);gpu->glEnable(GL_SCISSOR_TEST);gpu->glDisable(GL_CULL_FACE);gpu->glDisable(GL_BLEND);gpu->glDisable(GL_DEPTH_TEST);unsigned source=0,eyes=0;
  for(unsigned y=0;y<240;y+=32)for(unsigned x=0;x<320;x+=64){canvas.setUniformValue("tile",QVector4D(x,y,x+64,y+32));DrawSharedBackdrop(canvas.programId(),[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);if(f==GLint(fbo[2]))++source;else ++eyes;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,nullptr,true,false,true);}
  assert(source==40&&eyes==80);
  for(unsigned eye=0;eye<2;++eye){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[eye]);std::vector<unsigned char>pixels(kEyeWidth*kEyeHeight*4);gpu->glReadPixels(0,0,kEyeWidth,kEyeHeight,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());unsigned tested=0;for(unsigned y=0;y<kEyeHeight;++y)for(unsigned x=0;x<kEyeWidth;++x){float nx=2*(x+.5f)/kEyeWidth-1,ny=2*(y+.5f)/kEyeHeight-1;float px=(nx-controls[eye][12])/.8f;const auto at=(y*kEyeWidth+x)*4;if(std::abs(px)<.98f&&std::abs(ny)<.78f){assert(std::abs(int(pixels[at])-64)<=1&&std::abs(int(pixels[at+1])-128)<=1&&std::abs(int(pixels[at+2])-191)<=1);++tested;}else if(std::abs(px)>1.03f||std::abs(ny)>.83f)assert(pixels[at]==0&&pixels[at+1]==0&&pixels[at+2]==0);}assert(tested>5000);float z;gpu->glReadPixels(64,48,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&z);assert(std::abs(z-.7f)<.0001f);}
  std::cout<<"Modified XYSCREEN canvas GPU PASS:40 retained-W/Z tiles form bounded continuous image in distinct eye planes,40source/80eyes, margins and depth preserved\n";
 }
 return 0;
}
