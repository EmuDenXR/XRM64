#include <QGuiApplication>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLExtraFunctions>
#include <QOpenGLShaderProgram>
#include <cassert>
#include <iostream>
#include <vector>
#include "RMGXREnvironmentMesh.h"
#include "cinematic_environment_fixture.h"
#include "fixtures/remote_sky.h"
#include "RMGXRCylindricalSky.h"
#include "RMGXRDirectProjectionShader.h"
using Matrix=rmgxr::camera::Matrix;
int main(int argc,char**argv){
 QGuiApplication app(argc,argv);QSurfaceFormat fmt;fmt.setVersion(3,3);fmt.setProfile(QSurfaceFormat::CoreProfile);QOffscreenSurface s;s.setFormat(fmt);s.create();QOpenGLContext ctx;ctx.setFormat(fmt);assert(ctx.create()&&ctx.makeCurrent(&s));auto*g=ctx.extraFunctions();g->initializeOpenGLFunctions();_putenv_s("RMG_XR_DIRECT_EYES","1");
 QOpenGLShaderProgram p;const auto vertex=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;void main(){gl_Position=aPosition;}");assert(p.addShaderFromSourceCode(QOpenGLShader::Vertex,vertex.c_str()));assert(p.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nout vec4 c;void main(){c=vec4(.8,.8,.8,.5);}"));assert(p.link()&&p.bind());
 Matrix projection{};projection[0]=projection[5]=1;projection[10]=-1.002f;projection[11]=-1;projection[14]=-.2f;Matrix inverse;assert(rmgxr::camera::InversePerspective(projection.data(),inverse));
 float vertices[24];const float xy[6][2]={{-1.5,-1.5},{1.5,-1.5},{-1.5,1.5},{-1.5,1.5},{1.5,-1.5},{1.5,1.5}};
 for(unsigned i=0;i<6;++i){const float v[4]={xy[i][0],xy[i][1],-2,1};for(unsigned r=0;r<4;++r){vertices[i*4+r]=0;for(unsigned c=0;c<4;++c)vertices[i*4+r]+=projection[c*4+r]*v[c];}}
 GLuint vao,vbo,fbo,color,depth;g->glGenVertexArrays(1,&vao);g->glBindVertexArray(vao);g->glGenBuffers(1,&vbo);g->glBindBuffer(GL_ARRAY_BUFFER,vbo);g->glBufferData(GL_ARRAY_BUFFER,sizeof(vertices),vertices,GL_STATIC_DRAW);g->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,0,nullptr);g->glEnableVertexAttribArray(0);
 g->glGenFramebuffers(1,&fbo);g->glBindFramebuffer(GL_FRAMEBUFFER,fbo);g->glGenTextures(1,&color);g->glBindTexture(GL_TEXTURE_2D,color);g->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,129,97,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);g->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,color,0);g->glGenRenderbuffers(1,&depth);g->glBindRenderbuffer(GL_RENDERBUFFER,depth);g->glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,129,97);g->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth);assert(g->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
 auto render=[&](const Matrix&eye,bool infinite,bool native=true){
  Matrix m=rmgxr::camera::Multiply(eye,inverse);if(infinite)assert(rmgxr::environment_mesh::RotationOnly(inverse,eye,m));
  g->glViewport(0,0,129,97);g->glDisable(GL_SCISSOR_TEST);g->glDisable(GL_CULL_FACE);g->glDisable(GL_DEPTH_TEST);g->glDepthMask(GL_TRUE);g->glClearDepthf(.35f);g->glClearColor(.1f,.2f,.3f,1);g->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);g->glDepthMask(GL_FALSE);g->glEnable(GL_BLEND);g->glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
  g->glUniform1i(g->glGetUniformLocation(p.programId(),"uRMGXRDirectProjectionEnabled"),native?1:0);g->glUniform1i(g->glGetUniformLocation(p.programId(),"uRMGXRNativeCameraEnabled"),native?1:0);g->glUniform4fv(g->glGetUniformLocation(p.programId(),"uRMGXRNativeClipFromGameClip"),4,m.data());g->glDrawArrays(GL_TRIANGLES,0,6);
  std::vector<unsigned char>image(129*97*4);g->glReadPixels(0,0,129,97,GL_RGBA,GL_UNSIGNED_BYTE,image.data());float z;g->glReadPixels(64,48,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&z);assert(std::abs(z-.35f)<.0001f);return image;
 };
 const auto reference=render(projection,true),desktop=render(projection,false,false);const unsigned centre=(48*129+64)*4;assert(std::abs(int(reference[centre])-115)<=2&&std::abs(int(reference[centre+1])-128)<=2&&reference[centre+3]==255);
 bool reproduced=false;for(float x:{-.4f,-.2f,-.064f,-.032f,.032f,.064f,.2f,.4f})for(float y:{-.2f,.2f})for(float z:{-.25f,.25f}){Matrix view{};view[0]=view[5]=view[10]=view[15]=1;view[12]=x;view[13]=y;view[14]=z;const auto eye=rmgxr::camera::Multiply(projection,view);assert(render(eye,true)==reference);reproduced|=render(eye,false)!=reference;}
 assert(reproduced);Matrix rotation{};rotation[0]=rotation[10]=std::cos(.35f);rotation[2]=-std::sin(.35f);rotation[8]=std::sin(.35f);rotation[5]=rotation[15]=1;assert(render(rmgxr::camera::Multiply(projection,rotation),true)!=reference);assert(render(projection,false,false)==desktop);
 for(float scale:{.25f,.5f,2.f}){auto combined=projection;for(unsigned c=0;c<3;++c)for(unsigned r=0;r<4;++r)combined[c*4+r]*=scale;assert(rmgxr::environment_mesh::CenteredDmaLens(combined,inverse));
  float scaled[24]{};for(unsigned i=0;i<6;++i){const float v[4]={xy[i][0],xy[i][1],-2,1};for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)scaled[i*4+r]+=combined[c*4+r]*v[c];}g->glBindBuffer(GL_ARRAY_BUFFER,vbo);g->glBufferSubData(GL_ARRAY_BUFFER,0,sizeof(scaled),scaled);
  assert(render(projection,true)==reference);for(float x:{-.4f,-.032f,.032f,.4f}){Matrix moved{};moved[0]=moved[5]=moved[10]=moved[15]=1;moved[12]=x;moved[13]=.2f;moved[14]=.25f;assert(render(rmgxr::camera::Multiply(projection,moved),true)==reference);}
 }
 // Authored fixed NDC depth must not reintroduce near-layer parallax.
 assert(rmgxr::camera::InversePerspective(projection.data(),inverse));
 for(float fixedDepth:{.6f,.7890625f,.95f}){float forced[24];std::copy(vertices,vertices+24,forced);for(unsigned i=0;i<6;++i)forced[i*4+2]=fixedDepth*forced[i*4+3];g->glBindBuffer(GL_ARRAY_BUFFER,vbo);g->glBufferSubData(GL_ARRAY_BUFFER,0,sizeof(forced),forced);
  assert(render(projection,true)==reference);assert(render(projection,false,false)==desktop);bool finiteMoved=false;
  for(float x:{-.4f,-.032f,.032f,.4f}){Matrix moved{};moved[0]=moved[5]=moved[10]=moved[15]=1;moved[12]=x;moved[13]=.2f;moved[14]=.25f;auto eye=rmgxr::camera::Multiply(projection,moved);assert(render(eye,true)==reference);finiteMoved|=render(eye,false)!=reference;}assert(finiteMoved);
 }
 std::cout<<"Fixed-depth GPU PASS: three authored far-depth values, source unchanged, head/IPD invariant, alpha/depth preserved; finite-layer parallax reproduced\n";
 // Exact captured cylindrical camera/model; synthetic original radial panel.
 {
 const Matrix src{0,.081451416f,1.00186157f,.999420166f,0,-2.41282654f,.0338134766f,.0337371826f,-1.81065369f,0,0,0,0,0,-60.0733185f,0};
 const Matrix combined{.736434519f,.0744094253f,.915244341f,.913013995f,0,1.4476738f,-.0202877764f,-.020242f,1.65411127f,-.0331281647f,-.40748018f,-.406487197f,0,48.2565308f,-60.749588f,-.674743652f};
 rmgxr::cylindrical_sky::Frame shell;assert(shell.Read(src,combined));std::array<rmgxr::cylindrical_sky::Point,6>points{};const unsigned ids[6]={0,1,2,2,1,3};
 for(unsigned i=0;i<6;++i){const auto id=ids[i];float a=-.8f+(id%2)*.4f;const float q[4]={180*std::cos(a),-60.f+(id/2)*120.f,180*std::sin(a),1};for(unsigned r=0;r<4;++r){float v=0;for(unsigned c=0;c<4;++c)v+=combined[c*4+r]*q[c];points[i][r]=vertices[i*4+r]=v;}}
 assert(shell.Quad(points));inverse=shell.inverse;g->glBufferData(GL_ARRAY_BUFFER,sizeof(vertices),vertices,GL_STATIC_DRAW);
 const auto skyReference=render(projection,true),sourceReference=render(projection,false,false);bool visible=false,finiteDiff=false;
 for(unsigned i=0;i<skyReference.size();i+=4)visible|=skyReference[i]>80;assert(visible);
 for(float head:{-30.f,-6.4f,0.f,6.4f,30.f})for(float eyeOffset:{-3.2f,3.2f}){Matrix view{};view[0]=view[5]=view[10]=view[15]=1;view[12]=head+eyeOffset;view[13]=4;view[14]=5;auto eye=rmgxr::camera::Multiply(projection,view);assert(render(eye,true)==skyReference);finiteDiff|=render(eye,false)!=skyReference;}
 assert(finiteDiff);Matrix yaw{};yaw[0]=yaw[10]=std::cos(.2f);yaw[2]=-std::sin(.2f);yaw[8]=std::sin(.2f);yaw[5]=yaw[15]=1;assert(render(rmgxr::camera::Multiply(projection,yaw),true)!=skyReference);assert(render(projection,false,false)==sourceReference);
 std::cout<<"Cylindrical sky GPU PASS: captured lens/model + synthetic radial panel through native shader,10head/IPD pairs byte-identical; yaw retained; finite shell parallax reproduced; original source image/depth/alpha retained.\n";
 }
 // Captured camera-cancelled cutscene skies, with a synthetic live panel.
 // The CPU observer test separately proves admission under the32px crop.
 for(const auto&sample:cinematic_fixture::samples){
  assert(rmgxr::camera::InverseCameraProjection(sample.projection.data(),inverse,true));const auto skyView=rmgxr::camera::Multiply(inverse,sample.combined);
  for(unsigned i=0;i<6;++i){const float desired[3]{xy[i][0]*20,xy[i][1]*20,-40};float local[4]{0,0,0,1};for(unsigned c=0;c<3;++c)for(unsigned r=0;r<3;++r)local[c]+=skyView[c*4+r]*(desired[r]-skyView[12+r]);for(unsigned r=0;r<4;++r){vertices[i*4+r]=0;for(unsigned c=0;c<4;++c)vertices[i*4+r]+=sample.combined[c*4+r]*local[c];}}
  g->glBindBuffer(GL_ARRAY_BUFFER,vbo);g->glBufferData(GL_ARRAY_BUFFER,sizeof(vertices),vertices,GL_STATIC_DRAW);const auto skyReference=render(projection,true),sourceReference=render(projection,false,false);assert(skyReference[centre]>80);bool finiteDiff=false;
  for(float head:{-10.f,0.f,10.f})for(float ipd:{-3.2f,3.2f}){Matrix view{};view[0]=view[5]=view[10]=view[15]=1;view[12]=head+ipd;view[13]=4;view[14]=5;const auto eye=rmgxr::camera::Multiply(projection,view);assert(render(eye,true)==skyReference);finiteDiff|=render(eye,false)!=skyReference;}
  assert(finiteDiff);assert(render(projection,false,false)==sourceReference);
 }
 std::cout<<"Cinematic sky GPU PASS: four captured camera/model pairs,24 head/IPD poses retain identical angular pixels and depth; finite-depth fault reproduced, source unchanged\n";

 { // Actual cloud panel clipped completely by the native eye far plane.
  Matrix source={-1.38711548f,-1.86447144f,0.612884521f,0.612442017f,-2.07354736f,1.15240479f,-0.435333252f,-0.435012817f,-0.0790557861f,2.50328064f,0.657455444f,0.656967163f,-914.224365f,-185.656158f,-1789.13037f,-1767.81299f},eye={0.200431f,0.00432918f,0.00611374f,0.00611251f,0.00292775f,0.188184f,0.0289797f,0.0289739f,-0.0479677f,-0.0179125f,-0.218546f,-0.218503f,0.0674241f,-0.0242856f,0.0131216f,0.113109f};assert(rmgxr::camera::InverseCameraProjection(source.data(),inverse,true));
  float captured[]={-697.112427f,22367.6172f,5849.76807f,5865.42578f,12468.9951f,1980.26245f,9268.49609f,9281.67188f,19180.207f,23033.709f,2173.71655f,2192.03247f,12468.9951f,1980.26245f,9268.49609f,9281.67188f,25551.6797f,7165.26562f,2961.02734f,2978.79272f,19180.207f,23033.709f,2173.71655f,2192.03247f};g->glBindBuffer(GL_ARRAY_BUFFER,vbo);g->glBufferData(GL_ARRAY_BUFFER,sizeof(captured),captured,GL_STATIC_DRAW);
  const auto old=render(eye,false),fixed=render(eye,true);unsigned before=0,after=0;for(unsigned i=0;i<129*97;++i){before+=old[i*4]>80;after+=fixed[i*4]>80;}assert(before==0&&after>30);
  for(float shift:{-.2f,0.f,.2f}){auto moved=eye;moved[12]+=shift;moved[13]+=shift*.3f;moved[14]+=shift*.1f;assert(render(moved,true)==fixed);}
  assert(render(eye,false,false)==render(eye,true,false));
  std::cout<<"Captured far fog sky GPU PASS: actual cloud clip +live headset lens reproduce black far clip; angular far-depth path restores pixels, head translation invariant, source callback geometry unchanged\n";
 }

 {unsigned visibleBatches=0;
  for(const auto&r:remote_sky_fixture::rows){assert(rmgxr::camera::InverseCameraProjection(r.p,inverse,true));float clips[24];for(unsigned i=0;i<6;++i)std::copy_n(r.clip[i%r.count],4,clips+i*4);g->glBindBuffer(GL_ARRAY_BUFFER,vbo);g->glBufferData(GL_ARRAY_BUFFER,sizeof(clips),clips,GL_STATIC_DRAW);
   const auto fixed=render(projection,true);bool visible=false;for(unsigned i=0;i<fixed.size();i+=4)visible|=fixed[i]>80;visibleBatches+=visible;
   for(float shift:{-.2f,.2f}){auto moved=projection;moved[12]+=shift;moved[13]+=shift*.3f;moved[14]+=shift*.1f;assert(render(moved,true)==fixed);}
   assert(render(projection,false,false)==render(projection,true,false));
  }
  assert(visibleBatches>5);std::cout<<"Current remote sky GPU PASS: actual sampled clips across cutscene/gameplay, visible batches="<<visibleBatches<<", two head translations byte-identical, original source untouched\n";
 }
 assert(g->glGetError()==GL_NO_ERROR);
 std::cout<<"Scaled DMA angular lens GPU PASS:quarter/half/double-scale environment banks retain angular image, head/IPD invariance, original blend and unchanged depth\n";
 std::cout<<"Environment GPU PASS: actual native vertex wrapper,32 translated head/IPD images identical; finite layer parallax reproduced; yaw retained, half-alpha blend and depth preserved, desktop unchanged\n";
}
