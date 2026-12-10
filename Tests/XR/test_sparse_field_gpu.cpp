#define main LegacyBackdropFixtureMain
#include "test_shared_backdrop_gpu.cpp"
#undef main
#include "RMGXRSparseMotion.h"
#include "RMGXRSparseSphere.h"
namespace sparse_motion=rmgxr::sparse_motion;namespace sparse_sky=rmgxr::sparse_sky;
unsigned sparseLocationQueries=0;
GLint CountSparseLocation(GLuint p,const char*n){++sparseLocationQueries;return gpu->glGetUniformLocation(p,n);}
inline void DrawSparseInstances(unsigned count){gpu->glDrawArraysInstanced(GL_TRIANGLE_STRIP,0,4,count);}
#define glDeleteProgram gpu->glDeleteProgram
#define glDeleteVertexArrays gpu->glDeleteVertexArrays
#define glCreateShader gpu->glCreateShader
#define glShaderSource gpu->glShaderSource
#define glCompileShader gpu->glCompileShader
#define glGetShaderiv gpu->glGetShaderiv
#define glCreateProgram gpu->glCreateProgram
#define glAttachShader gpu->glAttachShader
#define glLinkProgram gpu->glLinkProgram
#define glGetProgramiv gpu->glGetProgramiv
#define glDeleteShader gpu->glDeleteShader
#define glGenVertexArrays gpu->glGenVertexArrays
#define glDisable gpu->glDisable
#define glDepthMask gpu->glDepthMask
#define glColorMask gpu->glColorMask
#define glUseProgram gpu->glUseProgram
#define glBindVertexArray gpu->glBindVertexArray
#define glUniform4fv gpu->glUniform4fv
#define glGetUniformLocation CountSparseLocation
#define glBindFramebuffer gpu->glBindFramebuffer
#define glViewport gpu->glViewport
#include "NativeSparseField.inl"
#undef glDeleteProgram
#undef glDeleteVertexArrays
#undef glCreateShader
#undef glShaderSource
#undef glCompileShader
#undef glGetShaderiv
#undef glCreateProgram
#undef glAttachShader
#undef glLinkProgram
#undef glGetProgramiv
#undef glDeleteShader
#undef glGenVertexArrays
#undef glDisable
#undef glDepthMask
#undef glColorMask
#undef glUseProgram
#undef glBindVertexArray
#undef glUniform4fv
#undef glGetUniformLocation
#undef glBindFramebuffer
#undef glViewport

int main(int argc,char**argv){
 QGuiApplication app(argc,argv);QSurfaceFormat format;format.setVersion(3,3);format.setProfile(QSurfaceFormat::CoreProfile);QOffscreenSurface surface;surface.setFormat(format);surface.create();QOpenGLContext context;context.setFormat(format);assert(context.create()&&context.makeCurrent(&surface));gpu=context.extraFunctions();gpu->initializeOpenGLFunctions();
 #ifdef RMGXR_SPARSE_FIELD_DISABLED
 _putenv_s("RMG_XR_EXPERIMENTAL_SPARSE_FIELD","0");
#else
 _putenv_s("RMG_XR_EXPERIMENTAL_SPARSE_FIELD","1");
#endif
 _putenv_s("RMG_XR_DIRECT_EYES","1");_putenv_s("RMG_XR_SHARED_2D","1");_putenv_s("RMG_XR_LEGACY_2D","0");
 kEyeWidth=320;kEyeHeight=240;VI.width=320;VI.height=240;available=true;clearPending=false;gNativeCamera=gExternalTargets=true;overlay::gSharedPhase.Reset();sparse_sky::queue=QueueSparseField;
 gDP.colorImage.width=320;gDP.colorImage.address=4040704;gDP.depthImageAddress=2629632;gDP.otherMode._u64=0x382c200f0a4000ULL;gDP.scissor.ulx=gDP.scissor.uly=8;gDP.scissor.lrx=312;gDP.scissor.lry=232;
 const camera::Matrix lens{1.81065369f,0,0,0,0,2.41419983f,0,0,0,0,-1.0015564f,-1,0,0,-20.015625f,0};std::copy(lens.begin(),lens.end(),&gSP.matrix.projection[0][0]);
 GLuint fbo[3],tex[3],depth[3];gpu->glGenFramebuffers(3,fbo);gpu->glGenTextures(3,tex);gpu->glGenRenderbuffers(3,depth);
 for(unsigned i=0;i<3;++i){gpu->glBindTexture(GL_TEXTURE_2D,tex[i]);gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,320,240,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[i]);gpu->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex[i],0);gpu->glBindRenderbuffer(GL_RENDERBUFFER,depth[i]);gpu->glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,320,240);gpu->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth[i]);assert(gpu->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);}
 gEyeFramebuffers[0]={fbo[0],fbo[1]};
 QOpenGLShaderProgram source;const auto vertex=rmgxr::DirectProjectionVertex("#version 330 core\nuniform vec4 pixelRect;void main(){vec2 q=vec2(gl_VertexID&1,(gl_VertexID>>1)&1);gl_Position=vec4(mix(pixelRect.xy,pixelRect.zw,q)/320.-1.,0,1);}");assert(source.addShaderFromSourceCode(QOpenGLShader::Vertex,vertex.c_str()));assert(source.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nuniform vec4 colour;out vec4 c;void main(){c=colour;}"));assert(source.link());GLuint vao;gpu->glGenVertexArrays(1,&vao);
 const auto read=[&](GLuint target){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,target);std::vector<unsigned char>pixels(320*240*4);gpu->glReadPixels(0,0,320,240,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());return pixels;};
