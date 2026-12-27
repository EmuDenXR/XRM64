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
#define glDepthRangef gpu->glDepthRangef
#define glDepthFunc gpu->glDepthFunc
namespace inspector=rmgxr::inspector;
#include "RMGXRStereoWindow.h"
#include "NativeSharedBackdrop.inl"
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

struct CloudVertex{float x,y,z=0,w=1;unsigned modify=0;};
struct CloudCombiner{bool usesTexture()const{return true;}};
struct CloudParams{CloudVertex*vertices;unsigned verticesCount=6;void*elements=nullptr;unsigned elementsCount=0,elementsType=0;CloudCombiner*combiner;};
int main(int argc,char**argv){
 QGuiApplication app(argc,argv);QSurfaceFormat format;format.setVersion(3,3);format.setProfile(QSurfaceFormat::CoreProfile);QOffscreenSurface surface;surface.setFormat(format);surface.create();QOpenGLContext context;context.setFormat(format);assert(context.create()&&context.makeCurrent(&surface));gpu=context.extraFunctions();gpu->initializeOpenGLFunctions();
 _putenv_s("RMG_XR_DIRECT_EYES","1");_putenv_s("RMG_XR_SHARED_2D","1");_putenv_s("RMG_XR_LEGACY_2D","0");_putenv_s("RMG_XR_EXPERIMENTAL_CLOUD_OVERSCAN","1");_putenv_s("RMG_XR_EXPERIMENTAL_STABLE_CLOUDS","0");
 VI.width=320;VI.height=240;gSP.texture.on=1;gDP.colorImage.width=320;gDP.colorImage.address=1;gDP.depthImageAddress=2;gDP.scissor.lrx=320;gDP.scissor.lry=240;gSP.geometryMode=8397316;gDP.otherMode._u64=0x882cff00504240ULL;
 camera::Matrix lens{},inverse{};lens[0]=2;lens[5]=2.7;lens[10]=-1.02;lens[11]=-1;lens[14]=-2.02;assert(camera::InversePerspective(lens.data(),inverse));gSharedLens.Observe(0,inverse);
 auto*p=&gSP.matrix.projection[0][0];p[0]=.00624084473f;p[5]=-.00833129883f;p[10]=-1;p[12]=-1;p[13]=1;p[15]=1;
 QOpenGLShaderProgram program;const auto vs=rmgxr::DirectProjectionVertex("#version 330 core\nuniform vec4 sprite;out vec2 uv;void main(){uv=vec2(gl_VertexID&1,(gl_VertexID>>1)&1);gl_Position=vec4(mix(sprite.xy,sprite.zw,uv),0,1);}");assert(program.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));assert(program.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nin vec2 uv;out vec4 c;void main(){c=vec4(uv,1,1);}"));assert(program.link()&&program.bind());GLuint vao;gpu->glGenVertexArrays(1,&vao);gpu->glBindVertexArray(vao);
 const auto target=[&]{GLuint f,t,d;gpu->glGenFramebuffers(1,&f);gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glGenTextures(1,&t);gpu->glBindTexture(GL_TEXTURE_2D,t);gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,kEyeWidth,kEyeHeight,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);gpu->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,t,0);gpu->glGenRenderbuffers(1,&d);gpu->glBindRenderbuffer(GL_RENDERBUFFER,d);gpu->glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,kEyeWidth,kEyeHeight);gpu->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,d);assert(gpu->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);return f;};
 const GLuint source=target();for(auto&f:gEyeFramebuffers[0])f=target();clearPending=false;
 const auto clear=[&](GLuint f,float depth){gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glDisable(GL_SCISSOR_TEST);gpu->glColorMask(1,1,1,1);gpu->glDepthMask(GL_TRUE);gpu->glClearColor(0,0,0,1);gpu->glClearDepthf(depth);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);};
 const auto read=[&](GLuint f){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,f);std::vector<unsigned char>v(kEyeWidth*kEyeHeight*4);gpu->glReadPixels(0,0,kEyeWidth,kEyeHeight,GL_RGBA,GL_UNSIGNED_BYTE,v.data());return v;};
 camera::Matrix runtime=lens;runtime[0]=runtime[5]=1.1;
 const auto render=[&](float shift,float yaw,bool noRepeat=false){
  _putenv_s("RMG_XR_EXPERIMENTAL_CLOUD_NO_REPEAT",noRepeat?"1":"0");
  overlay::gSharedPhase.Reset();overlay::gSharedPhase.sky=true;CloudVertex vertices[]={{.85f+shift,.9f},{1.15f+shift,.9f},{.85f+shift,1.2f},{1.15f+shift,.9f},{1.15f+shift,1.2f},{.85f+shift,1.2f}};CloudCombiner combiner;CloudParams params{vertices,6,nullptr,0,0,&combiner};assert(overlay::KeepSkyTriangle(vertices[0],vertices[1],vertices[2],true));if(shift>1)for(const auto&v:vertices)assert(v.x>v.w);const auto band=overlay::SkySprite(params,true);assert(band.cloud&&band.sprite[3]>1.19f);
  camera::Matrix view{};view[0]=view[10]=std::cos(yaw);view[2]=-std::sin(yaw);view[8]=std::sin(yaw);view[5]=view[15]=1;
  for(unsigned eye=0;eye<2;++eye){gNativeClipFromGameView[eye]=camera::Multiply(runtime,view);gNativeClipFromGameView[eye][12]=eye?100:-100;gNativeClipFromGameView[eye][13]=50;clear(gEyeFramebuffers[0][eye],.35f);}
  program.bind();program.setUniformValue("sprite",QVector4D(.85f+shift,.9f,1.15f+shift,1.2f));clear(source,.7f);gpu->glBindFramebuffer(GL_FRAMEBUFFER,source);gpu->glViewport(0,0,65,49);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthFunc(GL_LESS);gpu->glDisable(GL_BLEND);gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);const auto desktop=read(source);
  clear(source,.7f);gpu->glBindFramebuffer(GL_FRAMEBUFFER,source);gpu->glViewport(0,0,65,49);gpu->glScissor(0,0,65,49);gpu->glEnable(GL_SCISSOR_TEST);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthMask(GL_TRUE);unsigned eyes=0,sources=0;
  DrawSharedBackdrop(program.programId(),[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);if(GLuint(f)==source)++sources;else ++eyes;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},true,0,&band);
  assert(eyes==(noRepeat?2U:14U)&&sources==1);assert(gpu->glIsEnabled(GL_SCISSOR_TEST)&&gpu->glIsEnabled(GL_DEPTH_TEST));GLboolean mask;gpu->glGetBooleanv(GL_DEPTH_WRITEMASK,&mask);assert(mask);assert(read(source)==desktop);
  const auto left=read(gEyeFramebuffers[0][0]),right=read(gEyeFramebuffers[0][1]);assert(left==right);float depth;gpu->glReadPixels(64,48,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depth);assert(std::abs(depth-.35)<.0001);
  unsigned lit=0,maxGreen=0,minGreen=255;for(unsigned i=0;i<left.size();i+=4)if(left[i+2]>200){++lit;maxGreen=std::max(maxGreen,unsigned(left[i+1]));minGreen=std::min(minGreen,unsigned(left[i+1]));}assert(lit>5&&maxGreen>220&&minGreen<50);return left;
 };
 const auto compare=[&](const auto&a,const auto&b){unsigned maximum=0,changed=0;for(unsigned i=0;i<a.size();++i){const unsigned d=unsigned(std::abs(int(a[i])-int(b[i])));maximum=std::max(maximum,d);changed+=d>2;}std::cout<<"wrap max="<<maximum<<" bad="<<changed<<std::endl;assert(maximum<=2);};
 for(float yaw:{.45f,1.35f,2.25f,-.45f}){const auto base=render(0,yaw);compare(render(2,yaw),base);compare(render(-2,yaw),base);}
 const auto repeated=render(0,.45f),sourceOnly=render(0,.45f,true);assert(repeated!=sourceOnly);render(2,.45f,true);_putenv_s("RMG_XR_EXPERIMENTAL_CLOUD_NO_REPEAT","0");
 assert(gpu->glGetError()==GL_NO_ERROR);std::cout<<"Cloud overscan GPU PASS: 12 live views/wraps with wholly-offscreen admission, full top-crossing texture, seven copies/eye, source once, source/color/depth/GL state, no retained image\n";
}
