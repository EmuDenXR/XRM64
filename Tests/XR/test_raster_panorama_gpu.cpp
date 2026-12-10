#include "RasterPanoramaFixture.hpp"
int main(int argc,char**argv){
 QGuiApplication app(argc,argv);QSurfaceFormat f;f.setVersion(3,3);f.setProfile(QSurfaceFormat::CoreProfile);QOffscreenSurface surface;surface.setFormat(f);surface.create();QOpenGLContext context;context.setFormat(f);assert(context.create()&&context.makeCurrent(&surface));gpu=context.extraFunctions();gpu->initializeOpenGLFunctions();
 _putenv_s("RMG_XR_DIRECT_EYES","1");
 QOpenGLShaderProgram program;auto vertex=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aRectPosition;out vec2 pixel;void main(){pixel=aRectPosition.xy;gl_Position=vec4(aRectPosition.xy/320.0-1.0,0,1);}");
 assert(program.addShaderFromSourceCode(QOpenGLShader::Vertex,vertex.c_str()));assert(program.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nin vec2 pixel;out vec4 fragColor;uniform float scroll,opacity,imageHeight;void main(){float r=.5+.3*sin((pixel.x-12.0+scroll)*6.28318530718/296.0);float g=.2+.6*(pixel.y-20.0)/imageHeight;fragColor=vec4(r,g,.6,opacity);}"));assert(program.link());
 GLuint vao,vbo;gpu->glGenVertexArrays(1,&vao);gpu->glBindVertexArray(vao);gpu->glGenBuffers(1,&vbo);gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,0,nullptr);gpu->glEnableVertexAttribArray(0);
 auto target=[&]{GLuint f,t,d;gpu->glGenFramebuffers(1,&f);gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glGenTextures(1,&t);gpu->glBindTexture(GL_TEXTURE_2D,t);gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,kEyeWidth,kEyeHeight,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);gpu->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,t,0);gpu->glGenRenderbuffers(1,&d);gpu->glBindRenderbuffer(GL_RENDERBUFFER,d);gpu->glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,kEyeWidth,kEyeHeight);gpu->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,d);assert(gpu->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);return f;};
 GLuint source=target();for(auto& t:gEyeFramebuffers[0])t=target();
 auto clear=[&](GLuint t,float z){gpu->glBindFramebuffer(GL_FRAMEBUFFER,t);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);gpu->glClearColor(0,0,0,1);gpu->glClearDepthf(z);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);};
 auto read=[&](GLuint t){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,t);std::vector<unsigned char>b(kEyeWidth*kEyeHeight*4);gpu->glReadPixels(0,0,kEyeWidth,kEyeHeight,GL_RGBA,GL_UNSIGNED_BYTE,b.data());return b;};
 RDRAMSize=0x7fffff;VI.width=320;VI.height=240;gDP.otherMode.cycleType=G_CYC_COPY;gDP.textureImage.format=G_IM_FMT_CI;gDP.textureImage.size=G_IM_SIZ_8b;gDP.textureImage.width=296;gDP.colorImage.width=320;gDP.colorImage.address=0x300000;gDP.depthImageAddress=0x350000;gDP.scissor.lrx=320;gDP.scissor.lry=240;
 camera::Matrix lens{};lens[0]=1/3.05f;lens[5]=1/4.5f;lens[14]=-1;gSharedLens.Observe(0,lens);
 camera::Matrix projection{};projection[0]=projection[5]=1;projection[10]=-1.02f;projection[11]=-1;projection[14]=-2.02f;
 raster_panorama::Command command{true,0x200210,296,204,2,1,0,12,20,296,204,109,0};
 gRasterPreviousWorld=true;clearPending=false;unsigned callbacks=0,views=0,checked=0;
 _putenv_s("RMG_XR_EXPERIMENTAL_RASTER_PANORAMA","0");
 raster_panorama::drawTile={command,{12,20,199,26},true};assert(!DrawRasterPanorama(program.programId(),[&]{++callbacks;},false,0)&&!callbacks&&!gRasterPanoramaProgram);
 _putenv_s("RMG_XR_EXPERIMENTAL_RASTER_PANORAMA","1");
 for(unsigned imageHeight:{200u,204u}){
 const bool manual=imageHeight==200;command.height=imageHeight;command.h=float(imageHeight);command.copy=!manual;
 if(manual){raster_panorama::stream.Reset();for(unsigned frame=0;frame<2;++frame){for(unsigned row=0;row<34;++row)for(unsigned side=0;side<2;++side){float top=20+row*6,bottom=std::min(220.f,top+6);assert(raster_panorama::stream.Observe(0,320,240,0x200210+row*6*296,296,{side?263.f:12.f,top,side?308.f:263.f,bottom}));}raster_panorama::stream.Finish(true,RDRAMSize);}}
 for(float yaw:{-3.14f,-1.57f,0.f,1.57f,3.14f})for(float pitch:{-1.45f,0.f,1.45f})for(float split:{199.f,103.f})for(bool opaque:{false,true}){
  const float shift=split==199?109:205;
  camera::Matrix y{},x{};y[0]=y[10]=std::cos(yaw);y[2]=-std::sin(yaw);y[8]=std::sin(yaw);y[5]=y[15]=1;x[0]=x[15]=1;x[5]=x[10]=std::cos(pitch);x[6]=std::sin(pitch);x[9]=-std::sin(pitch);auto rotation=camera::Multiply(y,x);
  for(unsigned eye=0;eye<2;++eye){gNativeClipFromGameView[eye]=camera::Multiply(projection,rotation);gNativeClipFromGameView[eye][12]+=eye?.03f:-.03f;}
  clear(source,.8f);for(auto t:gEyeFramebuffers[0])clear(t,.35f);
  const unsigned before=callbacks;
  auto render=[&](bool trial){
   for(unsigned row=0;row<34;++row)for(unsigned side=0;side<2;++side){
    float left=side?split:12,right=side?308:split,top=20+row*6,bottom=std::min(20.f+imageHeight,top+6);
    float v[]={left,top,0,1,right,top,0,1,left,bottom,0,1,right,bottom,0,1};
    raster_panorama::drawTile={command,{left,top,right,bottom},true};
    gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,source);gpu->glViewport(0,0,kEyeWidth,kEyeHeight);gpu->glBindVertexArray(vao);gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(v),v,GL_STREAM_DRAW);program.bind();program.setUniformValue("scroll",shift);program.setUniformValue("opacity",opaque?0.f:.5f);program.setUniformValue("imageHeight",float(imageHeight));gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthFunc(GL_LEQUAL);gpu->glDepthMask(GL_TRUE);gpu->glEnable(GL_CULL_FACE);if(opaque)gpu->glDisable(GL_BLEND);else gpu->glEnable(GL_BLEND);gpu->glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
    auto draw=[&]{++callbacks;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);};
    if(trial){gDP.textureImage.address=0x200210+row*6*296;if(manual){ObserveDirectRDPBackdrop();assert(raster_panorama::drawTile.command.inferred);}assert(DrawRasterPanorama(program.programId(),draw,false,0));GLint fbo,buffer;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&fbo);gpu->glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&buffer);GLboolean depth;gpu->glGetBooleanv(GL_DEPTH_WRITEMASK,&depth);assert(fbo==GLint(source)&&buffer==GLint(vbo)&&depth&&gpu->glIsEnabled(GL_DEPTH_TEST)&&gpu->glIsEnabled(GL_CULL_FACE));}
    draw();
   }
  };
  render(true);if(manual)raster_panorama::stream.Finish(true,RDRAMSize);assert(callbacks-before==136);auto desktop=read(source);clear(source,.8f);render(false);assert(read(source)==desktop);
  auto a=read(gEyeFramebuffers[0][0]),b=read(gEyeFramebuffers[0][1]);assert(a==b);
  for(unsigned py=0;py<kEyeHeight;++py)for(unsigned px=0;px<kEyeWidth;++px){
   const float view[]={2*(px+.5f)/kEyeWidth-1,2*(py+.5f)/kEyeHeight-1,-1};float d[3]{};for(unsigned i=0;i<3;++i)for(unsigned j=0;j<3;++j)d[i]+=rotation[i*4+j]*view[j];
   float u=std::atan2(d[0],-d[2])*11/(2*3.14159265359f)+.5f;u-=std::floor(u);
   float sourceY=d[1]/std::max(.000001f,std::hypot(d[0],d[2]))*4.5f;sourceY=std::clamp(sourceY,1-2*(20.f+imageHeight)/240+1.f/240,1-2*20.f/240-1.f/240);
   float pixelY=(1-sourceY)*120;
   const float multiplier=opaque?1.f:.5f;const float expected[]={multiplier*(.5f+.3f*std::sin((u*296+shift)*2*3.14159265359f/296)),multiplier*(.2f+.6f*(pixelY-20)/imageHeight),multiplier*.6f};
   unsigned at=(py*kEyeWidth+px)*4;
   for(unsigned k=0;k<3;++k)if(std::abs(int(a[at+k])-int(std::lround(expected[k]*255)))>3){std::cerr<<"Mismatch pose "<<yaw<<' '<<pitch<<" split "<<split<<" pixel "<<px<<' '<<py<<" channel "<<k<<" got "<<int(a[at+k])<<" expected "<<expected[k]*255<<'\n';return 1;}
   ++checked;
  }
  for(auto t:gEyeFramebuffers[0]){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,t);float z;gpu->glReadPixels(64,48,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&z);assert(std::abs(z-.35f)<.0001f);}++views;
 }
 }
 gRasterPreviousWorld=false;assert(!DrawRasterPanorama(program.programId(),[]{assert(false);},false,0));gRasterPreviousWorld=true;assert(!DrawRasterPanorama(program.programId(),[]{assert(false);},false,2));
 DestroyRasterPanorama();assert(!gRasterPanoramaProgram&&!gRasterPanoramaTexture&&!gRasterPanoramaFbo);assert(gpu->glGetError()==GL_NO_ERROR);
 std::cout<<"Raster panorama GPU PASS: "<<views<<" yaw/pitch/moving-split views, "<<checked<<" independent ray/color samples, direct-RDP stream and S2DEX descriptors, partial final row, no holes or doubled alpha, translation/IPD ignored, depth/GL state/source retained, feature-off and no-world guards\n";
}
