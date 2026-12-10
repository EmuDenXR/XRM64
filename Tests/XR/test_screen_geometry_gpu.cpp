#include <QGuiApplication>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLExtraFunctions>
#include <QOpenGLShaderProgram>
#include <cassert>
#include <iostream>
#include <vector>
#include "RMGXRDirectProjectionShader.h"
#include "RMGXRScreenGeometryMath.h"
#include "RMGXRForcedProjection.h"
namespace camera=rmgxr::camera;
int main(int argc,char**argv){
 QGuiApplication app(argc,argv);QSurfaceFormat fmt;fmt.setVersion(3,3);fmt.setProfile(QSurfaceFormat::CoreProfile);QOffscreenSurface surface;surface.setFormat(fmt);surface.create();QOpenGLContext ctx;ctx.setFormat(fmt);assert(ctx.create()&&ctx.makeCurrent(&surface));auto*f=ctx.extraFunctions();f->initializeOpenGLFunctions();_putenv_s("RMG_XR_DIRECT_EYES","1");
 float scale[]={160,120,511.f/1024},trans[]={160,120,511.f/1024};camera::Matrix raster{};assert(rmgxr::screen_geometry::RasterToClip(scale,trans,raster));
 camera::Matrix lens{};lens[0]=2;lens[5]=8.f/3;lens[10]=-1010.f/990;lens[11]=-1;lens[14]=-20000.f/990;camera::Matrix inverse{};assert(camera::InversePerspective(lens.data(),inverse));
 GLuint target,texture,vao,vbo;f->glGenFramebuffers(1,&target);f->glBindFramebuffer(GL_FRAMEBUFFER,target);f->glGenTextures(1,&texture);f->glBindTexture(GL_TEXTURE_2D,texture);f->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,128,96,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);f->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,texture,0);assert(f->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);GLuint depthBuffer;f->glGenRenderbuffers(1,&depthBuffer);f->glBindRenderbuffer(GL_RENDERBUFFER,depthBuffer);f->glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,128,96);f->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depthBuffer);f->glGenVertexArrays(1,&vao);f->glBindVertexArray(vao);f->glGenBuffers(1,&vbo);f->glBindBuffer(GL_ARRAY_BUFFER,vbo);f->glEnableVertexAttribArray(0);f->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,4*sizeof(float),nullptr);f->glViewport(0,0,128,96);f->glEnable(GL_DEPTH_TEST);f->glDepthFunc(GL_ALWAYS);f->glDepthMask(GL_TRUE);f->glDisable(GL_CULL_FACE);
 for(const char*attr:{"aPosition","aRectPosition"}){
  QOpenGLShaderProgram p;std::string original="#version 330 core\nlayout(location=0)in vec4 "+std::string(attr)+";void main(){gl_Position=vec4("+attr+".xy/320.0-1.0,"+attr+".z,1);}";
  auto shader=rmgxr::DirectProjectionVertex(original);assert(p.addShaderFromSourceCode(QOpenGLShader::Vertex,shader.c_str()));assert(p.addShaderFromSourceCode(QOpenGLShader::Fragment,rmgxr::DirectProjectionFragment("#version 330 core\nfloat writeDepth();\nfloat writeDepth(){return .91;}\nout vec4 c;void main(){c=vec4(1,0,0,1);gl_FragDepth=writeDepth();}").c_str()));assert(p.link()&&p.bind());
  auto sample=[&](float distance,float shift,bool nativeDepth=true,bool stalePlane=false){float ndc=-lens[10]+lens[14]/distance;float depth=ndc*scale[2]+trans[2];float vertices[]={140,100,depth,1,180,100,depth,1,140,140,depth,1,180,140,depth,1};f->glBufferData(GL_ARRAY_BUFFER,sizeof(vertices),vertices,GL_STREAM_DRAW);
   auto eye=lens;eye[12]=-lens[0]*shift;auto m=camera::Multiply(eye,camera::Multiply(inverse,raster));camera::Matrix id{};id[0]=id[5]=id[10]=id[15]=1;float source[]={1,1,0,0};if(stalePlane){id.fill(0);id[0]=77;id[5]=-55;id[12]=200;id[15]=1;source[0]=-100;source[1]=20;source[2]=50;source[3]=-60;}
   f->glUniform4fv(p.uniformLocation("uRMGXRDirectClipFromPlane"),4,id.data());f->glUniform4fv(p.uniformLocation("uRMGXRDirectSourceToNdc"),1,source);f->glUniform1i(p.uniformLocation("uRMGXRDirectProjectionEnabled"),1);f->glUniform1i(p.uniformLocation("uRMGXRNativeCameraEnabled"),1);f->glUniform1i(p.uniformLocation("uRMGXRScreenDepth"),nativeDepth?1:0);f->glUniform4fv(p.uniformLocation("uRMGXRNativeClipFromGameClip"),4,m.data());f->glClearColor(0,0,0,0);f->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);f->glDrawArrays(GL_TRIANGLE_STRIP,0,4);
   std::vector<unsigned char>pixels(128*96*4);f->glReadPixels(0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());double sum=0,count=0,ysum=0;for(int y=0;y<96;++y)for(int x=0;x<128;++x)if(pixels[(y*128+x)*4]>200){sum+=x;ysum+=y;++count;}assert(count>60&&std::abs(ysum/count-47.5)<1);float storedDepth=0;f->glReadPixels(int(sum/count),int(ysum/count),1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&storedDepth);assert(std::abs(storedDepth-(nativeDepth?(ndc*.5f+.5f):.91f))<.0001f);return sum/count;
  };
  const double near0=sample(50,0),nearL=sample(50,-5),nearR=sample(50,5),farL=sample(200,-5),farR=sample(200,5);assert(std::abs(near0-63.5)<1);assert(nearL>near0&&nearR<near0);assert(nearL-nearR>3*(farL-farR));sample(50,0,false); // original primitive depth retained after opt-out
  assert(std::abs(sample(50,0,true,true)-near0)<.01);assert(std::abs(sample(50,-5,true,true)-nearL)<.01);assert(std::abs(sample(200,5,true,true)-farR)<.01);
 }
 // DMA affine offsets plus a projective anchor through the production
 // native raw-attribute wrapper, including authored w+1 billboard behavior.
 {
  QOpenGLShaderProgram p;const auto vertex=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;void main(){gl_Position=aPosition;}");
  assert(p.addShaderFromSourceCode(QOpenGLShader::Vertex,vertex.c_str()));assert(p.addShaderFromSourceCode(QOpenGLShader::Fragment,rmgxr::DirectProjectionFragment("#version 330 core\nfloat writeDepth();float writeDepth(){return .91;}out vec4 c;void main(){c=vec4(1,0,0,1);gl_FragDepth=writeDepth();}").c_str()));assert(p.link()&&p.bind());
  camera::Matrix id{};id[0]=id[5]=id[10]=id[15]=1;auto affine=id;affine[0]=3;affine[5]=4;affine[10]=3;
  camera::ForcedProjection cache;camera::Matrix recovered{};assert(cache.ResolveDma(id.data(),lens.data(),lens.data(),true,false,1,recovered));
  auto render=[&](float distance,float shift){
   const float z=-lens[10]*distance+lens[14],w=distance+1;
   assert(cache.ResolveDma(id.data(),affine.data(),affine.data(),true,false,1,recovered,true,z,distance));
   const float data[]={-20,-15,z,w,20,-15,z,w,-20,15,z,w,20,15,z,w};f->glBufferData(GL_ARRAY_BUFFER,sizeof(data),data,GL_STREAM_DRAW);
   auto eye=lens;eye[12]=-lens[0]*shift;const auto m=camera::Multiply(eye,recovered);
   const float mapping[]={1,1,0,0};f->glUniform4fv(p.uniformLocation("uRMGXRDirectSourceToNdc"),1,mapping);f->glUniform4fv(p.uniformLocation("uRMGXRDirectClipFromPlane"),4,id.data());
   f->glUniform1i(p.uniformLocation("uRMGXRDirectProjectionEnabled"),1);f->glUniform1i(p.uniformLocation("uRMGXRNativeCameraEnabled"),1);f->glUniform1i(p.uniformLocation("uRMGXRScreenDepth"),1);f->glUniform4fv(p.uniformLocation("uRMGXRNativeClipFromGameClip"),4,m.data());
   f->glClearColor(0,0,0,0);f->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);f->glDrawArrays(GL_TRIANGLE_STRIP,0,4);
   std::vector<unsigned char>px(128*96*4);f->glReadPixels(0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,px.data());double sum=0,n=0,sy=0;
   for(int y=0;y<96;++y)for(int x=0;x<128;++x)if(px[(y*128+x)*4]>200){sum+=x;sy+=y;++n;}
   assert(n>10&&std::abs(sy/n-47.5)<1);float d=0;f->glReadPixels(int(sum/n),int(sy/n),1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&d);assert(std::abs(d-(z/w*.5f+.5f))<.0001f);return sum/n;
  };
  const auto center=render(100,0),nearL=render(100,-5),nearR=render(100,5),farL=render(400,-5),farR=render(400,5);
  assert(std::abs(center-63.5)<1&&nearL>center&&nearR<center&&nearL-nearR>2*(farL-farR));
  std::cout<<"DMA world billboard GPU PASS: verified anchor with affine local offsets, authored w+1 clip coordinates, both-eye near/far parallax and original native depth retained\n";
 }
 {
  // Captured cinematic camera seed with norm0.99820567 must reach native eyes.
  const camera::Matrix seed{-.212890625f,-.505661011f,-.930709839f,-.929458618f,0,1.65470886f,-.299484253f,-.299072266f,-.953414917f,.112915039f,.207824707f,.207550049f,0,.0000152587891f,-20.0133362f,0};
  camera::Matrix id{},recovered{};id[0]=id[5]=id[10]=id[15]=1;camera::ForcedProjection cache;assert(cache.ResolveDma(id.data(),seed.data(),seed.data(),true,false,1,recovered));
  QOpenGLShaderProgram p;const auto vertex=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;void main(){gl_Position=aPosition;}");
  assert(p.addShaderFromSourceCode(QOpenGLShader::Vertex,vertex.c_str()));assert(p.addShaderFromSourceCode(QOpenGLShader::Fragment,rmgxr::DirectProjectionFragment("#version 330 core\nfloat writeDepth();float writeDepth(){return .91;}out vec4 c;void main(){c=vec4(1,0,0,1);gl_FragDepth=writeDepth();}").c_str()));assert(p.link()&&p.bind());
  double norm=0,zw=0;for(unsigned c=0;c<3;++c){norm+=double(seed[c*4+3])*seed[c*4+3];zw+=double(seed[c*4+2])*seed[c*4+3];}const double a=-zw/norm,b=seed[14]+a*seed[15];
  std::vector<unsigned char>flat;
  auto render=[&](float distance,float shift,bool native){
   const float z=float(-a*distance+b),data[]{-20,-15,z,distance,20,-15,z,distance,-20,15,z,distance,20,15,z,distance};f->glBufferData(GL_ARRAY_BUFFER,sizeof(data),data,GL_STREAM_DRAW);
   auto eye=lens;eye[12]=-lens[0]*shift;const auto m=camera::Multiply(eye,recovered);const float mapping[]{1,1,0,0};
   f->glUniform4fv(p.uniformLocation("uRMGXRDirectSourceToNdc"),1,mapping);f->glUniform4fv(p.uniformLocation("uRMGXRDirectClipFromPlane"),4,id.data());f->glUniform1i(p.uniformLocation("uRMGXRDirectProjectionEnabled"),native?1:0);f->glUniform1i(p.uniformLocation("uRMGXRNativeCameraEnabled"),native?1:0);f->glUniform1i(p.uniformLocation("uRMGXRScreenDepth"),native?1:0);f->glUniform4fv(p.uniformLocation("uRMGXRNativeClipFromGameClip"),4,m.data());
   f->glClearColor(0,0,0,0);f->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);f->glDrawArrays(GL_TRIANGLE_STRIP,0,4);std::vector<unsigned char>px(128*96*4);f->glReadPixels(0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,px.data());double sum=0,sy=0,n=0;for(int y=0;y<96;++y)for(int x=0;x<128;++x)if(px[(y*128+x)*4]>200){sum+=x;sy+=y;++n;}assert(n>10);
   if(native){float depth=0;f->glReadPixels(int(sum/n),int(sy/n),1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depth);const float clipZ=m[10]*z+m[14]*distance,clipW=m[11]*z+m[15]*distance;assert(std::abs(depth-(clipZ/clipW*.5f+.5f))<.0001f);}
   else{if(flat.empty())flat=px;else assert(flat==px);}return sum/n;
  };
  const auto nearL=render(100,-5,true),nearR=render(100,5,true),farL=render(400,-5,true),farR=render(400,5,true);assert(nearL>nearR&&farL>farR&&nearL-nearR>2*(farL-farR));render(100,-5,false);render(100,5,false);
  double previousCenter=0;
  for(float gain:{.998f,1.f,1.001f,1.003f}){auto moving=seed;for(unsigned c=0;c<3;++c)for(unsigned r=0;r<4;++r)moving[c*4+r]*=gain;cache.EndFrame();assert(cache.ResolveDma(id.data(),moving.data(),moving.data(),true,false,1,recovered));const auto left=render(100,-5,true),right=render(100,5,true);assert(left>right);const auto center=(left+right)*.5;if(previousCenter)assert(std::abs(center-previousCenter)<1.5);previousCenter=center;}
  std::cout<<"Encoded camera drift GPU PASS: captured cinematic0.99820567 seed reaches both native eyes across4 source-epoch norm variations, correct near/far stereo disparity and depth; original flat pixels independent of eye transform\n";
 }
 {
  const camera::Matrix captured{-0.87007302f,0.447910398f,0.865722418f,0.857116699f,0.f,2.35953259f,-0.213687271f,-0.21156311f,1.5878861f,0.245413199f,0.474365681f,0.469650269f,-1047.48376f,-103.372002f,-453.144104f,-436.699219f};
  camera::Matrix world{};assert(camera::InverseCameraProjection(captured.data(),world,true));
  QOpenGLShaderProgram sprite;const auto vertex=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aRectPosition;void main(){gl_Position=vec4(aRectPosition.xy/320.-1.,aRectPosition.z,1);}");
  assert(sprite.addShaderFromSourceCode(QOpenGLShader::Vertex,vertex.c_str()));assert(sprite.addShaderFromSourceCode(QOpenGLShader::Fragment,rmgxr::DirectProjectionFragment("#version 330 core\nfloat writeDepth();float writeDepth(){return .946777344;}out vec4 c;void main(){c=vec4(1,0,0,1);gl_FragDepth=writeDepth();}").c_str()));assert(sprite.link()&&sprite.bind());
  const float z=.946777344f,verts[]={130.5f,65,z,1,167.75f,65,z,1,130.5f,108.25f,z,1,167.75f,108.25f,z,1};f->glBufferData(GL_ARRAY_BUFFER,sizeof(verts),verts,GL_STREAM_DRAW);
  const float source[]{1,1,0,0};camera::Matrix id{};id[0]=id[5]=id[10]=id[15]=1;
  f->glUniform4fv(sprite.uniformLocation("uRMGXRDirectSourceToNdc"),1,source);f->glUniform4fv(sprite.uniformLocation("uRMGXRDirectClipFromPlane"),4,id.data());f->glUniform1i(sprite.uniformLocation("uRMGXRDirectProjectionEnabled"),1);f->glUniform1i(sprite.uniformLocation("uRMGXRNativeCameraEnabled"),1);f->glUniform1i(sprite.uniformLocation("uRMGXRScreenDepth"),1);
  camera::Matrix sourceLens{};sourceLens[0]=1.81065369f;sourceLens[5]=2.41419983f;sourceLens[10]=-1.01004028f;sourceLens[11]=-1;sourceLens[14]=-12.0602875f;
  double centres[3]{};unsigned sample=0;
  for(float eyeShift:{-5.f,0.f,5.f}){
   auto eye=sourceLens;eye[12]+=eyeShift;const auto transform=camera::Multiply(eye,camera::Multiply(world,raster));f->glUniform4fv(sprite.uniformLocation("uRMGXRNativeClipFromGameClip"),4,transform.data());
   f->glClearColor(0,0,0,0);f->glClearDepthf(1);f->glDepthFunc(GL_LESS);f->glDepthMask(GL_TRUE);f->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);f->glDrawArrays(GL_TRIANGLE_STRIP,0,4);
   std::vector<unsigned char>pixels(128*96*4);f->glReadPixels(0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());double xSum=0,ySum=0,n=0;
   for(int y=0;y<96;++y)for(int x=0;x<128;++x)if(pixels[(y*128+x)*4]>200){xSum+=x;ySum+=y;++n;}assert(n>20);centres[sample++]=xSum/n;
   float depth=0;f->glReadPixels(int(xSum/n),int(ySum/n),1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depth);const float expected=(z-scale[2])/scale[2]*.5f+.5f;assert(std::abs(depth-expected)<.0001f);
  }
  assert(centres[0]<centres[1]&&centres[1]<centres[2]);assert(std::abs(centres[1]-59.1)<1);
  assert(f->glGetError()==GL_NO_ERROR);std::cout<<"Captured primitive-depth NPC GPU PASS: world-baked reflected camera, source raster anchor retained, both-eye disparity, actual native depth and no HUD flattening\n";
 }
 {
  camera::Matrix sourceP{2.80604553f,0,0,0,0,3.73204041f,0,0,0,0,-1.03173828f,-1,0,0,-130.031754f,0},inv{},plane{};
  assert(camera::InversePerspective(sourceP.data(),inv));const float clipDepth=332.187012f/448;
  assert(rmgxr::screen_geometry::RasterPlaneAtDepth(scale,trans,clipDepth,plane));
  QOpenGLShaderProgram platform;auto vs=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aRectPosition;void main(){gl_Position=vec4(aRectPosition.xy/320.-1.,aRectPosition.z,1);}");
  assert(platform.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));assert(platform.addShaderFromSourceCode(QOpenGLShader::Fragment,rmgxr::DirectProjectionFragment("#version 330 core\nfloat writeDepth(){return 0.;}out vec4 c;void main(){c=vec4(1,0,0,1);gl_FragDepth=writeDepth();}").c_str()));assert(platform.link()&&platform.bind());
  camera::Matrix identity{};identity[0]=identity[5]=identity[10]=identity[15]=1;const float mapping[]={1,1,0,0};
  f->glUniform4fv(platform.uniformLocation("uRMGXRDirectSourceToNdc"),1,mapping);f->glUniform4fv(platform.uniformLocation("uRMGXRDirectClipFromPlane"),4,identity.data());f->glUniform1i(platform.uniformLocation("uRMGXRDirectProjectionEnabled"),1);f->glUniform1i(platform.uniformLocation("uRMGXRNativeCameraEnabled"),1);f->glUniform1i(platform.uniformLocation("uRMGXRScreenDepth"),1);
  for(float shift:{-5.f,0.f,5.f}){auto eye=sourceP;eye[12]-=sourceP[0]*shift;
   double centers[2]{};for(unsigned kind=0;kind<2;++kind){float verts[16]{};for(unsigned i=0;i<4;++i){const float x=(i&1)?145:113,y=(i&2)?157:133;verts[4*i]=kind?(x/160-1)*448:x;verts[4*i+1]=kind?(1-y/120)*448:y;verts[4*i+2]=kind?332.187012f:0.f;verts[4*i+3]=kind?448:1;}
    const auto m=camera::Multiply(eye,kind?inv:camera::Multiply(inv,plane));f->glUniform4fv(platform.uniformLocation("uRMGXRNativeClipFromGameClip"),4,m.data());f->glBufferData(GL_ARRAY_BUFFER,sizeof(verts),verts,GL_STREAM_DRAW);f->glClearColor(0,0,0,0);f->glClearDepthf(1);f->glDepthFunc(GL_LESS);f->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);f->glDrawArrays(GL_TRIANGLE_STRIP,0,4);
    std::vector<unsigned char>px(128*96*4);f->glReadPixels(0,0,128,96,GL_RGBA,GL_UNSIGNED_BYTE,px.data());double sx=0,sy=0,n=0;for(int y=0;y<96;++y)for(int x=0;x<128;++x)if(px[(y*128+x)*4]>200){sx+=x;sy+=y;++n;}assert(n>10);centers[kind]=sx/n;float depth;f->glReadPixels(int(sx/n),int(sy/n),1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depth);assert(std::abs(depth-(clipDepth*.5f+.5f))<.0001f);
   }assert(std::abs(centers[0]-centers[1])<.1);
  }
  std::cout<<"Sprite platform plane GPU PASS: captured113,133..145,157 rectangle exactly matches native character plane W448/Z332.187 at three eye positions and actual depth; source rawZ ignored only for native raster transform\n";
 }
 assert(f->glGetError()==GL_NO_ERROR);std::cout<<"Production native shader screen geometry GPU PASS: S2DEX triangle and RDP rect raw attributes, original 320x240 viewport with 236 cropped VI, reconstructed native depth, symmetric same-tick eyes, correct near/far translation parallax and Y orientation\n";
}
