#include "RasterPanoramaFixture.hpp"
#include <QImage>
int main(int argc,char**argv){
 QGuiApplication app(argc,argv);QSurfaceFormat f;f.setVersion(3,3);f.setProfile(QSurfaceFormat::CoreProfile);QOffscreenSurface surface;surface.setFormat(f);surface.create();QOpenGLContext context;context.setFormat(f);assert(context.create()&&context.makeCurrent(&surface));gpu=context.extraFunctions();gpu->initializeOpenGLFunctions();
 _putenv_s("RMG_XR_DIRECT_EYES","1");_putenv_s("RMG_XR_EXPERIMENTAL_RASTER_PANORAMA","0");_putenv_s("RMG_XR_EXPERIMENTAL_FLAT_REPEAT","0");
 QOpenGLShaderProgram program;auto vertex=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aRectPosition;out vec2 pixel;void main(){pixel=aRectPosition.xy;gl_Position=vec4(aRectPosition.xy/320.0-1.0,0,1);}");
 assert(program.addShaderFromSourceCode(QOpenGLShader::Vertex,vertex.c_str()));assert(program.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nin vec2 pixel;out vec4 fragColor;uniform float scroll,opacity;void main(){float r=.5+.3*sin((pixel.x-12.0+scroll)*6.28318530718/296.0);float g=.2+.6*(pixel.y-20.0)/200.0;fragColor=vec4(r,g,.6,opacity);}"));assert(program.link());
 GLuint vao,vbo;gpu->glGenVertexArrays(1,&vao);gpu->glBindVertexArray(vao);gpu->glGenBuffers(1,&vbo);gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,0,nullptr);gpu->glEnableVertexAttribArray(0);
 auto target=[&]{GLuint fb,t,d;gpu->glGenFramebuffers(1,&fb);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fb);gpu->glGenTextures(1,&t);gpu->glBindTexture(GL_TEXTURE_2D,t);gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,kEyeWidth,kEyeHeight,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);gpu->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,t,0);gpu->glGenRenderbuffers(1,&d);gpu->glBindRenderbuffer(GL_RENDERBUFFER,d);gpu->glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,kEyeWidth,kEyeHeight);gpu->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,d);assert(gpu->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);return fb;};
 const GLuint source=target();for(auto&t:gEyeFramebuffers[0])t=target();
 auto clear=[&](GLuint t,float z){gpu->glBindFramebuffer(GL_FRAMEBUFFER,t);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);gpu->glClearColor(0,0,0,1);gpu->glClearDepthf(z);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);};
 auto read=[&](GLuint t){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,t);std::vector<unsigned char>b(kEyeWidth*kEyeHeight*4);gpu->glReadPixels(0,0,kEyeWidth,kEyeHeight,GL_RGBA,GL_UNSIGNED_BYTE,b.data());return b;};
 VI.width=320;VI.height=240;RDRAMSize=0x7fffff;gDP.otherMode.cycleType=G_CYC_COPY;gDP.textureImage.format=G_IM_FMT_CI;gDP.textureImage.size=G_IM_SIZ_8b;gDP.textureImage.width=296;gDP.colorImage.width=320;gDP.colorImage.address=0x300000;gDP.depthImageAddress=0x350000;gDP.scissor.lrx=320;gDP.scissor.lry=240;gRasterPreviousWorld=true;clearPending=false;
 unsigned callbacks=0,views=0,checked=0,edgeSamples=0;
 raster_panorama::Command valid{true,0x200210,296,200,2,1,0,12,20,296,200,0,0,true};
 raster_panorama::drawTile={valid,{12,20,263,26},true};float initial[2][16]{};for(auto&m:initial)m[0]=m[5]=m[10]=m[15]=1;rmgxr::backdrop_screen::Set(true,initial);
 assert(!DrawFlatRepeat(program.programId(),[&]{++callbacks;},false,0)&&!callbacks&&!gFlatRepeatProgram&&!ensures);
 _putenv_s("RMG_XR_EXPERIMENTAL_FLAT_REPEAT","1");
 // Prime the actual direct-RDP learner with two matching complete source frames.
 for(unsigned frame=0;frame<2;++frame){for(unsigned row=0;row<34;++row)for(unsigned side=0;side<2;++side){float top=20+row*6,bottom=std::min(220.f,top+6);assert(raster_panorama::stream.Observe(0,320,240,0x200210+row*6*296,296,{side?263.f:12.f,top,side?308.f:263.f,bottom}));}raster_panorama::stream.Finish(true,RDRAMSize);}
 camera::Matrix projection{};projection[0]=projection[5]=1;projection[10]=-1.02f;projection[11]=-1;projection[14]=-2.02f;
 auto renderFrame=[&](bool trial,float phase,float split,bool opaque){for(unsigned row=0;row<34;++row)for(unsigned side=0;side<2;++side){
   const float left=side?split:12,right=side?308:split,top=20+row*6,bottom=std::min(220.f,top+6);if(right<=left)continue;float vertices[]={left,top,0,1,right,top,0,1,left,bottom,0,1,right,bottom,0,1};raster_panorama::drawTile={{},{left,top,right,bottom},true};
   gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,source);gpu->glViewport(0,0,kEyeWidth,kEyeHeight);gpu->glBindVertexArray(vao);gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(vertices),vertices,GL_STREAM_DRAW);program.bind();program.setUniformValue("scroll",phase);program.setUniformValue("opacity",opaque?0.f:.5f);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthFunc(GL_LEQUAL);gpu->glDepthMask(GL_TRUE);gpu->glEnable(GL_CULL_FACE);if(opaque)gpu->glDisable(GL_BLEND);else gpu->glEnable(GL_BLEND);gpu->glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
   auto draw=[&]{++callbacks;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);};
   if(trial){gDP.textureImage.address=0x200210+row*6*296;ObserveDirectRDPBackdrop();assert(raster_panorama::drawTile.command.inferred&&DrawFlatRepeat(program.programId(),draw,false,0));GLint fb,buffer;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&fb);gpu->glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&buffer);GLboolean depth;gpu->glGetBooleanv(GL_DEPTH_WRITEMASK,&depth);assert(fb==GLint(source)&&buffer==GLint(vbo)&&depth&&gpu->glIsEnabled(GL_CULL_FACE)&&gpu->glIsEnabled(GL_DEPTH_TEST));}
   draw();
  }};
 for(bool custom:{true,false})for(float width:{4.f,6.f})for(float distance:{3.f,5.f})for(float yaw:{0.f,-.6f,.6f})for(float pitch:{0.f,-.4f,.4f})for(float split:{199.f,103.f})for(bool opaque:{false,true}){
  const float phase=split==199?109:205,cy=std::cos(yaw),sy=std::sin(yaw),cp=std::cos(pitch),sp=std::sin(pitch);
  camera::Matrix rotation{cy,0,-sy,0,sy*sp,cp,cy*sp,0,sy*cp,-sp,cy*cp,0,0,0,0,1};
  std::array<std::array<float,3>,2>origins{};float clips[2][16]{};
  for(unsigned e=0;e<2;++e){const float ipd=e?.032f:-.032f;origins[e]={.7f+ipd*cy,.25f,.1f-ipd*sy};camera::Matrix view{};
   for(unsigned c=0;c<3;++c)for(unsigned r=0;r<3;++r)view[c*4+r]=rotation[r*4+c];view[15]=1;
   for(unsigned r=0;r<3;++r)view[12+r]=-(view[r]*origins[e][0]+view[4+r]*origins[e][1]+view[8+r]*origins[e][2]);
   camera::Matrix plane{};plane[0]=width*.5f;plane[5]=width*.375f;plane[14]=-distance;plane[15]=1;auto m=camera::Multiply(projection,camera::Multiply(view,plane));std::copy(m.begin(),m.end(),clips[e]);
   gNativeClipFromGameView[e]=camera::Multiply(projection,view);
   if(!custom){origins[e]={0,0,0};plane[0]=width/(2*distance);plane[5]=width*.375f/distance;plane[14]=-1;plane[15]=0;auto n=camera::Multiply(gNativeClipFromGameView[e],plane);std::copy(n.begin(),n.end(),clips[e]);}
  }
  camera::Matrix inverse{};inverse[0]=width/(2*distance);inverse[5]=width*.375f/distance;inverse[14]=-1;gSharedLens.Observe(0,inverse);
  rmgxr::backdrop_screen::Set(custom,clips,4);assert(rmgxr::backdrop_screen::current.enabled==custom);clear(source,.8f);for(auto t:gEyeFramebuffers[0])clear(t,.35f);
  const unsigned before=callbacks;
  auto render=[&](bool trial){renderFrame(trial,phase,split,opaque);};
  render(true);raster_panorama::stream.Finish(true,RDRAMSize);assert(callbacks-before==136);const auto desktop=read(source);clear(source,.8f);render(false);assert(read(source)==desktop);
  for(unsigned e=0;e<2;++e){const auto pixels=read(gEyeFramebuffers[0][e]);for(unsigned y=0;y<kEyeHeight;++y)for(unsigned x=0;x<kEyeWidth;++x){
   // Independent camera ray -> intersection with the physical plane z=-distance.
   const float nx=2*(x+.5f)/kEyeWidth-1,ny=2*(y+.5f)/kEyeHeight-1;
   const float ry=cp*ny+sp,rz=sp*ny-cp,dx=cy*nx+sy*rz,dy=ry,dz=-sy*nx+cy*rz;
   const float t=(-distance-origins[e][2])/dz,sx=(origins[e][0]+t*dx)/(width*.5f),yy=(origins[e][1]+t*dy)/(width*.375f);
   // GL quantizes outer triangle edges to subpixels. Allow only a 1/64-pixel
   // band at the four outer image boundaries, never at internal row/copy seams.
   auto edgeDistance=[&](float ax,float ay,float bx,float by){
    auto project=[&](float x,float y){const auto&m=clips[e];return std::array<float,3>{m[0]*x+m[4]*y+m[12],m[1]*x+m[5]*y+m[13],m[3]*x+m[7]*y+m[15]};};
    const auto a=project(ax,ay),b=project(bx,by);const float lx=a[1]*b[2]-a[2]*b[1],ly=a[2]*b[0]-a[0]*b[2],lz=a[0]*b[1]-a[1]*b[0];
    return std::abs(lx*nx+ly*ny+lz)/std::hypot(lx*2/kEyeWidth,ly*2/kEyeHeight);
   };
   if(edgeDistance(-1,.8333333333f,1,.8333333333f)<1.f/64||edgeDistance(-1,-.8333333333f,1,-.8333333333f)<1.f/64||edgeDistance(-8.325f,-1,-8.325f,1)<1.f/64||edgeDistance(8.325f,-1,8.325f,1)<1.f/64){++edgeSamples;continue;}
   const float period=(sx+.925f)/1.85f,copy=std::floor(period),u=period-copy,py=(1-yy)*120;
   const bool inside=t>0&&copy>=-4&&copy<=4&&py>=20&&py<220;float expected[3]{};
   if(inside){const float alpha=opaque?1.f:.5f;expected[0]=alpha*(.5f+.3f*std::sin((u*296+phase)*6.28318530718f/296));expected[1]=alpha*(.2f+.6f*(py-20)/200);expected[2]=alpha*.6f;}
   const unsigned at=(y*kEyeWidth+x)*4;for(unsigned c=0;c<3;++c)if(std::abs(int(pixels[at+c])-int(std::lround(expected[c]*255)))>3){std::cerr<<"Flat mismatch width/distance/yaw/pitch/split/opaque/eye/xy "<<width<<' '<<distance<<' '<<yaw<<' '<<pitch<<' '<<split<<' '<<opaque<<' '<<e<<' '<<x<<' '<<y<<" got "<<int(pixels[at+c])<<" expected "<<expected[c]*255<<" source "<<sx<<' '<<yy<<'\n';return 1;}++checked;
  }
   gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,gEyeFramebuffers[0][e]);float z;gpu->glReadPixels(64,48,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&z);assert(std::abs(z-.35f)<.0001f);
   if(custom&&width==4&&distance==3&&yaw==0&&pitch==0&&split==199&&opaque&&e==0)QImage(pixels.data(),kEyeWidth,kEyeHeight,QImage::Format_RGBA8888).mirrored().save("Tests/XR/results/flat-repeat-left.png");
  }++views;
 }
 // Integrated scrolling oracle at a fixed plane: expected asset phase is
 // initial + speed * unwrapped game movement, independent of the controller.
 const float movement[]={10,40,90,140,200,260,296,340};unsigned scrollingFrames=0;
 for(unsigned copies:{0u,1u,4u,16u})for(float speed:{0.f,.5f,1.f,2.f})for(bool opaque:{true,false}){
  if(!opaque&&(copies!=0||speed!=0))continue;
  gFlatRepeatPhase.Reset();raster_panorama::stream.Reset();
  for(unsigned f=0;f<2;++f){for(unsigned row=0;row<34;++row)for(unsigned side=0;side<2;++side){float top=20+row*6;assert(raster_panorama::stream.Observe(0,320,240,0x200210+296*6*row,296,{side?298.f:12.f,top,side?308.f:298.f,std::min(220.f,top+6)}));}raster_panorama::stream.Finish(true,RDRAMSize);}
  for(float scroll:movement){const float raw=std::fmod(scroll,296.f),split=308-raw;float plane[2][16]{};for(auto&m:plane){m[0]=.25f;m[5]=.75f;m[10]=m[15]=1;}rmgxr::backdrop_screen::Set(true,plane,copies,speed);++gDirectSerial;
   clear(source,.8f);for(auto target:gEyeFramebuffers[0])clear(target,.35f);renderFrame(true,raw,split,opaque);raster_panorama::stream.Finish(true,RDRAMSize);
   const auto desktop=read(source);clear(source,.8f);renderFrame(false,raw,split,opaque);assert(read(source)==desktop);
   const float effective=10+speed*(scroll-10),limit=.925f+copies*1.85f;
   for(unsigned e=0;e<2;++e){const auto pixels=read(gEyeFramebuffers[0][e]);for(unsigned y=0;y<kEyeHeight;++y)for(unsigned x=0;x<kEyeWidth;++x){
    const float sx=(2*(x+.5f)/kEyeWidth-1)/.25f,sy=(2*(y+.5f)/kEyeHeight-1)/.75f,py=(1-sy)*120;
    float expected[3]{};if(std::abs(sx)<limit&&py>=20&&py<220){const float alpha=opaque?1.f:.5f;const float sourceX=(sx+1)*160-12;expected[0]=alpha*(.5f+.3f*std::sin((sourceX+effective)*6.28318530718f/296));expected[1]=alpha*(.2f+.6f*(py-20)/200);expected[2]=alpha*.6f;}
    const unsigned at=(y*kEyeWidth+x)*4;for(unsigned c=0;c<3;++c)if(std::abs(int(pixels[at+c])-int(std::lround(expected[c]*255)))>3){std::cerr<<"Scrolling mismatch copies/speed/phase/alpha/xy "<<copies<<' '<<speed<<' '<<scroll<<' '<<opaque<<' '<<x<<' '<<y<<" got "<<int(pixels[at+c])<<" expected "<<expected[c]*255<<'\n';return 1;}++checked;
   }}++scrollingFrames;
  }
 }
 std::cout<<"Live scrolling GPU PASS: "<<scrollingFrames<<" frames, 0/1/4/16 extra copies, 0/50/100/200% speeds, freeze through period wrap, constant coverage and no alpha seam (including zero duplicates)\n";
 QOpenGLShaderProgram foreground;assert(foreground.addShaderFromSourceCode(QOpenGLShader::Vertex,"#version 330 core\nvoid main(){vec2 q=vec2(gl_VertexID&1,(gl_VertexID>>1)&1);gl_Position=vec4(q*.4-.2,-.8,1);}"));assert(foreground.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nout vec4 c;void main(){c=vec4(0,1,0,1);}"));assert(foreground.link()&&foreground.bind());
 gpu->glBindVertexArray(vao);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthFunc(GL_LESS);gpu->glDepthMask(GL_TRUE);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDisable(GL_BLEND);
 for(unsigned e=0;e<2;++e){gpu->glBindFramebuffer(GL_FRAMEBUFFER,gEyeFramebuffers[0][e]);gpu->glViewport(0,0,kEyeWidth,kEyeHeight);gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);unsigned char pixel[4];gpu->glReadPixels(64,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[0]==0&&pixel[1]==255&&pixel[2]==0);}
 raster_panorama::drawTile={valid,{12,20,263,26},true};
 gDP.colorImage.address=valid.source;assert(!DrawFlatRepeat(program.programId(),[]{assert(false);},false,0));gDP.colorImage.address=0x300000;
 raster_panorama::drawTile.command.inferred=false;assert(!DrawFlatRepeat(program.programId(),[]{assert(false);},false,0));raster_panorama::drawTile.command=valid;
 gDP.scissor.lrx=200;assert(!DrawFlatRepeat(program.programId(),[]{assert(false);},false,0));gDP.scissor.lrx=320;
 overlay::gSharedPhase.world=true;assert(!DrawFlatRepeat(program.programId(),[]{assert(false);},false,0));overlay::gSharedPhase.world=false;
 assert(!DrawFlatRepeat(program.programId(),[]{assert(false);},false,2));gRasterPreviousWorld=false;assert(!DrawFlatRepeat(program.programId(),[]{assert(false);},false,0));
 DestroyFlatRepeat();assert(!gFlatRepeatProgram&&!gFlatRepeatFbo&&!gFlatRepeatTexture);DestroyRasterPanorama();assert(gpu->glGetError()==GL_NO_ERROR);
 std::cout<<"Flat repeat GPU PASS: "<<views<<" split/scroll/alpha/size/distance/head-pose cases, "<<checked<<" independent ray-plane pixels ("<<edgeSamples<<" subpixel outer-edge samples excluded), no vertical extension, original desktop/depth/GL state, two real eye planes, feature-off/late/source-only/no-world guards, teardown\n";
}
