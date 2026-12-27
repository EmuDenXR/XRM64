#define main LegacyBackdropFixtureMain
#include "test_shared_backdrop_gpu.cpp"
#undef main
#include "fixtures/dk64_sky_angles.h"
int main(int argc,char**argv){
 QGuiApplication app(argc,argv);QSurfaceFormat fmt;fmt.setVersion(3,3);fmt.setProfile(QSurfaceFormat::CoreProfile);
 QOffscreenSurface surf;surf.setFormat(fmt);surf.create();QOpenGLContext ctx;ctx.setFormat(fmt);assert(ctx.create()&&ctx.makeCurrent(&surf));gpu=ctx.extraFunctions();gpu->initializeOpenGLFunctions();
 _putenv_s("RMG_XR_DIRECT_EYES","1");
 const std::string vs=rmgxr::DirectProjectionVertex("#version 330 core\nout vec4 vShadeColor; noperspective out vec4 vShadeColorNoperspective;\nvoid main(){vec2 q=vec2(gl_VertexID&1,(gl_VertexID>>1)&1);vec2 p=(q*2.-1.)*vec2(2.,3.);vShadeColor=vec4(.50+.08*p.y,.68+.08*p.y,.98+.005*p.y,1);vShadeColorNoperspective=vShadeColor;gl_Position=vec4(p,0,1);}");
 const std::string fs=rmgxr::DirectProjectionFragment("#version 330 core\nin vec4 vShadeColor;\nnoperspective in vec4 vShadeColorNoperspective;\nout vec4 color;\nvoid main(){lowp vec4 shadeColor = vShadeColorNoperspective; color=shadeColor;}",true,std::getenv("RMG_DK64_TEST_FALLBACK")==nullptr);
 QOpenGLShaderProgram program;assert(program.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str())&&program.addShaderFromSourceCode(QOpenGLShader::Fragment,fs.c_str())&&program.link()&&program.bind());
 GLuint fbo,tex,vao;gpu->glGenFramebuffers(1,&fbo);gpu->glGenTextures(1,&tex);gpu->glGenVertexArrays(1,&vao);gpu->glBindVertexArray(vao);
 gpu->glBindTexture(GL_TEXTURE_2D,tex);gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,kEyeWidth,kEyeHeight,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo);gpu->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex,0);assert(gpu->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
 gpu->glViewport(0,0,kEyeWidth,kEyeHeight);gpu->glDisable(GL_BLEND);gpu->glDisable(GL_DEPTH_TEST);gpu->glDisable(GL_SCISSOR_TEST);
 const auto loc=[&](const char*n){return program.uniformLocation(n);};
 gpu->glUniform1i(loc("uRMGXRDirectProjectionEnabled"),1);const float mapping[]{1,1,0,0};gpu->glUniform4fv(loc("uRMGXRDirectSourceToNdc"),1,mapping);
 const std::array<float,4> aperture{-0.9375f,-0.65833333f,0.93125f,0.66666667f};gpu->glUniform4fv(loc("uRMGXRStereoWindowScissor"),1,aperture.data());
 // At constant W both interpolation paths must reproduce the same
 // gradient and aperture. Avoid implementation-specific RGBA8 dithering.
 gpu->glDisable(GL_DITHER);
 camera::Matrix front{};front[0]=front[5]=front[15]=1;
 gpu->glUniform4fv(loc("uRMGXRDirectClipFromPlane"),4,front.data());
 std::array<std::vector<unsigned char>,2> flatPixels;
 for(unsigned mode=1;mode<=2;++mode){
  const float marker[]{0,0,float(mode),0};gpu->glUniform4fv(loc("uRMGXRStereoWindow"),1,marker);
  gpu->glClearColor(1,0,1,1);gpu->glClear(GL_COLOR_BUFFER_BIT);gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);
  flatPixels[mode-1].resize(kEyeWidth*kEyeHeight*4);gpu->glReadPixels(0,0,kEyeWidth,kEyeHeight,GL_RGBA,GL_UNSIGNED_BYTE,flatPixels[mode-1].data());
 }
 unsigned flatCovered=0, flatTies=0;
 for(unsigned y=0;y<kEyeHeight;++y)for(unsigned x=0;x<kEyeWidth;++x){
  const double sx=2.*(x+.5)/kEyeWidth-1, sy=2.*(y+.5)/kEyeHeight-1;
  const bool inside=sx>aperture[0]&&sx<aperture[2]&&sy>aperture[1]&&sy<aperture[3];
  const auto i=4*(y*kEyeWidth+x);
  const std::array<int,4> expected=inside
   ? std::array<int,4>{int(std::round((.50+.08*sy)*255)),int(std::round((.68+.08*sy)*255)),
                       int(std::round((.98+.005*sy)*255)),255}
   : std::array<int,4>{255,0,255,255};
  flatCovered+=inside;
  for(unsigned c=0;c<4;++c){
   const int a=flatPixels[0][i+c], b=flatPixels[1][i+c];
   // Red at the center row is exactly 127.5 in UNORM8. Mesa can
   // interpolate on opposite sides of the rounding tie at constant W.
   if(inside&&c==0&&2*y+1==kEyeHeight&&(a==127||a==128)&&(b==127||b==128)){
    flatTies+=a!=b;
    continue;
   }
   const int tolerance=inside&&c<3 ? 1 : 0;
   if(a!=b||std::abs(a-expected[c])>tolerance){
    std::cerr<<"Flat sky mismatch at "<<x<<","<<y<<" channel "<<c
             <<": "<<a<<" / "<<b<<", expected "<<expected[c]<<"\n";
    return 1;
   }
  }
 }
 assert(flatCovered>0&&flatCovered<kEyeWidth*kEyeHeight);
 std::cout<<"Flat sky: "<<flatCovered<<" covered, "<<flatTies<<" center-row rounding differences\n";
 unsigned samples=0,bad=0,clipped=0;float maxErr=0; const bool baseline=std::getenv("RMG_DK64_TEST_BASELINE")!=nullptr;
 const float window[]{0,0,baseline?1.f:2.f,0};gpu->glUniform4fv(loc("uRMGXRStereoWindow"),1,window);
 for(const auto& base:CapturedSkyAngles)for(float scale:{.4f,1.f,10.f})for(int copy:{-1,0,1}){
  const auto m=rmgxr::angular_background::Tile(base,{scale,scale},aperture,copy);
  gpu->glUniform4fv(loc("uRMGXRDirectClipFromPlane"),4,m.data());gpu->glClearColor(1,0,1,1);gpu->glClear(GL_COLOR_BUFFER_BIT);gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);
  std::vector<unsigned char> px(kEyeWidth*kEyeHeight*4);gpu->glReadPixels(0,0,kEyeWidth,kEyeHeight,GL_RGBA,GL_UNSIGNED_BYTE,px.data());
  for(unsigned y=0;y<kEyeHeight;++y)for(unsigned x=0;x<kEyeWidth;++x){
   const double X=2.*(x+.5)/kEyeWidth-1,Y=2.*(y+.5)/kEyeHeight-1;
   const double a=m[0]-X*m[3],b=m[4]-X*m[7],c=m[1]-Y*m[3],d=m[5]-Y*m[7],e=X*m[15]-m[12],f=Y*m[15]-m[13],det=a*d-b*c;
   if(std::abs(det)<1e-16)continue;const double sx=(e*d-b*f)/det,sy=(a*f-e*c)/det,w=m[3]*sx+m[7]*sy+m[15];
   const auto i=4*(y*kEyeWidth+x);bool colored=!(px[i]==255&&px[i+1]==0&&px[i+2]==255);
   // Exclude only subpixel boundary neighborhoods to avoid rasterization ties.
   if(std::abs(sx-aperture[0])<.001||std::abs(sx-aperture[2])<.001||std::abs(sy-aperture[1])<.001||std::abs(sy-aperture[3])<.001||std::abs(w)<1e-8)continue;
   const bool inside=w>0&&sx>aperture[0]&&sx<aperture[2]&&sy>aperture[1]&&sy<aperture[3];
   if(!inside){++clipped;if(colored)++bad;continue;}++samples;
   float err=std::max({std::abs(px[i]-float(std::round((.50+.08*sy)*255))),std::abs(px[i+1]-float(std::round((.68+.08*sy)*255))),std::abs(px[i+2]-float(std::round((.98+.005*sy)*255)))});
   maxErr=std::max(maxErr,err);if(!colored||err>2)++bad;
  }
 }
 std::cout<<"DK64 actual captured angle shader: "<<samples<<" covered / "<<clipped<<" clipped pixels; "<<bad<<" mismatches; max channel error "<<maxErr<<"\n";
 assert(samples>10000&&clipped>10000&&gpu->glGetError()==GL_NO_ERROR);
 return bad?1:0;
}