#ifdef RMGXR_SPARSE_FIELD_DISABLED
 for(auto target:fbo){gpu->glBindFramebuffer(GL_FRAMEBUFFER,target);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glClearColor(0,0,0,1);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}gNativeClipFromGameView={lens,lens};unsigned sourceCalls=0,eyeCalls=0;
 {sparse_sky::RasterScope mark(true,true,{160.5f,120.5f},{1,1},{.2f,.4f,1,1});gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glViewport(0,0,640,640);gpu->glScissor(8,8,304,224);gpu->glEnable(GL_SCISSOR_TEST);source.bind();gpu->glBindVertexArray(vao);source.setUniformValue("pixelRect",QVector4D(160,120,161,121));source.setUniformValue("colour",QVector4D(.2f,.4f,1,1));DrawSharedBackdrop(source.programId(),[&]{GLint t;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&t);if(GLuint(t)==fbo[2])++sourceCalls;else ++eyeCalls;gpu->glDrawArraysInstanced(GL_TRIANGLE_STRIP,0,4,sparse_sky::dispatch.instances);},false,0,nullptr,false,false,true);}
 assert(sourceCalls==1&&eyeCalls==2&&!gSparseFieldProgram&&gSparseFieldMarks.empty());const auto image=read(fbo[0]);unsigned blue=0;for(unsigned i=0;i<image.size();i+=4)blue+=image[i+2]>250;assert(blue>0);sparse_sky::queue=nullptr;std::cout<<"Sparse field OFF GPU PASS: registered collector declines without creating resources; original0.83B callback path still draws both eyes and source once\n";return 0;
