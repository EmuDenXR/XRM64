#include <QGuiApplication>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLExtraFunctions>
#include <QOpenGLShaderProgram>
#include <cassert>
#include <vector>
#include <iostream>
#include "RMGXRScreenAttachments.h"
#include "RMGXRDirectProjectionShader.h"
#include "fixtures/room_light.h"
#include "fixtures/directional_intensity.h"
#include "RMGXREnvironmentMesh.h"
namespace screen_attachment=rmgxr::screen_attachment;
QOpenGLExtraFunctions*gpu=nullptr;GLuint gLiveRasterVao=0,gLiveRasterVbo=0;const screen_attachment::LightQuad*gRoomLightQuad=nullptr;
#define glGetIntegerv gpu->glGetIntegerv
#define glGetBooleanv gpu->glGetBooleanv
#define glIsEnabled gpu->glIsEnabled
#define glGenVertexArrays gpu->glGenVertexArrays
#define glGenBuffers gpu->glGenBuffers
#define glBindVertexArray gpu->glBindVertexArray
#define glBindBuffer gpu->glBindBuffer
#define glBufferData gpu->glBufferData
#define glEnableVertexAttribArray gpu->glEnableVertexAttribArray
#define glVertexAttribPointer gpu->glVertexAttribPointer
#define glDrawArrays gpu->glDrawArrays
#define glEnable gpu->glEnable
#define glDisable gpu->glDisable
#define glDepthMask gpu->glDepthMask
#define glDepthFunc gpu->glDepthFunc
#include "NativeRoomLightDraw.inl"
#include "NativeScreenAttachmentDepth.inl"
#undef glGetIntegerv
#undef glGetBooleanv
#undef glIsEnabled
#undef glGenVertexArrays
#undef glGenBuffers
#undef glBindVertexArray
#undef glBindBuffer
#undef glBufferData
#undef glEnableVertexAttribArray
#undef glVertexAttribPointer
#undef glDrawArrays
#undef glEnable
#undef glDisable
#undef glDepthMask
#undef glDepthFunc
int main(int argc,char**argv){QGuiApplication app(argc,argv);QSurfaceFormat fmt;fmt.setVersion(3,3);fmt.setProfile(QSurfaceFormat::CoreProfile);QOffscreenSurface surface;surface.setFormat(fmt);surface.create();QOpenGLContext context;context.setFormat(fmt);assert(context.create()&&context.makeCurrent(&surface));gpu=context.extraFunctions();gpu->initializeOpenGLFunctions();
 QOpenGLShaderProgram p;assert(p.addShaderFromSourceCode(QOpenGLShader::Vertex,"#version 330 core\nlayout(location=5)in vec4 aRectPosition;layout(location=6)in vec2 aTexCoord;out vec2 uv;void main(){uv=aTexCoord/64.;gl_Position=vec4((aRectPosition.x-160.)/160.,(110.-aRectPosition.y)/110.,0,1);}"));assert(p.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nin vec2 uv;out vec4 c;void main(){float a=pow(max(0.,1.-max(abs(uv.x),abs(uv.y))),3.);c=vec4(1,1,1,a);}"));assert(p.link()&&p.bind());
 GLuint f,t,d,vao,vbo;gpu->glGenFramebuffers(1,&f);gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glGenTextures(1,&t);gpu->glBindTexture(GL_TEXTURE_2D,t);gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,320,220,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);gpu->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,t,0);gpu->glGenRenderbuffers(1,&d);gpu->glBindRenderbuffer(GL_RENDERBUFFER,d);gpu->glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,320,220);gpu->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,d);assert(gpu->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
 gpu->glGenVertexArrays(1,&vao);gpu->glBindVertexArray(vao);gpu->glGenBuffers(1,&vbo);gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glViewport(0,0,320,220);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthFunc(GL_LESS);gpu->glDepthMask(GL_TRUE);gpu->glClearColor(.1f,.2f,.3f,1);gpu->glClearDepthf(.1f);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);gpu->glEnable(GL_BLEND);gpu->glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
 struct Params{const room_light_fixture::Vertex*vertices;unsigned verticesCount=4;};screen_attachment::LightQuad complete;assert(screen_attachment::CompleteLightMask(Params{room_light_fixture::lights[3]},complete));gRoomLightQuad=&complete;
 {ScreenAttachmentDepth state(true,true);assert(!gpu->glIsEnabled(GL_DEPTH_TEST));assert(DrawRoomLightMask());}
 GLint actual;gpu->glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&actual);assert(GLuint(actual)==vao);gpu->glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&actual);assert(GLuint(actual)==vbo);assert(gpu->glIsEnabled(GL_DEPTH_TEST));gpu->glGetIntegerv(GL_DEPTH_FUNC,&actual);assert(actual==GL_LESS);GLboolean mask;gpu->glGetBooleanv(GL_DEPTH_WRITEMASK,&mask);assert(mask);
 std::vector<unsigned char>image(320*220*4);gpu->glReadPixels(0,0,320,220,GL_RGBA,GL_UNSIGNED_BYTE,image.data());unsigned lit=0;for(unsigned i=0;i<image.size();i+=4)if(image[i]>35)++lit;assert(lit>100);float depth;gpu->glReadPixels(160,110,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depth);assert(std::abs(depth-.1f)<.00001f);
 // No finite geometry depth clips a rectangular hole into the optical mask.
 // Null/failed admission draws nothing and leaves caller state intact.
 gRoomLightQuad=nullptr;assert(!DrawRoomLightMask());assert(gpu->glGetError()==GL_NO_ERROR);
 std::cout<<"Room light completion GPU PASS:actual production rectangle ABI and private VBO, full symmetric UV mask, visible despite nearer depth, no depth writes, VAO/VBO/depth state restored\n";
 { // Actual large, vertically reversed UV mask; original texture is modelled
   // by a radial intensity field, while geometry/camera are capture-exact.
  _putenv_s("RMG_XR_DIRECT_EYES","1");QOpenGLShaderProgram halo;auto vertex=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=5)in vec4 aRectPosition;layout(location=6)in vec2 aTexCoord;out vec2 uv;void main(){uv=aTexCoord/64.;gl_Position=aRectPosition;}");assert(halo.addShaderFromSourceCode(QOpenGLShader::Vertex,vertex.c_str()));assert(halo.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nin vec2 uv;out vec4 c;void main(){float a=.498039246*pow(max(0.,1.-max(abs(uv.x),abs(uv.y))),3.);c=vec4(1,1,.756862819,a);}"));assert(halo.link()&&halo.bind());
  const auto&r=directional_intensity_fixture::rows[0];struct P{const directional_intensity_fixture::Vertex*vertices;unsigned verticesCount;}params{r.vertices,4};screen_attachment::LightQuad full;assert(screen_attachment::CompleteLightMask(params,full));gRoomLightQuad=&full;
  using Matrix=rmgxr::camera::Matrix;Matrix inverse,plane;assert(rmgxr::camera::InverseCameraProjection(r.p,inverse,true));assert(rmgxr::screen_geometry::RasterPlaneAtDepth(r.scale,r.centre,1,plane));Matrix eye{};eye[0]=1.2f;eye[5]=1.5f;eye[10]=-1.0002f;eye[11]=-1;eye[14]=-.2f;
  auto render=[&](const Matrix&e){Matrix rays;assert(rmgxr::environment_mesh::RotationOnly(inverse,e,rays));auto clip=rmgxr::camera::Multiply(rays,plane);gpu->glUniform1i(halo.uniformLocation("uRMGXRDirectProjectionEnabled"),1);gpu->glUniform1i(halo.uniformLocation("uRMGXRNativeCameraEnabled"),1);gpu->glUniform4fv(halo.uniformLocation("uRMGXRNativeClipFromGameClip"),4,clip.data());gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glClearColor(0,0,0,0);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);{ScreenAttachmentDepth state(true,true);assert(DrawRoomLightMask());}std::vector<unsigned char>out(320*220*4);gpu->glReadPixels(0,0,320,220,GL_RGBA,GL_UNSIGNED_BYTE,out.data());return out;};
  const auto reference=render(eye);unsigned visible=0;for(unsigned i=0;i<reference.size();i+=4)visible+=reference[i]>0;assert(visible>100);
  for(float shift:{-.3f,.3f}){auto moved=eye;moved[12]=shift;moved[13]=shift*.3f;moved[14]+=shift*.1f;assert(render(moved)==reference);}
  Matrix yaw{};yaw[0]=yaw[10]=std::cos(.2f);yaw[2]=-std::sin(.2f);yaw[8]=std::sin(.2f);yaw[5]=yaw[15]=1;assert(render(rmgxr::camera::Multiply(eye,yaw))!=reference);gRoomLightQuad=nullptr;
  assert(gpu->glGetError()==GL_NO_ERROR);std::cout<<"Directional intensity GPU PASS: captured signed-UV geometry/camera with procedural I field, complete source-centred glow visible beyond HUD rectangle; head translations invariant, yaw changes rays, depth/state restored\n";
 }

}
