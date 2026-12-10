#include <QGuiApplication>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLExtraFunctions>
#include <cassert>
#include <iostream>
#include <vector>
#include "RMGXRNativeCameraMath.h"
#include "RMGXRPrimitiveClipDepth.h"
#include "CachedColorDepthGpu.hpp"
#include "CachedStereoSnapshot.hpp"
#include "CachedStereoPolicy.h"

namespace rmgxr::cached_color_depth {
struct TestApi {
 QOpenGLExtraFunctions*g;
 template<class...A>auto ActiveTexture(A...a){return g->glActiveTexture(a...);}
 template<class...A>auto AttachShader(A...a){return g->glAttachShader(a...);}
 template<class...A>auto BindFramebuffer(A...a){return g->glBindFramebuffer(a...);}
 template<class...A>auto BindTexture(A...a){return g->glBindTexture(a...);}
 template<class...A>auto BindVertexArray(A...a){return g->glBindVertexArray(a...);}
 template<class...A>auto CompileShader(A...a){return g->glCompileShader(a...);}
 template<class...A>auto CreateProgram(A...a){return g->glCreateProgram(a...);}
 template<class...A>auto CreateShader(A...a){return g->glCreateShader(a...);}
 template<class...A>auto DeleteProgram(A...a){return g->glDeleteProgram(a...);}
 template<class...A>auto DeleteShader(A...a){return g->glDeleteShader(a...);}
 template<class...A>auto DeleteVertexArrays(A...a){return g->glDeleteVertexArrays(a...);}
 template<class...A>auto DepthFunc(A...a){return g->glDepthFunc(a...);}
 template<class...A>auto DepthMask(A...a){return g->glDepthMask(a...);}
 template<class...A>auto DepthRangef(A...a){return g->glDepthRangef(a...);}
 template<class...A>auto Disable(A...a){return g->glDisable(a...);}
 template<class...A>auto DrawArrays(A...a){return g->glDrawArrays(a...);}
 template<class...A>auto Enable(A...a){return g->glEnable(a...);}
 template<class...A>auto GenVertexArrays(A...a){return g->glGenVertexArrays(a...);}
 template<class...A>auto GetBooleanv(A...a){return g->glGetBooleanv(a...);}
 template<class...A>auto GetFloatv(A...a){return g->glGetFloatv(a...);}
 template<class...A>auto GetIntegerv(A...a){return g->glGetIntegerv(a...);}
 template<class...A>auto GetProgramiv(A...a){return g->glGetProgramiv(a...);}
 template<class...A>auto GetShaderiv(A...a){return g->glGetShaderiv(a...);}
 template<class...A>auto GetUniformLocation(A...a){return g->glGetUniformLocation(a...);}
 template<class...A>auto IsEnabled(A...a){return g->glIsEnabled(a...);}
 template<class...A>auto LinkProgram(A...a){return g->glLinkProgram(a...);}
 template<class...A>auto ShaderSource(A...a){return g->glShaderSource(a...);}
 template<class...A>auto Uniform1i(A...a){return g->glUniform1i(a...);}
 template<class...A>auto Uniform2i(A...a){return g->glUniform2i(a...);}
 template<class...A>auto Uniform4fv(A...a){return g->glUniform4fv(a...);}
 template<class...A>auto UseProgram(A...a){return g->glUseProgram(a...);}
 template<class...A>auto Viewport(A...a){return g->glViewport(a...);}
 template<class...A>auto BindBuffer(A...a){return g->glBindBuffer(a...);}
 template<class...A>auto GenTextures(A...a){return g->glGenTextures(a...);}
 template<class...A>auto GenFramebuffers(A...a){return g->glGenFramebuffers(a...);}
 template<class...A>auto DeleteTextures(A...a){return g->glDeleteTextures(a...);}
 template<class...A>auto DeleteFramebuffers(A...a){return g->glDeleteFramebuffers(a...);}
 template<class...A>auto TexImage2D(A...a){return g->glTexImage2D(a...);}
 template<class...A>auto TexParameteri(A...a){return g->glTexParameteri(a...);}
 template<class...A>auto FramebufferTexture2D(A...a){return g->glFramebufferTexture2D(a...);}
 template<class...A>auto CheckFramebufferStatus(A...a){return g->glCheckFramebufferStatus(a...);}
 template<class...A>auto BlitFramebuffer(A...a){return g->glBlitFramebuffer(a...);}
 template<class...A>auto GetFramebufferAttachmentParameteriv(A...a){return g->glGetFramebufferAttachmentParameteriv(a...);}
};
}