#endif
 const auto render=[&](float angle,float yaw,float pitch,bool compensate,float pan=0,float verticalPan=0){
  ++gDirectSerial;for(auto target:fbo){gpu->glBindFramebuffer(GL_FRAMEBUFFER,target);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glClearColor(0,0,0,1);gpu->glClearDepthf(.65f);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}
  camera::Matrix y{},x{},roll{};y[0]=y[10]=std::cos(yaw);y[2]=-std::sin(yaw);y[8]=std::sin(yaw);y[5]=y[15]=1;x[0]=x[15]=1;x[5]=x[10]=std::cos(pitch);x[6]=std::sin(pitch);x[9]=-std::sin(pitch);const float a=compensate?angle:0;roll[0]=roll[5]=std::cos(a);roll[1]=std::sin(a);roll[4]=-std::sin(a);roll[10]=roll[15]=1;camera::Matrix panView{};const float dp=compensate?2*pan/320*3.14159265359f/7:0;panView[0]=panView[10]=std::cos(dp);panView[2]=-std::sin(dp);panView[8]=std::sin(dp);panView[5]=panView[15]=1;camera::Matrix verticalView{};const float vp=compensate?verticalPan*3.14159265359f/(240*5):0;verticalView[0]=verticalView[15]=1;verticalView[5]=verticalView[10]=std::cos(vp);verticalView[6]=std::sin(vp);verticalView[9]=-std::sin(vp);const auto view=camera::Multiply(camera::Multiply(camera::Multiply(camera::Multiply(y,x),panView),verticalView),roll);
  for(unsigned eye=0;eye<2;++eye){gNativeClipFromGameView[eye]=camera::Multiply(lens,view);gNativeClipFromGameView[eye][12]=eye?100:-100;}
  unsigned sources=0,eyes=0;
  for(unsigned i=0;i<80;++i){const float rx=50+(i%10)*23.f,ry=48+(i/10)*20.f,c=std::cos(angle),s=std::sin(angle),px=c*(rx-160+pan)-s*(ry-120+verticalPan)+160,py=s*(rx-160+pan)+c*(ry-120+verticalPan)+120;const std::array<float,4>colour{float((i*31)%255)/255,float((i*83+50)%255)/255,float((i*19+100)%255)/255,1};
   sparse_sky::RasterScope mark(true,true,{px,py},{1,1},colour);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glViewport(0,0,640,640);gpu->glScissor(8,8,304,224);gpu->glEnable(GL_SCISSOR_TEST);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthMask(GL_TRUE);gpu->glDisable(GL_BLEND);source.bind();gpu->glBindVertexArray(vao);source.setUniformValue("pixelRect",QVector4D(px-.5f,py-.5f,px+.5f,py+.5f));source.setUniformValue("colour",QVector4D(colour[0],colour[1],colour[2],1));
   DrawSharedBackdrop(source.programId(),[&]{GLint target;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&target);if(target==GLint(fbo[2]))++sources;else ++eyes;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,nullptr,false,false,true);
  }
  assert(sources==80&&eyes==0&&gSparseFieldMarks.size()==80);const auto desktop=read(fbo[2]);const auto before=read(fbo[0]);for(unsigned i=0;i<before.size();i+=4)assert(before[i]+before[i+1]+before[i+2]==0);
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);const auto pairs=gDirectPairs;FlushSparseField();assert(gSparseFieldMarks.empty()&&gDirectPairs==pairs+1);FlushSparseField();assert(gDirectPairs==pairs+1);assert(read(fbo[2])==desktop);const auto left=read(fbo[0]);assert(read(fbo[1])==left);
  unsigned lit=0;for(unsigned at=0;at<left.size();at+=4)if(left[at]||left[at+1]||left[at+2]){++lit;bool known=false;for(unsigned i=0;i<80;++i)known|=left[at]==(i*31)%255&&left[at+1]==(i*83+50)%255&&left[at+2]==(i*19+100)%255;assert(known);}assert(lit>10&&lit<10000);
  GLint state;gpu->glGetIntegerv(GL_CURRENT_PROGRAM,&state);assert(GLuint(state)==source.programId());gpu->glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&state);assert(GLuint(state)==vao);assert(gpu->glIsEnabled(GL_DEPTH_TEST)&&gpu->glIsEnabled(GL_SCISSOR_TEST));float z;gpu->glReadPixels(160,120,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&z);assert(std::abs(z-.65f)<.0001f);FinishSparseFieldFrame();return left;
 };
 unsigned tested=0;for(float yaw:{0.f,1.57079633f,3.14159265f,-1.57079633f})for(float pitch:{-1.7f,-1.57079633f,-1.4f,-1.04719755f,0.f,1.04719755f,1.4f,1.57079633f,1.7f}){DestroySparseField();const auto baseline=render(0,yaw,pitch,false);for(float roll:{.1215f,-.2f,.3f})for(float pan:{-12.f,0.f,12.f}){const auto image=render(roll,yaw,pitch,true,pan);assert(std::abs(gSparseFieldMotion.Angle()-roll)<.00001f);assert(image==baseline);++tested;}for(float vertical:{-8.f,8.f}){assert(render(.1215f,yaw,pitch,true,8,vertical)==baseline);++tested;}}
 assert(tested==396);const float held=gSparseFieldMotion.Angle();for(unsigned i=0;i<5;++i)FinishSparseFieldFrame(false);assert(gSparseFieldMotion.Angle()==held);FinishSparseFieldFrame(true);FinishSparseFieldFrame(true);assert(gSparseFieldMotion.Angle()==0);const auto retained=read(fbo[0]);const auto oldPairs=gDirectPairs;camera::Matrix inverse;assert(camera::InversePerspective(lens.data(),inverse));sparse_sky::Dispatch stale;stale.pixel=stale.supported=true;stale.centre={160,120};assert(QueueSparseField(sparse_sky::FromLens(inverse),stale));++gDirectSerial;FlushSparseField();assert(gSparseFieldMarks.empty()&&read(fbo[0])==retained&&gDirectPairs==oldPairs);
 QOpenGLShaderProgram world;assert(world.addShaderFromSourceCode(QOpenGLShader::Vertex,"#version 330 core\nvoid main(){vec2 q=vec2(gl_VertexID&1,(gl_VertexID>>1)&1)*.08-.04;gl_Position=vec4(q,0,1);}"));assert(world.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nout vec4 c;void main(){c=vec4(0,1,0,1);}"));assert(world.link()&&world.bind());gpu->glBindVertexArray(vao);gpu->glDisable(GL_SCISSOR_TEST);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthMask(GL_TRUE);for(auto target:gEyeFramebuffers[0]){gpu->glBindFramebuffer(GL_FRAMEBUFFER,target);gpu->glViewport(0,0,320,240);gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);const auto image=read(target);const unsigned at=(120*320+160)*4;assert(image[at]==0&&image[at+1]==255&&image[at+2]==0);}
 // Equal solid-angle polar/equatorial cap probe: coverage alone cannot detect
 // latitude crowding. Dense uniform source points must have comparable density.
 std::array<unsigned,6>capCounts{};unsigned axis=0;
 for(const auto angles:std::array<std::array<float,2>,6>{{{0,0},{1.57079633f,0},{3.14159265f,0},{-1.57079633f,0},{0,1.57079633f},{0,-1.57079633f}}}){
  gSparseFieldMotion.Reset();++gDirectSerial;for(auto target:fbo){gpu->glBindFramebuffer(GL_FRAMEBUFFER,target);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glClearColor(0,0,0,1);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}
  camera::Matrix y{},x{};y[0]=y[10]=std::cos(angles[0]);y[2]=-std::sin(angles[0]);y[8]=std::sin(angles[0]);y[5]=y[15]=1;x[0]=x[15]=1;x[5]=x[10]=std::cos(angles[1]);x[6]=std::sin(angles[1]);x[9]=-std::sin(angles[1]);const auto clip=camera::Multiply(lens,camera::Multiply(y,x));gNativeClipFromGameView={clip,clip};
  for(unsigned iy=0;iy<32;++iy)for(unsigned ix=0;ix<32;++ix){sparse_sky::Dispatch mark;mark.pixel=mark.supported=true;mark.centre={(ix+.5f)*10,(iy+.5f)*7.5f};mark.colour={1,1,1,1};assert(QueueSparseField(sparse_sky::FromLens(inverse),mark));}
  FlushSparseField();const auto image=read(fbo[0]);assert(read(fbo[1])==image);for(unsigned py=0;py<240;++py)for(unsigned px=0;px<320;++px){const float dx=((px+.5f)*2/320-1)/lens[0],dy=((py+.5f)*2/240-1)/lens[5];if(1/std::sqrt(1+dx*dx+dy*dy)<std::cos(15*3.14159265359f/180))continue;capCounts[axis]+=image[(py*320+px)*4]>0;}++axis;
 }
 float capMean=0;for(auto n:capCounts)capMean+=n/6.f;std::cout<<"six cap counts";for(auto n:capCounts)std::cout<<" "<<n;std::cout<<"\n";assert(capMean>100);for(auto n:capCounts)assert(std::abs(n-capMean)<capMean*.15f);
 assert(sparseLocationQueries==36*8);
 DestroySparseField();assert(!gSparseFieldProgram&&!gSparseFieldVao&&gSparseFieldMarks.empty());assert(gSparseFieldUniforms.eye==-1);sparse_sky::queue=nullptr;assert(gpu->glGetError()==GL_NO_ERROR);
 std::cout<<"Owned sparse field GPU PASS:396 real source-plane roll/XY-pan/head-pose cases through both poles cancel to EXACT baseline, source80 callbacks once and eyes use owned current points; both eyes/source/depth/GL state intact, no replay or duplicate flush, teardown\n";
}
