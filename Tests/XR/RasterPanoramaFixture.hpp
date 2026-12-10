#pragma once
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
#define glScissor gpu->glScissor
#define glViewport gpu->glViewport
#include "NativeSkyState.inl"
#include "RMGXRRasterPanorama.h"
namespace raster_panorama=rmgxr::raster_panorama;namespace inspector=rmgxr::inspector;namespace uniform_locations=rmgxr::uniform_locations;
backdrop::LensCache gSharedLens{};uint64_t SharedRomKey(){return 0;}
GLint UniformLocation(unsigned p,uniform_locations::Slot s){return uniform_locations::Local().Get(p,s,[](unsigned id,const char* n){return glGetUniformLocation(id,n);});}
#define glGenBuffers gpu->glGenBuffers
#define glDeleteBuffers gpu->glDeleteBuffers
#define glBufferData gpu->glBufferData
#define glEnableVertexAttribArray gpu->glEnableVertexAttribArray
#define glVertexAttribPointer gpu->glVertexAttribPointer
#define glGetFloatv gpu->glGetFloatv
#define glClearColor gpu->glClearColor
#define glClear gpu->glClear
#define glGenFramebuffers gpu->glGenFramebuffers
#define glDeleteFramebuffers gpu->glDeleteFramebuffers
#define glFramebufferTexture2D gpu->glFramebufferTexture2D
#define glCheckFramebufferStatus gpu->glCheckFramebufferStatus
#define glBlendFuncSeparate gpu->glBlendFuncSeparate
#include "fixtures/uniform_write_bridge.h"
void ResetStereoPass(GLint p){SetIntegerUniform(p,uniform_locations::Slot::DirectProjectionEnabled,0);}
#include "NativeRasterPanorama.inl"
#include "RMGXRFlatRepeat.h"
#include "RMGXRBackdropScreen.h"
#include "NativeFlatRepeat.inl"
#ifdef RMGXR_TEST_VISITED
#define glEnablei gpu->glEnablei
#define glDisablei gpu->glDisablei
#include "NativeVisitedBoardGpu.inl"
#undef glEnablei
#undef glDisablei
#endif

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
#undef glScissor
#undef glViewport
#undef glGenBuffers
#undef glDeleteBuffers
#undef glBufferData
#undef glEnableVertexAttribArray
#undef glVertexAttribPointer
#undef glGetFloatv
#undef glClearColor
#undef glClear
#undef glGenFramebuffers
#undef glDeleteFramebuffers
#undef glFramebufferTexture2D
#undef glCheckFramebufferStatus
#undef glBlendFuncSeparate
