// A cleared preview card can precede its model camera. Capture its already
// composited source RGB now; attach owned pixels when that camera arrives.
// Never retain a callback, replay an RSP command, or borrow a runtime image.
inline GLuint gModelCardTexture=0,gModelCardFbo=0,gModelCardVao=0,gModelCardVbo=0,gModelCardProgram=0;
inline unsigned gModelCardWidth=0,gModelCardHeight=0,gModelCardColor=0;
inline std::uint64_t gModelCardSerial=0;
inline bool gModelCardReady=false;
struct ModelMaskStage {bool valid=false,masked=false;unsigned color=0;std::uint64_t serial=0;camera::Matrix projection{};std::array<camera::Matrix,2>planes{};};
inline ModelMaskStage gModelMaskStage;

inline void DestroyModelCard(){
 if(gModelCardTexture)glDeleteTextures(1,&gModelCardTexture);if(gModelCardFbo)glDeleteFramebuffers(1,&gModelCardFbo);if(gModelCardVao)glDeleteVertexArrays(1,&gModelCardVao);if(gModelCardVbo)glDeleteBuffers(1,&gModelCardVbo);if(gModelCardProgram)glDeleteProgram(gModelCardProgram);
 gModelCardTexture=gModelCardFbo=gModelCardVao=gModelCardVbo=gModelCardProgram=0;gModelCardWidth=gModelCardHeight=gModelCardColor=0;gModelCardSerial=0;gModelCardReady=false;gModelMaskStage={};
}
inline bool CreateModelCard(){
 if(gModelCardProgram)return true;
 const char*vs="#version 330 core\nlayout(location=0)in vec4 pixelUV;uniform vec4 plane[4];out vec2 uv;void main(){gl_Position=mat4(plane[0],plane[1],plane[2],plane[3])*vec4(pixelUV.xy,0,1);uv=pixelUV.zw;}";
 const char*fs="#version 330 core\nuniform sampler2D image;in vec2 uv;out vec4 color;void main(){color=vec4(texture(image,uv).rgb,1);}";
 GLuint shaders[2]{};bool ok=true;for(unsigned i=0;i<2;++i){shaders[i]=glCreateShader(i?GL_FRAGMENT_SHADER:GL_VERTEX_SHADER);const char*s=i?fs:vs;glShaderSource(shaders[i],1,&s,nullptr);glCompileShader(shaders[i]);GLint valid=0;glGetShaderiv(shaders[i],GL_COMPILE_STATUS,&valid);ok&=valid!=0;}
 if(ok){gModelCardProgram=glCreateProgram();for(auto shader:shaders)glAttachShader(gModelCardProgram,shader);glLinkProgram(gModelCardProgram);GLint valid=0;glGetProgramiv(gModelCardProgram,GL_LINK_STATUS,&valid);ok=valid!=0;}
 for(auto shader:shaders)if(shader)glDeleteShader(shader);if(!ok){DestroyModelCard();return false;}
 glGenTextures(1,&gModelCardTexture);glGenFramebuffers(1,&gModelCardFbo);glGenVertexArrays(1,&gModelCardVao);glGenBuffers(1,&gModelCardVbo);
 if(!gModelCardTexture||!gModelCardFbo||!gModelCardVao||!gModelCardVbo){DestroyModelCard();return false;}return true;
}
struct ModelCardState {
 SkyGlState state;GLint read=0,buffer=0;GLboolean discard=0,srgb=0;
 ModelCardState(){glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read);glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&buffer);discard=glIsEnabled(GL_RASTERIZER_DISCARD);srgb=glIsEnabled(GL_FRAMEBUFFER_SRGB);glDisable(GL_RASTERIZER_DISCARD);glDisable(GL_FRAMEBUFFER_SRGB);}
 ~ModelCardState(){glBindFramebuffer(GL_READ_FRAMEBUFFER,read);glBindBuffer(GL_ARRAY_BUFFER,buffer);if(discard)glEnable(GL_RASTERIZER_DISCARD);if(srgb)glEnable(GL_FRAMEBUFFER_SRGB);}
};
template<class Draw>inline bool CaptureModelCard(Draw&&original,bool ndc,unsigned route){
 auto&pending=overlay::gSharedPhase.modelBackdrop;
 if(ndc||route||!pending.armed||pending.color!=gDP.colorImage.address||gModelCardReady||!gNativeCamera||!gExternalTargets)return false;
 const auto*fb=frameBufferList().findBuffer(pending.color);if(!fb||!std::isfinite(fb->m_scale)||fb->m_scale<=0)return false;
 const auto&r=pending.rect;const int x0=int(std::lround(r[0]*fb->m_scale)),y0=int(std::lround(r[1]*fb->m_scale)),x1=int(std::lround(r[2]*fb->m_scale)),y1=int(std::lround(r[3]*fb->m_scale));
 const unsigned w=unsigned(std::max(0,x1-x0)),h=unsigned(std::max(0,y1-y0));GLint limit=0;glGetIntegerv(GL_MAX_TEXTURE_SIZE,&limit);if(limit<=0||!model_backdrop::StorageAllowed(w,h,unsigned(limit)))return false;
 if(!EnsureTargets()||!ClearTargetsIfNeeded())return false;
 GLint source=0;glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&source);if(!source)return false;
 {ModelCardState saved;if(!CreateModelCard())return false;glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);glBindTexture(GL_TEXTURE_2D,gModelCardTexture);
  if(gModelCardWidth!=w||gModelCardHeight!=h){glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);gModelCardWidth=w;gModelCardHeight=h;}
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,gModelCardFbo);glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,gModelCardTexture,0);if(glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)return false;}
 original(); // Original source command exactly once, before the following model.
 {ModelCardState saved;glDisable(GL_SCISSOR_TEST);glColorMask(1,1,1,1);glBindFramebuffer(GL_READ_FRAMEBUFFER,unsigned(source));GLint readBuffer=0;glGetIntegerv(GL_READ_BUFFER,&readBuffer);glReadBuffer(GL_COLOR_ATTACHMENT0);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,gModelCardFbo);glBlitFramebuffer(x0,y0,x1,y1,0,0,w,h,GL_COLOR_BUFFER_BIT,GL_NEAREST);glReadBuffer(GLenum(readBuffer));}
 gModelCardSerial=gDirectSerial;gModelCardColor=pending.color;gModelCardReady=true;gModelMaskStage={};return true;
}
inline void DrawModelCard(const std::array<camera::Matrix,2>&planes){
 ModelCardState saved;for(auto cap:SkyGlState::caps)glDisable(cap);glDepthMask(GL_FALSE);glColorMask(1,1,1,1);
 const auto&r=overlay::gSharedPhase.modelBackdrop.rect;
 const float quad[]{r[0],r[1],0,0,r[2],r[1],1,0,r[0],r[3],0,1,r[2],r[3],1,1};
 glUseProgram(gModelCardProgram);glBindVertexArray(gModelCardVao);glBindBuffer(GL_ARRAY_BUFFER,gModelCardVbo);glBufferData(GL_ARRAY_BUFFER,sizeof(quad),quad,GL_STREAM_DRAW);glEnableVertexAttribArray(0);glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,4*sizeof(float),nullptr);glBindTexture(GL_TEXTURE_2D,gModelCardTexture);glUniform1i(glGetUniformLocation(gModelCardProgram,"image"),0);
 for(unsigned eye=0;eye<2;++eye){glBindFramebuffer(GL_DRAW_FRAMEBUFFER,gEyeFramebuffers[gRenderBank][eye]);glViewport(0,0,kEyeWidth,kEyeHeight);glUniform4fv(glGetUniformLocation(gModelCardProgram,"plane"),4,planes[eye].data());glDrawArrays(GL_TRIANGLE_STRIP,0,4);}
 ++gDirectPairs;gFrameHasDraws=true;gModelCardReady=false;overlay::gSharedPhase.modelBackdrop.armed=false;
}
template<class Params>inline void AttachModelCard(const Params&p,const std::array<camera::Matrix,2>&native){
 if(!gModelCardReady||gModelCardSerial!=gDirectSerial||gModelCardColor!=gDP.colorImage.address)return;
 std::array<camera::Matrix,2>planes;if(!overlay::gSharedPhase.modelBackdrop.Plane(gDP.colorImage.address,&gSP.matrix.projection[0][0],gSP.viewport.vscale,gSP.viewport.vtrans,p,native,planes))return;
 gModelMaskStage.valid=overlay::gSharedPhase.modelBackdrop.Plane(gDP.colorImage.address,&gSP.matrix.projection[0][0],gSP.viewport.vscale,gSP.viewport.vtrans,p,native,gModelMaskStage.planes,true);gModelMaskStage.serial=gDirectSerial;gModelMaskStage.color=gDP.colorImage.address;std::copy_n(&gSP.matrix.projection[0][0],16,gModelMaskStage.projection.begin());
 DrawModelCard(planes);static unsigned notes=0;if(notes++<6)LOG(LOG_MINIMAL,"1.20F MODEL-BACKDROP: cleared raster effect attached to live model camera; source once, owned pixels, same source frame");
}
inline void FinishModelCard(){
 if(gModelCardReady&&gModelCardSerial==gDirectSerial&&gNativeCamera&&gExternalTargets&&gTargetsReady){
  const auto source=raster_mapping::SourceToNdc(VI.width,VI.height,false);camera::Matrix raster{};raster[0]=source[0]/320.f;raster[5]=source[1]/320.f;raster[12]=-source[0]+source[2];raster[13]=-source[1]+source[3];raster[15]=1;std::array<camera::Matrix,2>planes;for(unsigned eye=0;eye<2;++eye)planes[eye]=camera::Multiply(gDirectProjection[eye],raster);DrawModelCard(planes);
 }
 gModelCardReady=false;gModelMaskStage={};
}