int main(int argc,char**argv){
 QGuiApplication app(argc,argv);QSurfaceFormat format;format.setVersion(3,3);format.setProfile(QSurfaceFormat::CoreProfile);QOffscreenSurface surface;surface.setFormat(format);surface.create();QOpenGLContext context;context.setFormat(format);assert(context.create()&&context.makeCurrent(&surface));auto*g=context.extraFunctions();g->initializeOpenGLFunctions();rmgxr::cached_color_depth::TestApi api{g};rmgxr::cached_color_depth::Gpu<rmgxr::cached_color_depth::TestApi>pass;
 constexpr unsigned size=128;GLuint textures[6],vao;std::array<GLuint,2>fbos;g->glGenTextures(6,textures);g->glGenFramebuffers(2,fbos.data());g->glGenVertexArrays(1,&vao);g->glBindVertexArray(vao);
 std::vector<unsigned char>color(size*size*4,0);std::vector<float>depth(size*size);
 const float a=101.f/99,b=-200.f/99;
 for(unsigned y=0;y<size;++y)for(unsigned x=0;x<size;++x){const auto i=y*size+x;depth[i]=((a+b/(x<size/2?2.f:8.f))*.5f+.5f);color[i*4+(x<size/2?0:1)]=255;color[i*4+3]=255;
  if(y<size/4){color[i*4]=color[i*4+1]=0;color[i*4+2]=255;}
  if(y>=size*3/4){color[i*4]=color[i*4+1]=255;color[i*4+2]=0;}}
 for(unsigned i=0;i<6;++i){g->glBindTexture(GL_TEXTURE_2D,textures[i]);g->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);g->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);g->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);g->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);if(i==1||i>=4)g->glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT32F,size,size,0,GL_DEPTH_COMPONENT,GL_FLOAT,i==1?depth.data():nullptr);else g->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,size,size,0,GL_RGBA,GL_UNSIGNED_BYTE,i==0?color.data():nullptr);}
 for(unsigned eye=0;eye<2;++eye){g->glBindFramebuffer(GL_FRAMEBUFFER,fbos[eye]);g->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,textures[2+eye],0);g->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,textures[4+eye],0);assert(g->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);}
 rmgxr::camera::Matrix projection{};projection[0]=projection[5]=1;projection[10]=-a;projection[11]=-1;projection[14]=b;rmgxr::camera::Matrix inverse{};assert(rmgxr::camera::InversePerspective(projection.data(),inverse));
 auto read=[&](unsigned eye){g->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbos[eye]);std::vector<unsigned char>image(size*size*4);g->glReadPixels(0,0,size,size,GL_RGBA,GL_UNSIGNED_BYTE,image.data());return image;};
 auto edge=[&](const std::vector<unsigned char>&image){for(unsigned x=0;x<size;++x){const auto i=(size/2*size+x)*4;if(image[i+1]>200)return int(x);}return -1;};
 const float scale[3]={160,120,.499023438f},translate[3]={160,120,.499023438f};
 const auto mapping=rmgxr::cached_color_depth::SourceViewportMapping(320,240,scale,translate);
 assert((mapping==std::array<float,4>{2,-2,-1,1}));
 std::array<rmgxr::camera::Matrix,2>matrices;std::array<int,2>edges{};
 for(unsigned eye=0;eye<2;++eye){auto view=rmgxr::camera::Matrix{};view[0]=view[5]=view[10]=view[15]=1;view[12]=eye?.12f:-.12f;matrices[eye]=rmgxr::camera::Multiply(rmgxr::camera::Multiply(projection,view),inverse);g->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbos[eye]);g->glDisable(GL_SCISSOR_TEST);g->glDepthMask(GL_TRUE);g->glClearColor(0,0,0,0);g->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}
 // Nondefault source GL state must survive, including both texture units.
 g->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbos[1]);g->glViewport(7,9,83,77);g->glDepthFunc(GL_ALWAYS);g->glDepthMask(GL_FALSE);g->glDepthRangef(.1f,.9f);g->glEnable(GL_SCISSOR_TEST);g->glScissor(1,2,3,4);g->glEnable(GL_CULL_FACE);g->glEnable(GL_BLEND);g->glActiveTexture(GL_TEXTURE0);g->glBindTexture(GL_TEXTURE_2D,textures[3]);g->glActiveTexture(GL_TEXTURE1);g->glBindTexture(GL_TEXTURE_2D,textures[2]);
 // Reproduce1.12I's wrong positive-Y assumption: bottom marker appears on top.
 assert(pass.Draw(&api,textures[0],textures[1],fbos,size,size,matrices,{0,0,1,1},{2,2,-1,-1},{.5f,.5f,a,b},false));
 {const auto inverted=read(0);const auto top=((size-10)*size+size/4)*4;assert(inverted[top]>240&&inverted[top+1]>240&&inverted[top+2]<5);}
 assert(pass.Draw(&api,textures[0],textures[1],fbos,size,size,matrices,{0,0,1,1},mapping,{.5f,.5f,a,b},false));
 GLint v[4];g->glGetIntegerv(GL_VIEWPORT,v);assert(v[0]==7&&v[1]==9&&v[2]==83&&v[3]==77);g->glGetIntegerv(GL_DEPTH_FUNC,v);assert(v[0]==GL_ALWAYS);GLboolean mask;g->glGetBooleanv(GL_DEPTH_WRITEMASK,&mask);assert(!mask&&g->glIsEnabled(GL_SCISSOR_TEST)&&g->glIsEnabled(GL_CULL_FACE)&&g->glIsEnabled(GL_BLEND));g->glGetIntegerv(GL_ACTIVE_TEXTURE,v);assert(v[0]==GL_TEXTURE1);g->glGetIntegerv(GL_TEXTURE_BINDING_2D,v);assert(v[0]==int(textures[2]));g->glActiveTexture(GL_TEXTURE0);g->glGetIntegerv(GL_TEXTURE_BINDING_2D,v);assert(v[0]==int(textures[3]));
 for(unsigned eye=0;eye<2;++eye){auto image=read(eye);edges[eye]=edge(image);assert(edges[eye]>=0);g->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbos[eye]);float z;g->glReadPixels(20,size/2,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&z);assert(std::abs(z-(a+b/2)*.5f-.5f)<.01);g->glReadPixels(100,size/2,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&z);assert(std::abs(z-(a+b/8)*.5f-.5f)<.01);}
 assert(edges[0]!=edges[1]);
 // Source top marker is blue, source bottom marker yellow: distinguish FBO Y
 // from ordinary GL image coordinates. Both eyes must match native scene up.
 for(unsigned eye=0;eye<2;++eye){const auto image=read(eye);const auto top=((size-10)*size+size/4)*4,bottom=(10*size+size/4)*4;assert(image[top+2]>240&&image[top]<5);assert(image[bottom]>240&&image[bottom+1]>240&&image[bottom+2]<5);}
 // Keep independently rendered native-eye images before their source FBOs change.
 rmgxr::cached_color_depth::Snapshot<rmgxr::cached_color_depth::TestApi>snapshot;
 const auto oldEdges=edges;assert(snapshot.Capture(&api,fbos,size,size));assert(snapshot.valid);
 std::array<rmgxr::camera::Matrix,2>reprojection;
 for(unsigned eye=0;eye<2;++eye){rmgxr::camera::Matrix inverseOld{};assert(rmgxr::cached_color_depth::Inverse(matrices[eye],inverseOld));auto newView=rmgxr::camera::Matrix{};newView[0]=newView[5]=newView[10]=newView[15]=1;newView[12]=(eye?.12f:-.12f)+.5f;const auto current=rmgxr::camera::Multiply(rmgxr::camera::Multiply(projection,newView),inverse);reprojection[eye]=rmgxr::camera::Multiply(current,inverseOld);g->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbos[eye]);g->glDisable(GL_SCISSOR_TEST);g->glDepthMask(GL_TRUE);g->glClearColor(0,0,0,0);g->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}
 assert(pass.DrawStereo(&api,snapshot.color,snapshot.depth,fbos,size,size,reprojection,{0,0,1,1},{2,2,-1,-1},{std::array<float,4>{.5f,.5f,a,b},std::array<float,4>{.5f,.5f,a,b}},false,true));
 for(unsigned eye=0;eye<2;++eye){const auto image=read(eye);assert(edge(image)>oldEdges[eye]+1);const auto top=((size-10)*size+size/3)*4;assert(image[top+2]>240&&image[top]<5);}
 snapshot.Destroy(&api);assert(!snapshot.valid&&g->glIsTexture(textures[0])&&g->glIsTexture(textures[1]));
 // Actual host depth-stencil storage and encoded eye-color round trip.
 {std::array<GLuint,2>sourceFbos;GLuint sourceTextures[4];g->glGenFramebuffers(2,sourceFbos.data());g->glGenTextures(4,sourceTextures);std::array<std::array<unsigned char,4>,2>expected{};
  g->glEnable(GL_FRAMEBUFFER_SRGB);g->glDisable(GL_SCISSOR_TEST);g->glDepthMask(GL_TRUE);g->glClearDepthf(.25f);
  for(unsigned eye=0;eye<2;++eye){g->glBindTexture(GL_TEXTURE_2D,sourceTextures[eye*2]);g->glTexImage2D(GL_TEXTURE_2D,0,GL_SRGB8_ALPHA8,size,size,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);g->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);g->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);g->glBindTexture(GL_TEXTURE_2D,sourceTextures[eye*2+1]);g->glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH24_STENCIL8,size,size,0,GL_DEPTH_STENCIL,GL_UNSIGNED_INT_24_8,nullptr);g->glBindFramebuffer(GL_FRAMEBUFFER,sourceFbos[eye]);g->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,sourceTextures[eye*2],0);g->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_STENCIL_ATTACHMENT,GL_TEXTURE_2D,sourceTextures[eye*2+1],0);assert(g->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);g->glClearColor(eye?0:.25f,eye?.5f:0,0,1);g->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);g->glReadPixels(size/2,size/2,1,1,GL_RGBA,GL_UNSIGNED_BYTE,expected[eye].data());}
  for(unsigned eye=0;eye<2;++eye){g->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,sourceFbos[eye]);g->glEnable(GL_SCISSOR_TEST);g->glScissor(0,size*3/4,size,size/4);g->glClearDepthf(1);g->glClearColor(0,0,1,1);g->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}g->glDisable(GL_SCISSOR_TEST);
  assert(snapshot.Capture(&api,sourceFbos,size,size));assert(g->glIsEnabled(GL_FRAMEBUFFER_SRGB));
  std::array<rmgxr::camera::Matrix,2>identity{};for(auto&m:identity)m[0]=m[5]=m[10]=m[15]=1;
  for(unsigned eye=0;eye<2;++eye){g->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbos[eye]);g->glClearDepthf(1);g->glClearColor(0,0,0,0);g->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}
  assert(pass.DrawStereo(&api,snapshot.color,snapshot.depth,fbos,size,size,identity,{0,0,1,1},{2,2,-1,-1},{std::array<float,4>{.5f,.5f,a,b},std::array<float,4>{.5f,.5f,a,b}},false,true));
  assert(g->glIsEnabled(GL_FRAMEBUFFER_SRGB));for(unsigned eye=0;eye<2;++eye){const auto image=read(eye);const auto offset=(size/2*size+size/2)*4;for(unsigned c=0;c<4;++c)assert(std::abs(int(image[offset+c])-int(expected[eye][c]))<=1);float z;g->glReadPixels(size/2,size/2,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&z);assert(std::abs(z-.25f)<.0001f);}
  for(unsigned eye=0;eye<2;++eye){const auto image=read(eye);for(unsigned y=size*3/4-2;y<=size*3/4+2;++y){const auto i=(y*size+size/2)*4;assert(image[i]+image[i+1]+image[i+2]>50);}}
  snapshot.Destroy(&api);g->glDeleteFramebuffers(2,sourceFbos.data());g->glDeleteTextures(4,sourceTextures);g->glDisable(GL_FRAMEBUFFER_SRGB);
 }
 // Unsupported depth16 must decline before allocating a destination format.
 // The original rejection was accidentally joined to the preceding comment.
 {std::array<GLuint,2>unsupportedFbos{};GLuint unsupportedTextures[4]{};
  g->glGenFramebuffers(2,unsupportedFbos.data());g->glGenTextures(4,unsupportedTextures);
  for(unsigned eye=0;eye<2;++eye){
   g->glBindTexture(GL_TEXTURE_2D,unsupportedTextures[eye*2]);g->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,size,size,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
   g->glBindTexture(GL_TEXTURE_2D,unsupportedTextures[eye*2+1]);g->glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT16,size,size,0,GL_DEPTH_COMPONENT,GL_UNSIGNED_SHORT,nullptr);
   g->glBindFramebuffer(GL_FRAMEBUFFER,unsupportedFbos[eye]);g->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,unsupportedTextures[eye*2],0);g->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,unsupportedTextures[eye*2+1],0);
   assert(g->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
  }
  assert(!snapshot.Capture(&api,unsupportedFbos,size,size));assert(!snapshot.valid);
  GLint restored=0;g->glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&restored);assert(restored==int(unsupportedFbos[1]));
  assert(g->glIsTexture(unsupportedTextures[0])&&g->glGetError()==GL_NO_ERROR);
  snapshot.Destroy(&api);g->glDeleteFramebuffers(2,unsupportedFbos.data());g->glDeleteTextures(4,unsupportedTextures);
 }
 // Redraw with current head translation; cannot remain a frozen flat panel.
 matrices[0]=matrices[1]=rmgxr::camera::Multiply(projection,inverse);assert(pass.Draw(&api,textures[0],textures[1],fbos,size,size,matrices,{0,0,1,1},mapping,{.5f,.5f,a,b},false));
 // Masked source requires safe fallback; no indexed color-mask changes.
 g->glColorMask(GL_FALSE,GL_TRUE,GL_TRUE,GL_TRUE);assert(!pass.Draw(&api,textures[0],textures[1],fbos,size,size,matrices,{0,0,1,1},mapping,{.5f,.5f,a,b},false));g->glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
 auto invalid=matrices;invalid[0][0]=NAN;assert(!pass.Draw(&api,textures[0],textures[1],fbos,size,size,invalid,{0,0,1,1},mapping,{.5f,.5f,a,b},false));
 pass.Destroy(&api);assert(g->glIsTexture(textures[0])&&g->glIsTexture(textures[1]));assert(g->glGetError()==GL_NO_ERROR);
 std::cout<<"Cached color/depth GPU PASS: two distance layers retain native window depth, eye disparity changes, asymmetric top/bottom matches source viewport, current transforms applied, masked fallback and GL state restored, source textures not owned/deleted; stereo snapshot survives source clear and reprojects current head; D24S8 and sRGB eye-byte round trip; sky/geometry boundary has no black dropped-cell gap\n";
}
