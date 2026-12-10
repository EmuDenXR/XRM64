// Capture only the admitted rectangle into a private source-raster image.
// Terrain, source-target reuse, and later overlays cannot contaminate it.
inline GLuint gBandTexture=0,gBandFramebuffer=0;inline unsigned gBandSize=0;inline uint64_t gBandCaptured=0;
inline void DestroySourceBandCapture(){if(gBandTexture)glDeleteTextures(1,&gBandTexture);if(gBandFramebuffer)glDeleteFramebuffers(1,&gBandFramebuffer);gBandTexture=gBandFramebuffer=gBandSize=0;gBandCaptured=0;}
template<class Draw>inline void CaptureSourceBand(Draw&&draw,bool ndc){
 if(!gSourceBandDraw||!gSourceBand.valid||gSourceBand.serial!=gDirectSerial||gSourceBand.color!=gDP.colorImage.address)return;
 ModelCardState saved;GLint program=saved.state.program;
 const auto mapping=UniformLocation(program,uniform_locations::Slot::DirectSourceToNdc),plane=UniformLocation(program,uniform_locations::Slot::DirectClipFromPlane),opaque=UniformLocation(program,uniform_locations::Slot::HudPass);
 if(mapping<0||plane<0||opaque<0)return;
 if(!gBandTexture)glGenTextures(1,&gBandTexture);if(!gBandFramebuffer)glGenFramebuffers(1,&gBandFramebuffer);if(!gBandTexture||!gBandFramebuffer)return;
 const unsigned size=std::clamp(std::max(kEyeWidth,kEyeHeight),512U,2048U);glBindTexture(GL_TEXTURE_2D,gBandTexture);
 if(gBandSize!=size){glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,size,size,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);gBandSize=size;gBandCaptured=0;}
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 glBindFramebuffer(GL_DRAW_FRAMEBUFFER,gBandFramebuffer);glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,gBandTexture,0);if(glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)return;
 for(auto cap:SkyGlState::caps)glDisable(cap);glColorMask(1,1,1,1);glDepthMask(GL_FALSE);glViewport(0,0,size,size);
 if(gBandCaptured!=gDirectSerial){GLfloat clear[4];glGetFloatv(GL_COLOR_CLEAR_VALUE,clear);glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT);glClearColor(clear[0],clear[1],clear[2],clear[3]);}
 glBindTexture(GL_TEXTURE_2D,saved.state.texture);ResetStereoPass(program);SetIntegerUniform(program,uniform_locations::Slot::DirectProjectionEnabled,1);
 const auto source=raster_mapping::SourceToNdc(VI.width,VI.height,ndc);camera::Matrix identity{};identity[0]=identity[5]=identity[10]=identity[15]=1;
 glUniform4fv(mapping,1,source.data());glUniform4fv(plane,4,identity.data());glUniform1i(opaque,2);draw();glUniform1i(opaque,0);ResetStereoPass(program);gBandCaptured=gDirectSerial;
}
inline bool CopyCapturedSourceBand(GLuint destination,unsigned size){
 if(gBandCaptured!=gDirectSerial||!gBandFramebuffer||!gBandSize)return false;
 GLint read=0,write=0;glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read);glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&write);
 glBindFramebuffer(GL_READ_FRAMEBUFFER,gBandFramebuffer);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,destination);const auto&r=gSourceBand.bounds;
 glBlitFramebuffer(int(std::lround(r[0]*gBandSize/gSourceBand.width)),int(std::lround((1-r[3]/gSourceBand.height)*gBandSize)),int(std::lround(r[2]*gBandSize/gSourceBand.width)),int(std::lround((1-r[1]/gSourceBand.height)*gBandSize)),0,0,size,size,GL_COLOR_BUFFER_BIT,GL_LINEAR);
 glBindFramebuffer(GL_READ_FRAMEBUFFER,read);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,write);return true;
}
