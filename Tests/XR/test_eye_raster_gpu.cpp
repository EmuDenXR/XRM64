#include "RMGXREyeRasterState.h"
#include "RMGXRFramebufferRestore.h"
#include "RMGXRNativeEyeCull.h"
#include "RMGXRUniformLocations.h"
#include <QGuiApplication>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLExtraFunctions>
#include <QOpenGLShaderProgram>
#include <QOpenGLFramebufferObject>
#include <QVector4D>
#include <cassert>
#include <iostream>
#include <vector>
#include <cmath>
struct RasterApi{
 QOpenGLExtraFunctions*g;unsigned viewport=0,cap=0,box=0;
 void Viewport(int x,int y,int w,int h){++viewport;g->glViewport(x,y,w,h);}
 void ScissorEnabled(bool on){++cap;if(on)g->glEnable(GL_SCISSOR_TEST);else g->glDisable(GL_SCISSOR_TEST);}
 void Box(const int*b){++box;g->glScissor(b[0],b[1],b[2],b[3]);}
};
int main(int argc,char**argv){
 QGuiApplication app(argc,argv);QSurfaceFormat format;format.setVersion(3,3);format.setProfile(QSurfaceFormat::CoreProfile);
 QOpenGLContext context;context.setFormat(format);assert(context.create());QOffscreenSurface surface;surface.setFormat(context.format());surface.create();assert(context.makeCurrent(&surface));auto*g=context.extraFunctions();g->initializeOpenGLFunctions();
 const char*vertex="#version 330 core\nconst vec2 p[6]=vec2[6](vec2(-.8,-.7),vec2(.8,-.7),vec2(.8,.7),vec2(-.8,-.7),vec2(.8,.7),vec2(-.8,.7));void main(){gl_Position=vec4(p[gl_VertexID],0,1);}";
 const char*fragment="#version 330 core\nuniform vec4 paint;uniform int uRMGXRNativeSbsEnabled,uRMGXRScreenDepth,uRMGXRNativeCameraEnabled,uRMGXRDirectProjectionEnabled,uRMGXRCloudEnabled,uRMGXRGradientEnabled,uRMGXRBackdropEdges;uniform vec3 uRMGXRPrimitiveClipDepth;out vec4 color;void main(){float v=float(uRMGXRNativeSbsEnabled+uRMGXRScreenDepth+uRMGXRNativeCameraEnabled+uRMGXRDirectProjectionEnabled+uRMGXRCloudEnabled+uRMGXRGradientEnabled+uRMGXRBackdropEdges)+dot(uRMGXRPrimitiveClipDepth,vec3(1));color=paint+vec4(v*.001,0,0,0);}";
 QOpenGLShaderProgram program;assert(program.addShaderFromSourceCode(QOpenGLShader::Vertex,vertex));assert(program.addShaderFromSourceCode(QOpenGLShader::Fragment,fragment));assert(program.link()&&program.bind());
 using namespace rmgxr::uniform_locations;Cache cache;cache.Register(program.programId());unsigned writes=0,vectors=0;
 auto query=[&](unsigned id,const char*n){return g->glGetUniformLocation(id,n);};auto upload=[&](int location,int v){++writes;g->glUniform1i(location,v);};
 const Slot flags[]={Slot::NativeSbsEnabled,Slot::ScreenDepth,Slot::NativeCameraEnabled,Slot::DirectProjectionEnabled,Slot::CloudEnabled,Slot::GradientEnabled,Slot::BackdropEdges};
 for(auto slot:flags)for(unsigned i=0;i<1000;++i)cache.SetInteger(program.programId(),slot,0,query,upload);
 assert(writes==7);
 for(int value:{1,0})for(auto slot:flags){cache.SetInteger(program.programId(),slot,value,query,upload);GLint actual=-1;g->glGetUniformiv(program.programId(),query(program.programId(),Names[unsigned(slot)]),&actual);assert(actual==value);}
 assert(writes==21);float depth[3]{};auto vectorUpload=[&](int location,const float*v){++vectors;g->glUniform3fv(location,1,v);};
 for(int i=0;i<1000;++i)cache.SetFloat3(program.programId(),Slot::PrimitiveClipDepth,depth,query,vectorUpload);assert(vectors==1);
 for(float value:{1.f,0.f}){depth[2]=value;cache.SetFloat3(program.programId(),Slot::PrimitiveClipDepth,depth,query,vectorUpload);float actual[3]{};g->glGetUniformfv(program.programId(),query(program.programId(),Names[unsigned(Slot::PrimitiveClipDepth)]),actual);assert(actual[0]==0&&actual[1]==0&&actual[2]==value);}assert(vectors==3);
 cache.Remove(program.programId());assert(program.link()&&program.bind());cache.Register(program.programId());cache.SetInteger(program.programId(),Slot::DirectProjectionEnabled,1,query,upload);assert(writes==22);cache.SetInteger(program.programId(),Slot::DirectProjectionEnabled,0,query,upload);assert(writes==23);
 GLuint vao=0;g->glGenVertexArrays(1,&vao);g->glBindVertexArray(vao);
 QOpenGLFramebufferObjectFormat ff;ff.setAttachment(QOpenGLFramebufferObject::Depth);QOpenGLFramebufferObject left(96,64,ff),right(96,64,ff),source(96,64,ff);assert(left.isValid()&&right.isValid()&&source.isValid());GLuint fb[3]={left.handle(),right.handle(),source.handle()};
 struct TargetApi{QOpenGLExtraFunctions*g;unsigned calls=0;void Bind(GLenum target,GLuint value){++calls;g->glBindFramebuffer(target,value);}}targetApi{g};
 for(GLuint read:{0U,fb[0],fb[2]})for(GLuint draw:{0U,fb[1],fb[2]}){
  g->glBindFramebuffer(GL_READ_FRAMEBUFFER,fb[1]);g->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fb[0]);targetApi.calls=0;
  assert(rmgxr::framebuffer_restore::Pair(targetApi,read,draw)==(read==draw));
  GLint actualRead=-1,actualDraw=-1;g->glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&actualRead);g->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&actualDraw);
  assert(GLuint(actualRead)==read&&GLuint(actualDraw)==draw&&targetApi.calls==(read==draw?1U:2U));
 }
 Cache resetCache;resetCache.Register(program.programId());unsigned resets=0;auto resetUpload=[&](int at,int value){++resets;g->glUniform1i(at,value);};
 for(auto slot:flags)resetCache.SetInteger(program.programId(),slot,4,query,resetUpload);
 for(unsigned repeat=0;repeat<1000;++repeat)assert(resetCache.TryResetZeros(program.programId(),{Slot::NativeSbsEnabled,Slot::ScreenDepth,Slot::NativeCameraEnabled,Slot::DirectProjectionEnabled,Slot::CloudEnabled,Slot::GradientEnabled,Slot::BackdropEdges},query,resetUpload));
 assert(resets==14);for(auto slot:flags){GLint actual=-1;g->glGetUniformiv(program.programId(),query(program.programId(),Names[unsigned(slot)]),&actual);assert(actual==0);}
 std::cout<<"Source restore GPU PASS: nine equal/distinct/default read-draw bindings; equal pair one call, distinct two;1000 grouped resets preserve seven real uniform zeros\n";
 struct Result{std::array<std::vector<unsigned char>,3>colors;std::array<std::vector<float>,3>depth;};
 unsigned oldViewport=0,newViewport=0,oldCap=0,newCap=0,oldBox=0,newBox=0;
 auto run=[&](bool optimized,bool enabled,bool same){
  program.bind();g->glBindVertexArray(vao);g->glEnable(GL_DEPTH_TEST);g->glDepthFunc(GL_LESS);g->glDepthMask(GL_TRUE);g->glDisable(GL_CULL_FACE);g->glDisable(GL_BLEND);
  for(auto target:fb){g->glBindFramebuffer(GL_FRAMEBUFFER,target);g->glDisable(GL_SCISSOR_TEST);g->glClearDepthf(1);g->glClearColor(0,0,1,1);g->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}
  g->glBindFramebuffer(GL_FRAMEBUFFER,fb[2]);int vp[4]={7,8,70,50},box[4]={11,12,37,29};if(same){vp[0]=vp[1]=0;vp[2]=96;vp[3]=64;}
  g->glViewport(vp[0],vp[1],vp[2],vp[3]);g->glScissor(box[0],box[1],box[2],box[3]);if(enabled)g->glEnable(GL_SCISSOR_TEST);else g->glDisable(GL_SCISSOR_TEST);
  RasterApi api{g};rmgxr::eye_raster::NativePair<RasterApi>pair(api,vp,enabled);
  for(unsigned eye=0;eye<2;++eye){g->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fb[eye]);if(optimized)pair.Eye(96,64);else{api.Viewport(0,0,96,64);api.ScissorEnabled(false);}program.setUniformValue("paint",QVector4D(1,float(eye)*.5f,0,1));g->glDrawArrays(GL_TRIANGLES,0,6);}
  if(optimized)rmgxr::framebuffer_restore::Pair(targetApi,fb[2],fb[2]);else{g->glBindFramebuffer(GL_READ_FRAMEBUFFER,fb[2]);g->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fb[2]);}if(optimized)pair.Restore();else{api.Viewport(vp[0],vp[1],vp[2],vp[3]);api.Box(box);api.ScissorEnabled(enabled);}
  GLint actual[4]{};g->glGetIntegerv(GL_VIEWPORT,actual);for(int i=0;i<4;++i)assert(actual[i]==vp[i]);g->glGetIntegerv(GL_SCISSOR_BOX,actual);for(int i=0;i<4;++i)assert(actual[i]==box[i]);assert(bool(g->glIsEnabled(GL_SCISSOR_TEST))==enabled);assert(g->glIsEnabled(GL_DEPTH_TEST));GLboolean mask=0;g->glGetBooleanv(GL_DEPTH_WRITEMASK,&mask);assert(mask);
  program.setUniformValue("paint",QVector4D(0,1,0,1));g->glDrawArrays(GL_TRIANGLES,0,6);Result result;
  for(unsigned e=0;e<3;++e){g->glBindFramebuffer(GL_READ_FRAMEBUFFER,fb[e]);result.colors[e].resize(96*64*4);result.depth[e].resize(96*64);g->glReadPixels(0,0,96,64,GL_RGBA,GL_UNSIGNED_BYTE,result.colors[e].data());g->glReadPixels(0,0,96,64,GL_DEPTH_COMPONENT,GL_FLOAT,result.depth[e].data());}
  if(optimized){newViewport+=api.viewport;newCap+=api.cap;newBox+=api.box;}else{oldViewport+=api.viewport;oldCap+=api.cap;oldBox+=api.box;}return result;
 };
 for(bool enabled:{false,true})for(bool same:{false,true}){auto baseline=run(false,enabled,same),optimized=run(true,enabled,same);assert(baseline.colors==optimized.colors&&baseline.depth==optimized.depth);}

 // Actual GPU clipper is the pixel oracle for the conservative CPU test.
 {
  QOpenGLShaderProgram world;assert(world.addShaderFromSourceCode(QOpenGLShader::Vertex,"#version 330 core\nlayout(location=0)in vec4 position;uniform mat4 clip;void main(){gl_Position=clip*position;}"));assert(world.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nuniform vec4 paint;out vec4 color;void main(){color=paint;}"));assert(world.link()&&world.bind());
  GLuint buffer=0;g->glGenBuffers(1,&buffer);g->glBindBuffer(GL_ARRAY_BUFFER,buffer);g->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,sizeof(SPVertex),nullptr);g->glEnableVertexAttribArray(0);
  struct Batch{const SPVertex*vertices;unsigned verticesCount;const void*elements=nullptr;unsigned elementsCount=0,elementsType=0,mode=4;};
  auto identity=[](){std::array<float,16>m{};m[0]=m[5]=m[10]=m[15]=1;return m;};
  unsigned savedDraws=0;
  for(unsigned scene=0;scene<12;++scene){
   SPVertex triangles[3]{};for(auto&v:triangles)v.w=1;
   triangles[0].x=-.4f;triangles[0].y=-.3f;triangles[1].x=.4f;triangles[1].y=-.3f;triangles[2].y=.4f;
   std::array<std::array<float,16>,2>clip{identity(),identity()};
   if(scene<6){const unsigned axis=scene/2;for(auto&v:triangles){float*pos=&v.x;pos[axis]+=scene%2?3.f:-3.f;}}
   if(scene==6){triangles[0].x=-2;triangles[1].x=2;triangles[2].y=2;}
   if(scene==7){for(auto&v:triangles)v.x+=1.3f;clip[0][12]=-.8f;clip[1][12]=.8f;}
   if(scene==8){clip[0][15]=clip[1][15]=-1;}
   if(scene==9){triangles[0].z=-2;triangles[1].z=triangles[2].z=0;}
   if(scene==10){for(auto&v:triangles)v.x+=1.015f;}
   if(scene==11){clip[0][12]=-3;clip[1][12]=3;}
   g->glBufferData(GL_ARRAY_BUFFER,sizeof(triangles),triangles,GL_STATIC_DRAW);Batch batch{triangles,3};rmgxr::eye_cull::Scope scope(batch);
   auto render=[&](bool optimized){
    world.bind();g->glBindVertexArray(vao);g->glViewport(0,0,96,64);g->glDisable(GL_SCISSOR_TEST);g->glEnable(GL_DEPTH_TEST);g->glDepthFunc(GL_LESS);g->glDepthMask(GL_TRUE);
    for(auto target:fb){g->glBindFramebuffer(GL_FRAMEBUFFER,target);g->glClearColor(0,0,1,1);g->glClearDepthf(1);g->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}
    const auto visible=optimized?rmgxr::eye_cull::Visible(clip):std::array<bool,2>{true,true};
    for(unsigned eye=0;eye<2;++eye){if(!visible[eye]){++savedDraws;continue;}g->glBindFramebuffer(GL_FRAMEBUFFER,fb[eye]);world.setUniformValue("paint",QVector4D(1,float(eye)*.5f,0,1));g->glUniformMatrix4fv(world.uniformLocation("clip"),1,GL_FALSE,clip[eye].data());g->glDrawArrays(GL_TRIANGLES,0,3);}
    // Source always executes once with its original camera, even if both eyes reject.
    auto sourceClip=identity();g->glBindFramebuffer(GL_FRAMEBUFFER,fb[2]);world.setUniformValue("paint",QVector4D(0,1,0,1));g->glUniformMatrix4fv(world.uniformLocation("clip"),1,GL_FALSE,sourceClip.data());g->glDrawArrays(GL_TRIANGLES,0,3);
    Result result;for(unsigned eye=0;eye<3;++eye){g->glBindFramebuffer(GL_READ_FRAMEBUFFER,fb[eye]);result.colors[eye].resize(96*64*4);result.depth[eye].resize(96*64);g->glReadPixels(0,0,96,64,GL_RGBA,GL_UNSIGNED_BYTE,result.colors[eye].data());g->glReadPixels(0,0,96,64,GL_DEPTH_COMPONENT,GL_FLOAT,result.depth[eye].data());}return result;
   };
   const auto baseline=render(false),optimized=render(true);assert(baseline.colors==optimized.colors&&baseline.depth==optimized.depth);
  }
  assert(savedDraws>=12);g->glDeleteBuffers(1,&buffer);assert(g->glGetError()==GL_NO_ERROR);
  std::cout<<"Native cull GPU PASS:12scenes exact left/right/source RGBA+depth match GPU clipping; six planes/one-eye/behind/near crossing/edges; source always drawn; invisible eye draws skipped\n";
 }
 assert(oldViewport==12&&newViewport==4&&oldCap==12&&newCap==4&&oldBox==4&&newBox==0);assert(g->glGetError()==GL_NO_ERROR);g->glDeleteVertexArrays(1,&vao);
 std::cout<<"Native pair GPU PASS: exact left/right/source color+depth in4viewport/scissor cases; viewport12->4, scissor caps12->4, box restores4->0; original state/source restored; no extra draw\n";
 std::cout<<"Owned uniforms GPU PASS:7000zero requests/7uploads,14real flag transitions,1000coefficient requests/1upload, coefficient1->0/relink preserved\n";
}
