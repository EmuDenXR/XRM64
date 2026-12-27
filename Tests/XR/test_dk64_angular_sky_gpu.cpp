#define main LegacyBackdropFixtureMain
#include "test_shared_backdrop_gpu.cpp"
#undef main
#include "fixtures/sky_surround_views.h"
int main(int argc,char**argv){
 QGuiApplication app(argc,argv);QSurfaceFormat fmt;fmt.setVersion(3,3);fmt.setProfile(QSurfaceFormat::CoreProfile);
 QOffscreenSurface surface;surface.setFormat(fmt);surface.create();QOpenGLContext ctx;ctx.setFormat(fmt);
 assert(ctx.create()&&ctx.makeCurrent(&surface));gpu=ctx.extraFunctions();gpu->initializeOpenGLFunctions();
 _putenv_s("RMG_XR_DIRECT_EYES","1");_putenv_s("RMG_XR_SHARED_2D","1");VI.width=320;VI.height=240;gDP.scissor.ulx=0;gDP.scissor.uly=0;gDP.scissor.lrx=320;gDP.scissor.lry=240;
 GLuint fbo[3],tex[3],vao;gpu->glGenFramebuffers(3,fbo);gpu->glGenTextures(3,tex);gpu->glGenVertexArrays(1,&vao);
 for(unsigned i=0;i<3;++i){gpu->glBindTexture(GL_TEXTURE_2D,tex[i]);gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,kEyeWidth,kEyeHeight,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[i]);gpu->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex[i],0);assert(gpu->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);}
 gEyeFramebuffers[0]={fbo[0],fbo[1]};
 camera::Matrix projection{};projection[0]=projection[5]=1;projection[10]=-1.02;projection[11]=-1;projection[14]=-2.02;
 std::copy(projection.begin(),projection.end(),&gSP.matrix.projection[0][0]);
 camera::Matrix inverse{};assert(camera::InversePerspective(projection.data(),inverse));gSharedLens.Observe(0,inverse);
 QOpenGLShaderProgram program;auto vs=rmgxr::DirectProjectionVertex("#version 330 core\nout vec2 uv;void main(){vec2 xy=vec2(gl_VertexID&1,(gl_VertexID>>1)&1);uv=xy*2.-.5;gl_Position=vec4(xy*4.-2.,0,1);}");
 auto fs=rmgxr::DirectProjectionFragment("#version 330 core\nin vec2 uv;out vec4 color;void main(){color=vec4(uv.x,uv.y,0,1);}");
 assert(program.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str())&&program.addShaderFromSourceCode(QOpenGLShader::Fragment,fs.c_str())&&program.link()&&program.bind());
 rmgxr::uniform_locations::Local().Register(program.programId());std::cerr<<"shader locs "<<program.uniformLocation("uRMGXRDirectProjectionEnabled")<<" "<<program.uniformLocation("uRMGXRDirectClipFromPlane")<<" "<<program.uniformLocation("uRMGXRDirectSourceToNdc")<<" "<<program.uniformLocation("uRMGXRStereoWindow")<<" "<<program.uniformLocation("uRMGXRStereoWindowScissor")<<"\n";
 rmgxr::gradient::Band sky;sky.dk64World=true;float control[2][16]{};for(auto&m:control){m[0]=m[5]=m[10]=m[15]=1;}
 int view=-1;
 const auto draw=[&](bool custom,float sx,float sy,unsigned copies,float tx,bool dk=true){
  rmgxr::backdrop_screen::Set(custom,control,copies,1,sx,sy);overlay::gSharedPhase.Reset();clearPending=false;
  for(unsigned eye=0;eye<2;++eye){gNativeClipFromGameView[eye]=projection;
   if(view>=0){
    const auto& m=BeachEyes[view*2+eye];
    auto& e=gNativeClipFromGameView[eye];
    for(int i=0;i<4;++i){e[i]=m[i];e[i+4]=m[i+4];e[i+8]=-m[i+12];}
   }else if(view==-2)gNativeClipFromGameView[eye][11]=1; // behind the original sky
   gNativeClipFromGameView[eye][12]=tx+(eye?200:-100);gNativeClipFromGameView[eye][13]=tx;gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[eye]);gpu->glDisable(GL_SCISSOR_TEST);gpu->glClearColor(1,0,1,1);gpu->glClear(GL_COLOR_BUFFER_BIT);}
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glViewport(0,0,kEyeWidth,kEyeHeight);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDisable(GL_BLEND);gpu->glBindVertexArray(vao);program.bind();
  rmgxr::inspector::RouteOutcome result;unsigned calls=0;{rmgxr::inspector::ArmRoute(&result,[](void*o,const auto&r){*static_cast<rmgxr::inspector::RouteOutcome*>(o)=r;},1,5);rmgxr::inspector::RouteScope route;rmgxr::inspector::RouteSkyClass({});DrawSharedBackdrop(program.programId(),[&]{++calls;GLint bound=0;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&bound);GLfloat marker[4]{};gpu->glGetUniformfv(program.programId(),program.uniformLocation("uRMGXRStereoWindow"),marker);assert(marker[2]==(dk&&GLuint(bound)!=fbo[2]?2.f:0.f));gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},true,0,dk?&sky:nullptr,false,false,true);}
  std::cerr<<"sky dk="<<dk<<" custom="<<custom<<" copies="<<copies<<" calls="<<calls<<" mask="<<(result.dk64Sky?result.dk64Sky->transform:0)<<" why="<<result.reasons<<" cover="<<unsigned(result.cover[0])<<"\n";
  const auto originalCalls=1+2*(dk&&custom?1+2*copies:1);
  assert(calls==originalCalls+(sky.surround&&gMixedRealityMode==0?1:0));assert(gpu->glGetError()==GL_NO_ERROR);
  std::array<std::vector<unsigned char>,2> pixels;
  for(unsigned eye=0;eye<2;++eye){pixels[eye].resize(kEyeWidth*kEyeHeight*4);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[eye]);gpu->glReadPixels(0,0,kEyeWidth,kEyeHeight,GL_RGBA,GL_UNSIGNED_BYTE,pixels[eye].data());}
  return pixels;
 };
 auto baseline=draw(false,1,1,0,0);assert(baseline==draw(true,1,1,0,0));assert(baseline==draw(true,1,1,0,500));
 auto half=draw(true,.4f,.6f,0,0);auto tiled=draw(true,.4f,.6f,2,0);assert(tiled==draw(true,.4f,.6f,2,500));
 auto big=draw(true,1.5f,1.5f,0,0);assert(big!=baseline&&half!=baseline&&tiled!=half);
 auto pix=[&](const auto& p,unsigned x,unsigned y,unsigned channel){return p[0][(y*kEyeWidth+x)*4+channel];};
 assert(pix(half,2,48,2)==255&&pix(half,64,48,2)==0);
 for(unsigned x=0;x<kEyeWidth;++x)assert(pix(tiled,x,48,2)==0); // copies meet, no exposed gap
 assert(pix(tiled,64,2,2)==255); // vertical original bounds not arbitrarily extended
 const auto nonDk=draw(true,.4f,.6f,2,0,false);assert(nonDk==draw(true,1.5f,1.5f,0,0,false)); // controls ignored by this new route
 // A proved sky must cover both eyes, with no change inside the old aperture.
 auto testSky=[&](float sx,float sy,unsigned copies){
  sky.surround=false;sky.dk64World=true;
  auto ref=draw(true,sx,sy,copies,0);
  sky.surround=true;auto full=draw(true,sx,sy,copies,0);
  unsigned inside=0,overflow=0;
  for(int eye=0;eye<2;++eye)for(size_t i=0;i<full[eye].size();i+=4){
   assert(full[eye][i+2]==0&&full[eye][i+3]==255);
   if(ref[eye][i+2]==0){++inside;for(int j=0;j<4;++j)assert(ref[eye][i+j]==full[eye][i+j]);}
   else ++overflow;
  }
  assert(overflow); // Both wide side/rear captures are entirely outside the original view.
  if(view==6||view==7||view==-2)assert(inside==0);
  else assert(inside>0);
  assert(full==draw(true,sx,sy,copies,500));
  sky.dk64World=false;assert(full==draw(true,sx,sy,copies,0)); // no title-specific flag
  sky.dk64World=true;
  gMixedRealityMode=1;assert(ref==draw(true,sx,sy,copies,0));gMixedRealityMode=0;
 };
 testSky(.45f,.5f,2);
 gDP.scissor.ulx=10;gDP.scissor.uly=10;gDP.scissor.lrx=309;gDP.scissor.lry=229;
 for(view=0;view<5;++view)testSky(1.30812f,1.30812f,0);
 // A horizontal source row is a plane of rays through the eye. In each
 // eye its image must be a line, even beyond 90 degrees of head rotation.
 // Check the rendered green ramp against the independent projected line.
 for(view=5;view<8;++view){
  gDP.scissor.uly=view==5?40:10;gDP.scissor.lry=view==5?199:229;
  const float y0=1-2*gDP.scissor.lry/240.f,y1=1-2*gDP.scissor.uly/240.f;
  for(float row:{.31f,-.15f}){
   sky.horizon=row;
   testSky(1,1,0);
   const auto eyes=draw(true,1,1,0,0);
   const float height=.5f*(y0+y1+row*(y1-y0));
   for(unsigned i=0;i<2;++i){
    const auto&m=BeachEyes[view*2+i];
    const float x=m[12]+m[4]*height,y=m[13]+m[5]*height,w=m[15]+m[7]*height;
    const float a=m[1]*w-m[3]*y,b=m[3]*x-m[0]*w,c=m[0]*y-m[1]*x;
    assert(std::abs(b)>1.e-10f);
    unsigned checked=0;
    for(unsigned col=5;col<kEyeWidth;col+=9){
     const float screenX=(col+.5f)*2/kEyeWidth-1;
     const float line=(-c-a*screenX)/b;
     const int pixel=int((line+1)*.5f*kEyeHeight);
     if(pixel<0||pixel>=int(kEyeHeight))continue;
     const float green=eyes[i][4*(pixel*kEyeWidth+col)+1]/255.f;
     assert(std::abs(2*green-1-height)<.085f);
     ++checked;
    }
    assert(checked>=8);
   }
  }
 }
 sky.horizon=0;
 view=-2;testSky(1,1,0);DestroySkySurround();
 std::cout<<"Surround GPU PASS: five captured eye pairs, rear view, resized copies, unchanged source aperture, translation and MR isolation\n";
 std::cout<<"DK64 angular sky GPU PASS: actual shader, same source aperture/gradient; default unchanged; resize and +/- copies; no gaps at center; head translation invariant; non-DK64 unchanged\n";
}