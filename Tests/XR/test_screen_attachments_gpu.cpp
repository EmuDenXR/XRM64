#include <QGuiApplication>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLExtraFunctions>
#include <QOpenGLShaderProgram>
#include <cassert>
#include <iostream>
#include "gSP.h"
#include "RMGXRScreenAttachments.h"
#include "RMGXRStageRasterOverlay.h"
#include "RMGXRWorldAimSurface.h"
#include "fixtures/world_aim_surface.h"
#include "fixtures/room_light.h"
#include "fixtures/stage_overlay.h"
#include "RMGXRPrimitiveClipDepth.h"
#include "RMGXRPrimitiveRasterAnchor.h"
#include "RMGXRCameraProjectionFactor.h"
#include "RMGXRScreenDepthProbe.h"
#include "RMGXRDirectProjectionShader.h"
int main(int argc,char**argv){
 QGuiApplication app(argc,argv);QSurfaceFormat format;format.setVersion(3,3);format.setProfile(QSurfaceFormat::CoreProfile);QOffscreenSurface surface;surface.setFormat(format);surface.create();QOpenGLContext context;context.setFormat(format);assert(context.create()&&context.makeCurrent(&surface));auto*g=context.extraFunctions();g->initializeOpenGLFunctions();_putenv_s("RMG_XR_DIRECT_EYES","1");
 const float input[]={174,232,0,1,181,232,0,1,181,246,0,1,174,232,0,1,181,246,0,1,174,246,0,1};
 auto source=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aRectPosition;out vec4 result;void main(){gl_Position=aRectPosition;}");
 const auto at=source.rfind("}");assert(at!=std::string::npos);source.insert(at,"result=gl_Position;");
 QOpenGLShaderProgram program;assert(program.addShaderFromSourceCode(QOpenGLShader::Vertex,source.c_str()));assert(program.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nout vec4 c;void main(){c=vec4(1);}"));const char*varying="result";g->glTransformFeedbackVaryings(program.programId(),1,&varying,GL_INTERLEAVED_ATTRIBS);assert(program.link()&&program.bind());
 GLuint vao,buffers[2];g->glGenVertexArrays(1,&vao);g->glBindVertexArray(vao);g->glGenBuffers(2,buffers);g->glBindBuffer(GL_ARRAY_BUFFER,buffers[0]);g->glBufferData(GL_ARRAY_BUFFER,sizeof(input),input,GL_STATIC_DRAW);g->glEnableVertexAttribArray(0);g->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,16,nullptr);g->glBindBuffer(GL_TRANSFORM_FEEDBACK_BUFFER,buffers[1]);g->glBufferData(GL_TRANSFORM_FEEDBACK_BUFFER,sizeof(input),nullptr,GL_STREAM_READ);g->glBindBufferBase(GL_TRANSFORM_FEEDBACK_BUFFER,0,buffers[1]);
 auto render=[&](bool native,const rmgxr::camera::Matrix&matrix){program.setUniformValue("uRMGXRDirectProjectionEnabled",int(native));program.setUniformValue("uRMGXRNativeCameraEnabled",int(native));g->glUniform4fv(program.uniformLocation("uRMGXRNativeClipFromGameClip"),4,matrix.data());g->glEnable(GL_RASTERIZER_DISCARD);g->glBeginTransformFeedback(GL_POINTS);g->glDrawArrays(GL_POINTS,0,6);g->glEndTransformFeedback();g->glDisable(GL_RASTERIZER_DISCARD);g->glFinish();std::array<float,24>result;const auto*data=static_cast<const float*>(g->glMapBufferRange(GL_TRANSFORM_FEEDBACK_BUFFER,0,sizeof(input),GL_MAP_READ_BIT));assert(data);std::copy(data,data+24,result.begin());assert(g->glUnmapBuffer(GL_TRANSFORM_FEEDBACK_BUFFER));return result;};

 using namespace rmgxr;using namespace screen_attachment;
 View view;view.frame=1;view.colour=2;view.depth=3;view.viewport={154,226,.142578125f,160,240,.85546875f};
 unsigned checks=0;for(float yaw:{-.6f,0.f,.6f})for(float eye:{-.032f,.032f}){
  camera::Matrix head{};head[0]=head[10]=std::cos(yaw);head[2]=-std::sin(yaw);head[8]=std::sin(yaw);head[5]=head[15]=1;head[12]=eye;
  Actor actor;actor.z=.99f;actor.w=837.131714f;actor.clip={head,head};std::array<camera::Matrix,2>focus;assert(LabelClip(actor,view,focus));auto fixed=render(true,focus[0]),desktop=render(false,focus[0]);
  for(unsigned i=0;i<6;++i)for(unsigned r=0;r<4;++r){const double clip[]={input[i*4]/154.-160./154,240./226-input[i*4+1]/226.,.99,1};double expected=0;for(unsigned k=0;k<4;++k)expected+=head[k*4+r]*clip[k];assert(std::abs(fixed[i*4+r]-expected)<.00001);assert(desktop[i*4+r]==input[i*4+r]);++checks;}
 }
 // Source-image selection overlay uses the same source/native stage camera.
 for(float yaw:{-.6f,0.f,.6f}){
  View stageView;stageView.frame=7;stageView.colour=3887104;stageView.viewport={160,120,.499f,160,120,.499f};std::copy_n(stageProjection,16,stageView.projection.begin());
  std::array<camera::Matrix,2>clips{};for(unsigned eye=0;eye<2;++eye){auto&m=clips[eye];m[0]=m[10]=std::cos(yaw);m[2]=-std::sin(yaw);m[8]=std::sin(yaw);m[5]=m[15]=1;m[12]=eye?.032f:-.032f;}
  struct V{float x,y,z,w;unsigned modify=0;};struct P{V*vertices;unsigned verticesCount=6;void*elements=nullptr;unsigned elementsCount=0,elementsType=0;};StageOverlay stage;
  for(const auto&row:stageVertices){V v[6];for(unsigned i=0;i<6;++i)v[i]={row[i][0],row[i][1],row[i][2],row[i][3],0};stage.Observe(stageView,P{v},clips,true);}
  float picked;assert(stage.PickDepth({142,170,198,193},picked));std::array<camera::Matrix,2>mapped;assert(stage.RouteCursor(stageView,{142,170,198,193},true,mapped));
  for(unsigned eye=0;eye<2;++eye){const auto result=render(true,mapped[eye]),desktop=render(false,mapped[eye]);for(unsigned i=0;i<6;++i)for(unsigned r=0;r<4;++r){const float ndc[]={input[i*4]/160-1,1-input[i*4+1]/120,picked,1};double expected=0;for(unsigned k=0;k<4;++k)expected+=clips[eye][k*4+r]*ndc[k];assert(std::abs(result[i*4+r]-expected)<.00001&&desktop[i*4+r]==input[i*4+r]);}}
 }
 std::cout<<"Stage selection overlay GPU PASS: captured72-batch scope into actual rectangle shader, nearest stage depth and identical world-camera transform under3head yaws/both eyes; original desktop vertices unchanged\n";
 struct Api {QOpenGLExtraFunctions*g;
 void GetIntegerv(GLenum p,GLint*v){g->glGetIntegerv(p,v);}void GenFramebuffers(GLsizei n,GLuint*v){g->glGenFramebuffers(n,v);}void DeleteFramebuffers(GLsizei n,const GLuint*v){g->glDeleteFramebuffers(n,v);}
 void BindFramebuffer(GLenum t,GLuint v){g->glBindFramebuffer(t,v);}void FramebufferTexture2D(GLenum t,GLenum a,GLenum p,GLuint v,GLint l){g->glFramebufferTexture2D(t,a,p,v,l);}GLenum CheckFramebufferStatus(GLenum t){return g->glCheckFramebufferStatus(t);}
 void BindBuffer(GLenum t,GLuint v){g->glBindBuffer(t,v);}void PixelStorei(GLenum t,GLint v){g->glPixelStorei(t,v);}void ReadPixels(GLint x,GLint y,GLsizei w,GLsizei h,GLenum f,GLenum t,void*p){g->glReadPixels(x,y,w,h,f,t,p);}
 }api{g};
 std::array<unsigned char,32*32*4>pixels{};for(unsigned y=0;y<32;++y)for(unsigned x=0;x<32;++x){unsigned i=(y*32+x)*4;float dx=(x+.5f)/32-.5f,dy=(y+.5f)/32-.5f;pixels[i]=pixels[i+1]=pixels[i+2]=255;pixels[i+3]=unsigned(255*std::exp(-(dx*dx+dy*dy)/.04f));}
 GLuint tex,pack;g->glGenTextures(1,&tex);g->glBindTexture(GL_TEXTURE_2D,tex);g->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,32,32,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
 g->glGenBuffers(1,&pack);g->glBindBuffer(GL_PIXEL_PACK_BUFFER,pack);g->glBufferData(GL_PIXEL_PACK_BUFFER,64,nullptr,GL_STREAM_READ);g->glPixelStorei(GL_PACK_ALIGNMENT,8);g->glPixelStorei(GL_PACK_ROW_LENGTH,7);g->glPixelStorei(GL_PACK_SKIP_ROWS,2);g->glPixelStorei(GL_PACK_SKIP_PIXELS,3);g->glPixelStorei(GL_PACK_SWAP_BYTES,1);
 assert(ReadGlow(&api,tex,32,32)==Glow::Whole);assert(ReadGlow(&api,tex,1024,32)==Glow::None);
 for(auto state:std::array<std::pair<GLenum,GLint>,8>{{{GL_PIXEL_PACK_BUFFER_BINDING,GLint(pack)},{GL_PACK_ALIGNMENT,8},{GL_PACK_ROW_LENGTH,7},{GL_PACK_SKIP_ROWS,2},{GL_PACK_SKIP_PIXELS,3},{GL_PACK_SWAP_BYTES,1},{GL_READ_FRAMEBUFFER_BINDING,0},{GL_TEXTURE_BINDING_2D,GLint(tex)}}}){GLint actual=0;g->glGetIntegerv(state.first,&actual);assert(actual==state.second);}
 g->glBindBuffer(GL_PIXEL_PACK_BUFFER,0);g->glPixelStorei(GL_PACK_ALIGNMENT,4);g->glPixelStorei(GL_PACK_ROW_LENGTH,0);g->glPixelStorei(GL_PACK_SKIP_ROWS,0);g->glPixelStorei(GL_PACK_SKIP_PIXELS,0);g->glPixelStorei(GL_PACK_SWAP_BYTES,0);g->glDeleteBuffers(1,&pack);g->glDeleteTextures(1,&tex);
 // The exact eight procedural aiming strips keep their source XY, but use
 // measured scene Z. Verify production rectangle shader under both eye shifts.
 {
  View aim;aim.frame=7081;aim.colour=3887104;aim.depth=1024;aim.viewport={160,120,.499023438f,160,120,.499023438f};std::copy_n(aimProjection,16,aim.projection.begin());
  struct V{float x,y,z,w;unsigned modify=0;};struct P{V*vertices;unsigned verticesCount;void*elements=nullptr;unsigned elementsCount=0,elementsType=0;};
  V vertices[std::size(aimVertices)];for(unsigned i=0;i<std::size(vertices);++i)vertices[i]={aimVertices[i][0],aimVertices[i][1],aimVertices[i][2],aimVertices[i][3]};
  camera::Matrix identity{};for(unsigned k=0;k<4;++k)identity[k*5]=1;WorldAimSurface referenceAim;referenceAim.Observe(aim,P{vertices,unsigned(std::size(vertices))},{identity,identity});
  for(float yaw:{-.6f,0.f,.6f})for(float eye:{-.032f,.032f}){
   camera::Matrix head{};head[5]=head[15]=1;head[0]=head[10]=std::cos(yaw);head[2]=-std::sin(yaw);head[8]=std::sin(yaw);head[12]=eye;
   WorldAimSurface aimSurface;aimSurface.Observe(aim,P{vertices,unsigned(std::size(vertices))},{head,head});
   for(const auto&r:aimRects){std::array<camera::Matrix,2>attached;assert(aimSurface.Route(aim,{r[0],r[1],r[2],r[3]},{1,0,0,.250980407f},attached));
    const float aimInput[24]={r[0],r[1],.00903320312f,1,r[2],r[1],.00903320312f,1,r[2],r[3],.00903320312f,1,r[0],r[1],.00903320312f,1,r[2],r[3],.00903320312f,1,r[0],r[3],.00903320312f,1};
    g->glBindBuffer(GL_ARRAY_BUFFER,buffers[0]);g->glBufferData(GL_ARRAY_BUFFER,sizeof(aimInput),aimInput,GL_STATIC_DRAW);
    auto output=render(true,attached[0]);auto desktop=render(false,attached[0]);
    std::array<camera::Matrix,2>plane;assert(referenceAim.Route(aim,{r[0],r[1],r[2],r[3]},{1,0,0,.250980407f},plane));
    for(unsigned i=0;i<6;++i)for(unsigned row=0;row<4;++row){const float z=plane[0][2]*aimInput[i*4]+plane[0][6]*aimInput[i*4+1]+plane[0][14];const float q[4]={aimInput[i*4]/160.f-1,1-aimInput[i*4+1]/120.f,z,1};float expected=0;for(unsigned k=0;k<4;++k)expected+=head[k*4+row]*q[k];assert(std::abs(output[i*4+row]-expected)<.00001f);assert(desktop[i*4+row]==aimInput[i*4+row]);++checks;}
   }
  }
 }

 // Six captured clipped intensity masks retain source XY/UV but move with the
 // measured room depth, including top-edge emitters outside the aiming area.
 {
  using namespace room_light_fixture;
  struct P{const room_light_fixture::Vertex*vertices;unsigned verticesCount;void*elements=nullptr;unsigned elementsCount=0,elementsType=0;};
  View room;room.colour=1;room.depth=2;room.viewport={160,110,.499023438f,160,110,.499023438f};
  gDPCombine combine{};combine.mux=0x39ff9bffff36ff7fULL;gDPInfo::OtherMode mode{};mode._u64=0x802c4f00504340ULL;
  camera::Matrix identity{};for(unsigned k=0;k<4;++k)identity[k*5]=1;
  for(float yaw:{-.6f,0.f,.6f})for(float eye:{-.032f,.032f}){
   camera::Matrix head{};head[5]=head[15]=1;head[0]=head[10]=std::cos(yaw);head[2]=-std::sin(yaw);head[8]=std::sin(yaw);head[12]=eye;
   WorldSurfaceBank bank,referenceBank;
   for(const auto*frame:{frame0,frame1,frame2,frame3,frame4,frame5,frame6,frame7}){++room.frame;
    for(unsigned i=frame[0];i<frame[0]+frame[1];++i){const auto&batch=batches[i];std::copy_n(projections[batch.camera],16,room.projection.begin());bank.Observe(room,P{vertices+batch.first,batch.count},{head,head});referenceBank.Observe(room,P{vertices+batch.first,batch.count},{identity,identity});}
    std::copy_n(projections[0],16,room.projection.begin());
    for(unsigned index=frame[2];index<frame[2]+frame[3];++index){float x,y;assert(IntensityEmitter(P{lights[index],4},combine,mode,colours[index],x,y));std::array<camera::Matrix,2>mapped,original;assert(bank.Emitter(room,x,y,mapped)&&referenceBank.Emitter(room,x,y,original));
     float halo[24];const unsigned order[]{0,1,2,2,1,3};for(unsigned i=0;i<6;++i){const auto&v=lights[index][order[i]];halo[i*4]=v.x;halo[i*4+1]=v.y;halo[i*4+2]=0;halo[i*4+3]=1;}
     g->glBindBuffer(GL_ARRAY_BUFFER,buffers[0]);g->glBufferData(GL_ARRAY_BUFFER,sizeof(halo),halo,GL_STATIC_DRAW);const auto moved=render(true,mapped[0]),desktop=render(false,mapped[0]);
     for(unsigned i=0;i<6;++i){const float q[]{halo[i*4]/160-1,1-halo[i*4+1]/110,original[0][14],1};for(unsigned row=0;row<4;++row){float expected=0;for(unsigned k=0;k<4;++k)expected+=head[k*4+row]*q[k];assert(std::abs(moved[i*4+row]-expected)<.00001f);assert(desktop[i*4+row]==halo[i*4+row]);++checks;}}
    }
   }
  }
  std::cout<<"Room light GPU PASS:27 captured masks follow measured emitter planes under three head yaws and both eye translations; actual rectangle shader, desktop unchanged\n";
 }
 assert(g->glGetError()==GL_NO_ERROR);
 std::cout<<"Screen attachment GPU PASS: "<<checks<<" actual rectangle-shader clip components, both eyes/three head yaws, desktop unchanged; production radial readback/PBO/pack/FBO/texture state restored\n";
}
