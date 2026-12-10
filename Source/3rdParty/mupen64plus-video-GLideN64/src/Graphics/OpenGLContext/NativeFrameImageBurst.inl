#include <fstream>
// Explicit Inspector-only, eight small images per channel, completed source
// boundaries. No persistent GL resources or readbacks during ordinary play.
struct FrameImageBurst {std::string prefix;unsigned remaining=0,index=0;std::uint64_t serial=~std::uint64_t(0);unsigned backgroundSamples=0,modelSamples=0;};
inline FrameImageBurst gFrameImageBurst;
inline void CancelFrameImageBurst(){gFrameImageBurst={};}
inline void ArmFrameImageBurst(const char*prefix){gFrameImageBurst={prefix?prefix:"",8,0,~std::uint64_t(0)};}
inline unsigned DumpFrameThumbnails(const std::string&prefix,GLuint flat,unsigned flatWidth,unsigned flatHeight,GLuint hud=0,unsigned hudWidth=0,unsigned hudHeight=0,bool includeEyes=true){
 SkyGlState state;GLint savedRead=0;glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&savedRead);
 GLuint fb[2]{},texture=0;glGenFramebuffers(2,fb);glGenTextures(1,&texture);
 glBindTexture(GL_TEXTURE_2D,texture);glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,256,256,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
 glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fb[0]);glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,texture,0);
 unsigned mask=0;
 if(fb[0]&&fb[1]&&texture&&glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE){
  glDisable(GL_SCISSOR_TEST);
  const auto copy=[&](const char*name,GLuint target,unsigned width,unsigned height,unsigned bit){
   if(!width||!height||width>8192||height>8192)return;
   glBindFramebuffer(GL_READ_FRAMEBUFFER,target);GLint readBuffer=0;glGetIntegerv(GL_READ_BUFFER,&readBuffer);glReadBuffer(target?GL_COLOR_ATTACHMENT0:GL_BACK);
   glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fb[0]);glBlitFramebuffer(0,0,width,height,0,0,256,256,GL_COLOR_BUFFER_BIT,GL_NEAREST);glReadBuffer(GLenum(readBuffer));
   if(DumpComparisonTarget(prefix+name,fb[0],256,256))mask|=bit;
  };
  if(hud)copy("-hud",hud,hudWidth,hudHeight,16);
  copy("-flat",flat,flatWidth,flatHeight,1);
  if(includeEyes&&gFrameHasDraws){copy("-left",gEyeFramebuffers[gRenderBank][0],kEyeWidth,kEyeHeight,2);copy("-right",gEyeFramebuffers[gRenderBank][1],kEyeWidth,kEyeHeight,4);}
  if(includeEyes&&gFrameHasDraws&&gRetainedMixedSky.valid&&gRetainedMixedSky.texture){glBindFramebuffer(GL_READ_FRAMEBUFFER,fb[1]);glFramebufferTexture2D(GL_READ_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,gRetainedMixedSky.texture,0);if(glCheckFramebufferStatus(GL_READ_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE)copy("-material",fb[1],gRetainedMixedSky.size,gRetainedMixedSky.size,8);}
 }
 glBindFramebuffer(GL_READ_FRAMEBUFFER,GLuint(savedRead));if(texture)glDeleteTextures(1,&texture);if(fb[0]||fb[1])glDeleteFramebuffers(2,fb);return mask;
}
// Explicit F8 only: identify compact axis-aligned model passes by their actual
// original-source pixels, rather than assigning a semantic label to a hash.
inline void CaptureModelSourcePixels(GLuint target,bool geometry){
 auto&b=gFrameImageBurst;const auto*route=inspector::CurrentRoute();
 if(!geometry||!route||!b.remaining||b.prefix.empty()||b.modelSamples>=32||gSP.matrix.modelViewi>=32||gDP.colorImage.width!=VI.width||gDP.colorImage.address==gDP.depthImageAddress)return;
 const auto*m=&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0];
 if(!std::isfinite(m[0])||m[0]<=0||m[0]==1||std::abs(m[5]-m[0])>.0001f||std::abs(m[10]-m[0])>.0001f||m[15]!=1)return;
 for(unsigned i:{1U,2U,3U,4U,6U,7U,8U,9U,11U})if(m[i]!=0)return;
 GLint viewport[4]{};glGetIntegerv(GL_VIEWPORT,viewport);
 const std::string name=b.prefix+"-model-"+std::to_string(b.modelSamples++);
 const unsigned mask=DumpFrameThumbnails(name,target,unsigned(std::max(0,viewport[0]+viewport[2])),unsigned(std::max(0,viewport[1]+viewport[3])),0,0,0,false);
 std::ofstream out(b.prefix+"-models.jsonl",std::ios::binary|std::ios::app);
 out<<"{\"frame\":"<<route->Frame()<<",\"draw\":"<<route->DrawIndex()<<",\"color\":"<<gDP.colorImage.address<<",\"file\":\""<<"-model-"<<(b.modelSamples-1)<<"-flat.ppm\",\"saved\":"<<mask<<"}\n";
}
// Isolate an early COPY image before subsequent world geometry can obscure it.
// Two small samples per explicit F8 burst; no readbacks during ordinary play.
inline void CaptureEarlyBackgroundPixels(bool ndc){
 auto&burst=gFrameImageBurst;
 if(!burst.remaining||burst.prefix.empty()||burst.backgroundSamples>=2||
    !::rmgxr::inspector::CurrentRoute()||ndc||overlay::gSharedPhase.world||overlay::gSharedPhase.geometry||
    gDP.otherMode.cycleType!=G_CYC_COPY||gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||
    gDP.colorImage.width!=VI.width||gDP.colorImage.address==gDP.depthImageAddress)return;
 GLint target=0,viewport[4]{};glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&target);glGetIntegerv(GL_VIEWPORT,viewport);
 const unsigned sample=burst.backgroundSamples++;
 const unsigned mask=DumpFrameThumbnails(burst.prefix+"-background-"+std::to_string(sample),GLuint(target),unsigned(std::max(0,viewport[0]+viewport[2])),unsigned(std::max(0,viewport[1]+viewport[3])));
 LOG(LOG_MINIMAL,"1.14Y EARLY-BACKGROUND-PIXELS sample=%u serial=%llu saved=%u",sample,static_cast<unsigned long long>(gDirectSerial),mask);
}
inline const bool gEarlyBackgroundPixelProbeRegistered=[](){::rmgxr::inspector::backgroundPixelProbe=CaptureEarlyBackgroundPixels;return true;}();
inline void CaptureFrameImageBoundary(){
 auto&burst=gFrameImageBurst;if(!burst.remaining||(!gTargetsReady&&!gHudFramebuffer)||(!gFrameHasDraws&&!gDirectHudDraws)||gDirectSerial==burst.serial)return;
 GLint target=0,viewport[4]{};glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&target);glGetIntegerv(GL_VIEWPORT,viewport);
 char index[16]{};std::snprintf(index,sizeof(index),"-burst-%02u",burst.index);
 const unsigned mask=DumpFrameThumbnails(burst.prefix+index,GLuint(target),unsigned(std::max(0,viewport[0]+viewport[2])),unsigned(std::max(0,viewport[1]+viewport[3])),gHudFramebuffer,gHudWidth,gHudHeight);
 std::ofstream out(burst.prefix+"-burst.jsonl",std::ios::binary|std::ios::app);const auto&held=gRetainedMixedSky;
 out<<"{\"index\":"<<burst.index<<",\"serial\":"<<gDirectSerial<<",\"saved_mask\":"<<mask<<",\"eye_current\":"<<(gFrameHasDraws?"true":"false")<<",\"hud_draws\":"<<gDirectHudDraws<<",\"live\":"<<held.live<<",\"painted\":"<<held.painted<<",\"age\":"<<held.age<<",\"pending\":"<<held.pendingCalibration<<",\"anchor\":[";for(unsigned i=0;i<16;++i)out<<(i?",":"")<<held.view[i];out<<"],\"eyes\":[";for(unsigned eye=0;eye<2;++eye)for(unsigned i=0;i<16;++i)out<<((eye||i)?",":"")<<gNativeClipFromGameView[eye][i];out<<"]}\n";
 LOG(LOG_MINIMAL,"1.04R SKY-IMAGE-BURST index=%u serial=%llu saved=%u",burst.index,static_cast<unsigned long long>(gDirectSerial),mask);
 burst.serial=gDirectSerial;++burst.index;--burst.remaining;
}
