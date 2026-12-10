#define RMGXR_TEST_VISITED
#include "RMGXRVisitedBoard.h"
#include "RasterPanoramaFixture.hpp"
int main(int argc,char**argv){
 QGuiApplication app(argc,argv);QSurfaceFormat format;format.setVersion(3,3);format.setProfile(QSurfaceFormat::CoreProfile);QOffscreenSurface window;window.setFormat(format);window.create();QOpenGLContext context;context.setFormat(format);assert(context.create()&&context.makeCurrent(&window));gpu=context.extraFunctions();gpu->initializeOpenGLFunctions();
 _putenv_s("RMG_XR_DIRECT_EYES","1");
 VI.width=320;VI.height=240;gDP.otherMode._u64=0;clearPending=false;
 auto target=[&]{GLuint f,t,d;gpu->glGenFramebuffers(1,&f);gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glGenTextures(1,&t);gpu->glBindTexture(GL_TEXTURE_2D,t);gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,kEyeWidth,kEyeHeight,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);gpu->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,t,0);gpu->glGenRenderbuffers(1,&d);gpu->glBindRenderbuffer(GL_RENDERBUFFER,d);gpu->glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,kEyeWidth,kEyeHeight);gpu->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,d);assert(gpu->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);return f;};
 GLuint source=target();for(auto&t:gEyeFramebuffers[0])t=target();
 auto clear=[&](GLuint f){gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);gpu->glClearColor(.1f,.1f,.1f,1);gpu->glClearDepthf(.7f);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);};
 QOpenGLShaderProgram program;auto vs=rmgxr::DirectProjectionVertex("#version 330 core\nuniform vec4 rect;out vec2 q;void main(){q=vec2(gl_VertexID&1,(gl_VertexID>>1)&1);gl_Position=vec4(mix(rect.xy,rect.zw,q)/320.-1.,0,1);}");
 assert(program.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));assert(program.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nin vec2 q;uniform float key;out vec4 color;void main(){color=vec4(.2+key*.02+q.x*.1,.1+q.y*.7,.6,1);}"));assert(program.link());GLuint vao;gpu->glGenVertexArrays(1,&vao);
 const camera::Matrix sourceLens{28.6413422f,0,0,0,0,38.1884613f,0,0,0,0,-4.13844299f,-1,0,0,-32253.6113f,0};camera::Matrix raw;assert(camera::InversePerspective(sourceLens.data(),raw));
 rmgxr::inspector::ViewPlaneEvidence floor;floor.valid=true;floor.normal={0,.705548138,.708661997};floor.distance=6574.18659;
 auto framing=[&](float pan,camera::Matrix&lens,rmgxr::telephoto::Plan&fit,camera::Matrix&surface){float scale[3]={576,432,0},translate[3]={-213.25f+pan,-126,0};camera::Matrix viewport;assert(rmgxr::telephoto::ViewportInverse(scale,translate,320,240,viewport));lens=camera::Multiply(raw,viewport);assert(rmgxr::telephoto::Make(lens,9130.697265f,fit));assert(rmgxr::telephoto::Surface(lens,fit,floor,surface));};
 camera::Matrix oldLens,surface;rmgxr::telephoto::Plan fit;framing(0,oldLens,fit,surface);
 std::vector<rmgxr::visited_board::Tile> first;unsigned callbacks=0;
 for(unsigned row=0;row<4;++row)for(unsigned col=0;col<4;++col){
  const unsigned key=row*4+col+1;const std::array<float,4>rect{16+col*64.f,40+row*32.f,80+col*64.f,72+row*32.f};
  clear(source);program.bind();gpu->glBindVertexArray(vao);gpu->glViewport(3,4,119,91);gpu->glEnable(GL_DEPTH_TEST);gpu->glEnable(GL_SCISSOR_TEST);gpu->glScissor(4,5,100,80);gpu->glDisable(GL_BLEND);program.setUniformValue("rect",QVector4D(rect[0],rect[1],rect[2],rect[3]));program.setUniformValue("key",float(key));
  gpu->glActiveTexture(GL_TEXTURE4);
  const auto draw=[&]{++callbacks;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);};
  assert(CaptureVisitedImage(program.programId(),draw,key,rect));assert(callbacks==key);
  assert(CaptureVisitedImage(program.programId(),draw,key,rect)&&callbacks==key); // reused content never replays source callback
  GLint bound,vp[4],current;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&bound);gpu->glGetIntegerv(GL_VIEWPORT,vp);gpu->glGetIntegerv(GL_CURRENT_PROGRAM,&current);assert(bound==GLint(source)&&vp[0]==3&&vp[1]==4&&vp[2]==119&&vp[3]==91&&current==GLint(program.programId())&&gpu->glIsEnabled(GL_DEPTH_TEST)&&gpu->glIsEnabled(GL_SCISSOR_TEST));
  GLint active;gpu->glGetIntegerv(GL_ACTIVE_TEXTURE,&active);assert(active==GL_TEXTURE4);
  unsigned char sourcePixel[4];gpu->glReadPixels(64,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,sourcePixel);if(sourcePixel[0]<25||sourcePixel[0]>26||sourcePixel[1]!=sourcePixel[0]||sourcePixel[2]!=sourcePixel[0]){std::cerr<<"source changed "<<int(sourcePixel[0])<<' '<<int(sourcePixel[1])<<' '<<int(sourcePixel[2])<<" error="<<gpu->glGetError()<<'\n';return 2;}
  rmgxr::visited_board::Tile t;t.key=key;assert(rmgxr::visited_board::Place(rect,320,240,surface,t));first.push_back(t);
 }
 assert(gVisitedImages.size()==16&&VisitedBytes()==16*128*64*4);
 rmgxr::visited_board::Registry registry;auto seeded=registry.Observe(7,0,first);assert(!seeded.stable);assert(registry.Observe(7,1,first).stable);
 unsigned samples=0,extended=0,views=0;gDirectSerial=2;
 for(float pan:{32.f,64.f,96.f}){
  camera::Matrix lens;rmgxr::telephoto::Plan currentFit;framing(pan,lens,currentFit,surface);
  std::vector<rmgxr::visited_board::Tile> live;
  for(unsigned row=0;row<4;++row)for(unsigned col=0;col<3;++col){rmgxr::visited_board::Tile t;t.key=row*4+col+1;assert(rmgxr::visited_board::Place({16+col*64.f+pan,40+row*32.f,80+col*64.f+pan,72+row*32.f},320,240,surface,t));live.push_back(t);}
  auto registered=registry.Observe(7,gDirectSerial,live);assert(registered.stable&&registered.matches==12&&registered.drift<.01);
  for(float head:{-.2f,0.f,.2f})for(float yaw:{-.3f,0.f,.3f})for(float pitch:{-.15f,0.f,.15f}){
   camera::Matrix rotation{};rotation[0]=rotation[10]=std::cos(yaw);rotation[2]=-std::sin(yaw);rotation[8]=std::sin(yaw);rotation[5]=rotation[15]=1;camera::Matrix tilt{};tilt[0]=tilt[15]=1;tilt[5]=tilt[10]=std::cos(pitch);tilt[6]=std::sin(pitch);tilt[9]=-std::sin(pitch);rotation=camera::Multiply(rotation,tilt);
   for(unsigned eye=0;eye<2;++eye){camera::Matrix lens{};lens[0]=.01f;lens[5]=.013333333f;lens[10]=-.010002f;lens[11]=-.01f;lens[14]=-.10001f;auto view=rotation;const float hx=(head+(eye?.032f:-.032f))*100;for(unsigned k=0;k<3;++k)view[12+k]=-view[k]*hx;gNativeClipFromGameView[eye]=camera::Multiply(lens,view);clear(gEyeFramebuffers[0][eye]);}
   clear(source);program.bind();gpu->glBindVertexArray(vao);gpu->glViewport(3,4,119,91);gpu->glEnable(GL_DEPTH_TEST);gpu->glEnable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glEnable(GL_BLEND);gpu->glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ZERO);
   assert(RenderVisitedImages(registry.Entries(),lens,currentFit,{16,12,304,228})==4);
   GLint bound,vp[4],current;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&bound);gpu->glGetIntegerv(GL_VIEWPORT,vp);gpu->glGetIntegerv(GL_CURRENT_PROGRAM,&current);assert(bound==GLint(source)&&vp[0]==3&&vp[1]==4&&vp[2]==119&&vp[3]==91&&current==GLint(program.programId())&&gpu->glIsEnabled(GL_DEPTH_TEST)&&gpu->glIsEnabled(GL_SCISSOR_TEST)&&gpu->glIsEnabled(GL_BLEND));
   for(unsigned eye=0;eye<2;++eye){
    gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,gEyeFramebuffers[0][eye]);std::vector<unsigned char>pixels(kEyeWidth*kEyeHeight*4);gpu->glReadPixels(0,0,kEyeWidth,kEyeHeight,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
    for(unsigned y=0;y<kEyeHeight;++y)for(unsigned x=0;x<kEyeWidth;++x){
     const double nx=2*(x+.5)/kEyeWidth-1,ny=(2*(y+.5)/kEyeHeight-1)/1.3333333;
     const double dx=rotation[0]*nx+rotation[1]*ny-rotation[2],dy=rotation[4]*nx+rotation[5]*ny-rotation[6],dz=rotation[8]*nx+rotation[9]*ny-rotation[10];
     const double ox=(head+(eye?.032f:-.032f))*100-currentFit.shiftX,oy=-currentFit.shiftY,oz=-currentFit.shift;
     const double den=floor.normal[1]*dy+floor.normal[2]*dz,t=-(floor.normal[1]*oy+floor.normal[2]*oz+floor.distance)/den;
     const double px=ox+t*dx,py=oy+t*dy,pz=oz+t*dz;
     const double u=(-px/pz-oldLens[12])/oldLens[0],v=(-py/pz-oldLens[13])/oldLens[5],oldX=(u+1)*160,oldY=(1-v)*120,nowX=oldX+pan;
     if(std::abs(nowX-304)<.1||std::abs(oldX-208)<.1||std::abs(oldX-272)<.1||std::abs(std::remainder(oldY-40,32.))<.1)continue;
     const bool visible=t>0&&oldX>208&&oldX<272&&oldY>40&&oldY<168&&nowX>304;
     float expected[3]={.1f,.1f,.1f};if(visible){unsigned row=unsigned((oldY-40)/32);expected[0]=.2f+(row*4+4)*.02f+float((oldX-208)/64)*.1f;expected[1]=.1f+float((oldY-40-row*32)/32)*.7f;expected[2]=.6f;++extended;}
     const unsigned at=(y*kEyeWidth+x)*4;for(unsigned c=0;c<3;++c)if(std::abs(int(pixels[at+c])-int(std::lround(expected[c]*255)))>3){std::cerr<<"history mismatch pan/head/eye/xy/source "<<pan<<' '<<head<<' '<<eye<<' '<<x<<' '<<y<<' '<<oldX<<' '<<oldY<<" got "<<int(pixels[at+c])<<" expected "<<expected[c]*255<<'\n';return 1;}++samples;
    }
    float depth;gpu->glReadPixels(64,48,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depth);assert(std::abs(depth-.7f)<.0001f);
   }++views;
  }
 }
 assert(extended>300);
 QOpenGLShaderProgram foreground;assert(foreground.addShaderFromSourceCode(QOpenGLShader::Vertex,"#version 330 core\nvoid main(){vec2 q=vec2(gl_VertexID&1,(gl_VertexID>>1)&1);gl_Position=vec4(q*2.-1.,0,1);}"));assert(foreground.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nout vec4 c;void main(){c=vec4(0,1,0,1);}"));assert(foreground.link()&&foreground.bind());gpu->glBindVertexArray(vao);gpu->glDisable(GL_BLEND);gpu->glDisable(GL_SCISSOR_TEST);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthFunc(GL_LESS);gpu->glDepthMask(GL_TRUE);
 for(unsigned eye=0;eye<2;++eye){gpu->glBindFramebuffer(GL_FRAMEBUFFER,gEyeFramebuffers[0][eye]);gpu->glViewport(0,0,kEyeWidth,kEyeHeight);gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);unsigned char pixel[4];gpu->glReadPixels(64,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[0]==0&&pixel[1]==255&&pixel[2]==0);}
 // actual retained artwork, not a black-output pass
 // Ownership/reset: reused textures do not invoke a stale callback; changed content keys do.
 program.bind();gpu->glBindVertexArray(vao);gpu->glDisable(GL_BLEND);gpu->glDisable(GL_SCISSOR_TEST);gDirectSerial=3;
 assert(CaptureVisitedImage(program.programId(),[&]{++callbacks;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},999,{0,0,64,32}));assert(callbacks==17);
 PruneVisitedImages(gDirectSerial);assert(gVisitedImages.size()==1&&gVisitedImages[0].key==999);

 // Reproduce the production accurate-blender contract: ONE/SRC1_COLOR is
 // opaque RGB when the shader's secondary destination coefficient is zero.
 QOpenGLShaderProgram dual;assert(dual.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));assert(dual.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nin vec2 q;layout(location=0,index=0)out vec4 color;layout(location=0,index=1)out vec4 coefficient;void main(){color=vec4(q,.6,1);coefficient=vec4(0);}"));assert(dual.link()&&dual.bind());dual.setUniformValue("rect",QVector4D(0,0,64,32));gpu->glBindVertexArray(vao);gpu->glBindFramebuffer(GL_FRAMEBUFFER,source);
 gDP.otherMode._u64=0x803cff00552248ULL;assert(VisitedNoMemoryCoefficient());
 gpu->glEnablei(GL_BLEND,0);gpu->glEnablei(GL_BLEND,1);gpu->glBlendFuncSeparate(GL_ONE,GL_SRC1_COLOR,GL_ONE,GL_SRC1_ALPHA);gpu->glColorMaski(0,GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);gpu->glColorMaski(1,GL_FALSE,GL_TRUE,GL_FALSE,GL_FALSE);
 const VisitedBlendProbe probe;assert(probe.blend&&probe.srcRgb==GL_ONE&&probe.dstRgb==GL_SRC1_COLOR&&VisitedOpaque(probe));
 assert(CaptureVisitedImage(dual.programId(),[&]{gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},4001,{0,0,64,32}));
 assert(gpu->glIsEnabledi(GL_BLEND,0)&&gpu->glIsEnabledi(GL_BLEND,1));GLboolean mask[4];gpu->glGetBooleani_v(GL_COLOR_WRITEMASK,1,mask);assert(!mask[0]&&mask[1]&&!mask[2]&&!mask[3]);
 auto image=std::find_if(gVisitedImages.begin(),gVisitedImages.end(),[](const auto&i){return i.key==4001;});assert(image!=gVisitedImages.end());
 gpu->glBindFramebuffer(GL_FRAMEBUFFER,gVisitedFbo);gpu->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,image->texture,0);unsigned char rgb[4];gpu->glReadPixels(32,32,1,1,GL_RGBA,GL_UNSIGNED_BYTE,rgb);assert(std::abs(int(rgb[0])-65)<=2&&std::abs(int(rgb[1])-126)<=2&&rgb[2]==153);gpu->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,0,0);gpu->glBindFramebuffer(GL_FRAMEBUFFER,source);
 gDP.otherMode.c1_m1a=1;assert(!VisitedNoMemoryCoefficient()&&!VisitedOpaque(VisitedBlendProbe()));
 assert(!CaptureVisitedImage(dual.programId(),[]{assert(false);},4002,{0,0,64,32}));assert(gpu->glIsEnabledi(GL_BLEND,0)&&gpu->glIsEnabledi(GL_BLEND,1));gpu->glGetBooleani_v(GL_COLOR_WRITEMASK,1,mask);assert(!mask[0]&&mask[1]&&!mask[2]&&!mask[3]);
 // Check all no-force two-cycle muxes against the generated blender algebra.
 for(unsigned a=0;a<4;++a)for(unsigned b=0;b<4;++b)for(unsigned c=0;c<4;++c){gDP.otherMode.cycleType=G_CYC_2CYCLE;gDP.otherMode.c1_m1a=a;gDP.otherMode.c1_m2a=b;gDP.otherMode.c2_m1a=c;bool zero=true;for(float alpha:{0.f,.25f,.75f,1.f}){const float coefficient=(a==1?alpha:0)+(b==1?1-alpha:0);zero=zero&&((c==0?coefficient:c==1?1.f:0.f)==0);}assert(VisitedNoMemoryCoefficient()==zero);}
 gDP.otherMode._u64=0;program.bind();gpu->glBindVertexArray(vao);gpu->glDisablei(GL_BLEND,1);gpu->glColorMaski(1,GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
 std::cout<<"Accurate blend GPU PASS: captured source-mode ONE/SRC1_COLOR zero-coefficient bake, secondary-output colors, all 64 two-cycle mux paths, nonzero destination rejected without writes; indexed blend and color masks preserved\n";
 // Transparent candidates and oversized tiles cannot be baked.
 gpu->glEnable(GL_BLEND);gpu->glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ZERO);
 assert(!CaptureVisitedImage(program.programId(),[]{assert(false);},1000,{0,0,64,32}));gpu->glDisable(GL_BLEND);
 assert(!CaptureVisitedImage(program.programId(),[]{assert(false);},1001,{0,0,129,32}));
 for(unsigned i=0;i<150;++i){++gDirectSerial;assert(CaptureVisitedImage(program.programId(),[&]{gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},2000+i,{0,0,128,128}));assert(gVisitedImages.size()<=128&&VisitedBytes()<=16*1024*1024);}
 assert(gVisitedImages.size()==64&&VisitedBytes()==16*1024*1024);
 DestroyVisitedGpu();assert(gVisitedImages.empty()&&!gVisitedProgram&&!gVisitedFbo&&!gVisitedVbo&&!gVisitedVao&&VisitedBytes()==0);assert(gpu->glGetError()==GL_NO_ERROR);
 std::cout<<"Visited-board GPU PASS: "<<views<<" moving-viewport/head views, "<<samples<<" ray/plane/color checks, "<<extended<<" retained samples outside live scissor, UV orientation, source/depth/GL state, no stored callbacks, opaque/size guards, bounded 16MiB eviction and teardown\n";
}
