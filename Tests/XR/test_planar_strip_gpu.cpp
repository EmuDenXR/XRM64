#include "RasterPanoramaFixture.hpp"
int main(int argc,char**argv){
 QGuiApplication app(argc,argv);QSurfaceFormat f;f.setVersion(3,3);f.setProfile(QSurfaceFormat::CoreProfile);QOffscreenSurface surface;surface.setFormat(f);surface.create();QOpenGLContext context;context.setFormat(f);assert(context.create()&&context.makeCurrent(&surface));gpu=context.extraFunctions();gpu->initializeOpenGLFunctions();
 _putenv_s("RMG_XR_DIRECT_EYES","1");_putenv_s("RMG_XR_EXPERIMENTAL_FLAT_REPEAT","1");
 QOpenGLShaderProgram program;auto vs=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aRectPosition;out vec2 pixel;out vec2 vTexCoord0;uniform float phase;void main(){pixel=aRectPosition.xy;vTexCoord0=vec2(pixel.x-10+phase,pixel.y);gl_Position=vec4(pixel/320.0-1.0,0,1);}");
 assert(program.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));assert(program.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nin vec2 pixel;in vec2 vTexCoord0;out vec4 c;void main(){c=vec4(.5+.3*sin(vTexCoord0.x*6.28318530718/32),.4,.7,.5);}"));assert(program.link());
 QOpenGLShaderProgram accurate;
 // Regenerate the accurate wrapper so the private offset targets its one varying.
 const std::string original="#version 330 core\nlayout(location=0)in vec4 aRectPosition;out vec2 pixel;out vec2 vTexCoord;uniform float phase;void main(){pixel=aRectPosition.xy;vTexCoord=vec2(pixel.x-10+phase,pixel.y);gl_Position=vec4(pixel/320.0-1.0,0,1);}";
 auto accurateVs=rmgxr::DirectProjectionVertex(original);
 assert(accurate.addShaderFromSourceCode(QOpenGLShader::Vertex,accurateVs.c_str()));
 assert(accurate.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nin vec2 pixel;in vec2 vTexCoord;out vec4 c;void main(){c=vec4(.5+.3*sin(vTexCoord.x*6.28318530718/32),.4,.7,.5);}"));assert(accurate.link());
 GLuint vao,vbo;gpu->glGenVertexArrays(1,&vao);gpu->glBindVertexArray(vao);gpu->glGenBuffers(1,&vbo);gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,0,nullptr);gpu->glEnableVertexAttribArray(0);
 auto target=[&]{GLuint fb,t;gpu->glGenFramebuffers(1,&fb);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fb);gpu->glGenTextures(1,&t);gpu->glBindTexture(GL_TEXTURE_2D,t);gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,kEyeWidth,kEyeHeight,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);gpu->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,t,0);assert(gpu->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);return fb;};
 const auto source=target();for(auto&t:gEyeFramebuffers[0])t=target();
 auto clear=[&](GLuint fb){gpu->glBindFramebuffer(GL_FRAMEBUFFER,fb);gpu->glDisable(GL_SCISSOR_TEST);gpu->glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);gpu->glClearColor(0,0,0,0);gpu->glClear(GL_COLOR_BUFFER_BIT);};
 auto read=[&](GLuint fb){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fb);std::vector<unsigned char>p(kEyeWidth*kEyeHeight*4);gpu->glReadPixels(0,0,kEyeWidth,kEyeHeight,GL_RGBA,GL_UNSIGNED_BYTE,p.data());return p;};
 VI.width=320;VI.height=240;RDRAMSize=0x7fffff;gDP.colorImage.width=320;gDP.colorImage.size=2;gDP.colorImage.address=0x100000;gDP.depthImageAddress=0x700000;gDP.scissor.ulx=10;gDP.scissor.uly=10;gDP.scissor.lrx=310;gDP.scissor.lry=182;gDP.textureImage.width=32;gDP.textureImage.size=1;gDP.otherMode.cycleType=G_CYC_1CYCLE;gDP.otherMode.depthSource=G_ZS_PIXEL;gRasterPreviousWorld=true;clearPending=false;
 struct V{float x,y,s0,s1=0;};struct P{bool texrect=true,rmgxrCopyPass=false,rmgxrBackdrop=true;V*vertices;unsigned verticesCount=4;rmgxr::raster_panorama::Command rmgxrRasterCommand{};};
 const float tops[]={10,29,10},bottoms[]={43,62,35},bases[]={4,8,12},rates[]={1,.5f,-1};
 // The continuous-field oracle below represents an explicitly wrapping tile.
 gSP.textureTile[0]=&gDP.tiles[0];gSP.textureTile[0]->masks=5;
 unsigned checked=0,frames=0;
 for(unsigned copies:{0u,1u,4u})for(float speed:{0.f,.5f,1.f,2.f}){
  if(copies==0&&speed==1)continue; // default stays on the original unsampled path
  gFlatStripPhases.Reset();
  for(float motion:{0.f,6.f,12.f,18.f,24.f,30.f,36.f}){
   auto& selected=(frames%2)?accurate:program;
   ++gDirectSerial;float plane[2][16]{};for(auto&m:plane){m[0]=.25f;m[5]=.75f;m[10]=m[15]=1;}rmgxr::backdrop_screen::Set(true,plane,copies,speed);
   clear(source);for(auto fb:gEyeFramebuffers[0])clear(fb);unsigned callbacks=0;
   for(unsigned layer=0;layer<3;++layer){
    const float raw=std::fmod(bases[layer]+motion*rates[layer]+64,32.f),top=tops[layer],bottom=bottoms[layer];
    V metadata[]={{10,top,raw},{310,top,raw+300},{10,bottom,raw},{310,bottom,raw+300}};P p;p.vertices=metadata;
    raster_panorama::DrawScope scope(p);gDP.textureImage.address=0x340000+layer*0x3000;gDP.textureImage.format=layer==1?2:4;ObserveDirectRDPBackdrop();assert(raster_panorama::drawTile.command.screenStrip);
    float vertices[]={10,top,0,1,310,top,0,1,10,bottom,0,1,310,bottom,0,1};
    gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,source);gpu->glViewport(0,0,kEyeWidth,kEyeHeight);gpu->glBindVertexArray(vao);gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(vertices),vertices,GL_STREAM_DRAW);assert(selected.bind());selected.setUniformValue("phase",raw);gpu->glEnable(GL_BLEND);gpu->glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);gpu->glDisable(GL_DEPTH_TEST);gpu->glDepthMask(GL_TRUE);gpu->glEnable(GL_SCISSOR_TEST);gpu->glScissor(0,0,kEyeWidth,kEyeHeight);
    assert(DrawFlatRepeat(selected.programId(),[&]{++callbacks;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0));
    GLint restoredFbo=0,restoredBox[4]{};GLboolean restoredDepth=0;
    gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&restoredFbo);gpu->glGetIntegerv(GL_SCISSOR_BOX,restoredBox);gpu->glGetBooleanv(GL_DEPTH_WRITEMASK,&restoredDepth);
    assert(restoredFbo==GLint(source)&&gpu->glIsEnabled(GL_SCISSOR_TEST)&&restoredBox[0]==0&&restoredBox[1]==0&&restoredBox[2]==GLint(kEyeWidth)&&restoredBox[3]==GLint(kEyeHeight)&&restoredDepth);
    GLfloat restored[4]{};gpu->glGetUniformfv(selected.programId(),selected.uniformLocation("uRMGXRBackgroundTexOffset"),restored);for(float v:restored)assert(v==0);
   }
   assert(callbacks==3*2*(2*copies+1));const auto desktop=read(source);for(auto x:desktop)assert(x==0); // eye pass never modifies original source
   for(unsigned eye=0;eye<2;++eye){const auto pixels=read(gEyeFramebuffers[0][eye]);
    for(unsigned y=0;y<kEyeHeight;++y)for(unsigned x=0;x<kEyeWidth;++x){
     const float sx=(2*(x+.5f)/kEyeWidth-1)/.25f,sy=(2*(y+.5f)/kEyeHeight-1)/.75f,px=(sx+1)*160,py=(1-sy)*120;
     float rgb[3]{};bool edge=false;const float limitL=10-copies*300.f,limitR=310+copies*300.f;
     if(px>limitL&&px<limitR)for(unsigned l=0;l<3;++l){
      if(std::abs(py-tops[l])<.2f||std::abs(py-bottoms[l])<.2f){edge=true;break;}
      if(py<tops[l]||py>=bottoms[l])continue;
      const float shift=(1-speed)*motion*rates[l],sourceX=px-std::remainder(shift,32.f),raw=std::fmod(bases[l]+motion*rates[l]+64,32.f);
      // Include the former moving-cut locations in the oracle.
      float src[]={.5f+.3f*std::sin((sourceX-10+raw)*6.28318530718f/32),.4f,.7f};for(unsigned c=0;c<3;++c)rgb[c]=src[c]*.5f+rgb[c]*.5f;
     }
     if(edge)continue;const unsigned at=(y*kEyeWidth+x)*4;
     for(unsigned c=0;c<3;++c)if(std::abs(int(pixels[at+c])-int(std::lround(rgb[c]*255)))>7){std::cerr<<"strip mismatch copies/speed/motion/xy "<<copies<<' '<<speed<<' '<<motion<<' '<<x<<' '<<y<<" got "<<int(pixels[at+c])<<" expected "<<rgb[c]*255<<'\n';return 1;}++checked;
    }
   }++frames;
  }
 }
 // Nonperiodic, clamped artwork must repeat the image, not its edge texels.
 // Independently check a left-to-right image ramp in all three eye planes.
 QOpenGLShaderProgram clamped;
 assert(clamped.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));
 assert(clamped.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nin vec2 vTexCoord0;out vec4 c;void main(){c=vec4(clamp((vTexCoord0.x-4.0)/300.0,0.0,1.0),.4,.7,1);}"));assert(clamped.link());
 gSP.textureTile[0]->clamps=1;
 for(unsigned mask:{0u,5u}){
  gSP.textureTile[0]->masks=mask;++gDirectSerial;
  float planes[2][16]{};for(auto&m:planes){m[0]=.25f;m[5]=.75f;m[10]=m[15]=1;}rmgxr::backdrop_screen::Set(true,planes,1,1);
  for(auto fb:gEyeFramebuffers[0])clear(fb);
  V meta[]={{10,10,4},{310,10,304},{10,43,4},{310,43,304}};P params;params.vertices=meta;
  raster_panorama::DrawScope scope(params);gDP.textureImage.address=0x340000;ObserveDirectRDPBackdrop();
  float vertices[]={10,10,0,1,310,10,0,1,10,43,0,1,310,43,0,1};
  gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,source);gpu->glViewport(0,0,kEyeWidth,kEyeHeight);gpu->glBindVertexArray(vao);gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(vertices),vertices,GL_STREAM_DRAW);
  assert(clamped.bind());clamped.setUniformValue("phase",4.f);gpu->glDisable(GL_BLEND);gpu->glDisable(GL_SCISSOR_TEST);
  assert(DrawFlatRepeat(clamped.programId(),[&]{gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0));
  for(auto fb:gEyeFramebuffers[0]){const auto image=read(fb);
   for(unsigned y=0;y<kEyeHeight;++y)for(unsigned x=0;x<kEyeWidth;++x){
    const float px=((2*(x+.5f)/kEyeWidth-1)/.25f+1)*160,py=(1-(2*(y+.5f)/kEyeHeight-1)/.75f)*120;
    if(px<=-290||px>=610||py<=10.3f||py>=42.7f)continue;
    const float local=px-10-300*std::floor((px-10)/300);if(local<1||local>299)continue;
    assert(std::abs(int(image[(y*kEyeWidth+x)*4])-int(std::lround(local*255/300)))<=3);
   }
  }
 }
 gSP.textureTile[0]->clamps=0;
 std::cout<<"Clamped artwork GPU PASS: complete ramp repeated in both eyes, mask0 and clamp-over-mask5, no edge stretching\n";
 // Default controls retain the original path; mirror period uses tile metadata.
 V metadata[]={{10,10,4},{310,10,304},{10,43,4},{310,43,304}};P p;p.vertices=metadata;
 {raster_panorama::DrawScope scope(p);gSP.textureTile[0]=&gDP.tiles[0];gSP.textureTile[0]->masks=5;gSP.textureTile[0]->mirrors=1;
  ObserveDirectRDPBackdrop();assert(raster_panorama::drawTile.command.phasePeriod==64);gSP.textureTile[0]=nullptr;
  float plane[2][16]{};for(auto&m:plane)m[0]=m[5]=m[10]=m[15]=1;rmgxr::backdrop_screen::Set(true,plane,0,1);
  assert(!DrawFlatRepeat(program.programId(),[]{assert(false);},false,0));
  auto afterDefault=raster_panorama::drawTile;afterDefault.command.wrapPhase+=6;
  assert(gFlatStripPhases.Update(gDirectSerial+1,SharedRomKey(),afterDefault,0)==6);
 }
 DestroyFlatRepeat();assert(gpu->glGetError()==GL_NO_ERROR);
 std::cout<<"Captured planar strip GPU PASS: "<<frames<<" frames, three overlapping I8/CI8 layers, copies0/1/4, speeds0/50/100/200, fast/accurate shaders, continuous source UV at every copy join, independent UV scroll/wrap, natural alpha/order, both eyes, untouched source; "<<checked<<" oracle pixels\n";
}
