// Capture-only observation; no replay, colour/depth writes or shader changes.
inline void ProbeLayerColor(GLint program,unsigned eye,bool after){
#if defined(OS_WINDOWS)
 auto*route=inspector::CurrentRoute();
 if(!route||eye>1||!gNativeCamera||gDP.textureImage.format!=G_IM_FMT_I||!gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||gDP.otherMode.depthSource!=G_ZS_PIXEL||(gSP.geometryMode&G_LIGHTING))return;
 static unsigned count=0;if(count++>=32)return;
 GLint bound=0,src=0,dst=0,eq=0,func=0;GLboolean mask=0;GLfloat env[4]{};
 glGetIntegerv(GL_CURRENT_PROGRAM,&bound);glGetIntegerv(GL_BLEND_SRC_RGB,&src);glGetIntegerv(GL_BLEND_DST_RGB,&dst);glGetIntegerv(GL_BLEND_EQUATION_RGB,&eq);glGetIntegerv(GL_DEPTH_FUNC,&func);glGetBooleanv(GL_DEPTH_WRITEMASK,&mask);
 const auto uniform=reinterpret_cast<PFNGLGETUNIFORMFVPROC>(wglGetProcAddress("glGetUniformfv"));const auto location=glGetUniformLocation(program,"uEnvColor");if(uniform&&location>=0)uniform(program,location,env);
 LOG(LOG_MINIMAL,"1.23E LAYER-COLOR frame=%u draw=%u eye=%u after=%u program=%d bound=%d depth=%u func=%d write=%u blend=%u factors=%d/%d eq=%d envRead=%u gpuEnv=[%.8g %.8g %.8g %.8g] sourceEnv=[%.8g %.8g %.8g %.8g]",route->Frame(),route->DrawIndex(),eye,unsigned(after),program,bound,unsigned(glIsEnabled(GL_DEPTH_TEST)),func,unsigned(mask),unsigned(glIsEnabled(GL_BLEND)),src,dst,eq,unsigned(uniform&&location>=0),env[0],env[1],env[2],env[3],gDP.envColor.r,gDP.envColor.g,gDP.envColor.b,gDP.envColor.a);
 struct Api{
  GLubyte color[4]{};
  void GetIntegerv(GLenum p,GLint*v){glGetIntegerv(p,v);}void BindFramebuffer(GLenum p,GLuint v){glBindFramebuffer(p,v);}void BindBuffer(GLenum p,GLuint v){glBindBuffer(p,v);}void PixelStorei(GLenum p,GLint v){glPixelStorei(p,v);}GLenum CheckFramebufferStatus(GLenum p){return glCheckFramebufferStatus(p);}
  void ReadPixels(GLint x,GLint y,GLsizei w,GLsizei h,GLenum f,GLenum t,void*p){glReadPixels(x,y,w,h,f,t,p);glReadPixels(x,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,color);}
 }api;
 for(float y:{.1f,.35f,.6f})for(float x:{.65f,.8f,.95f}){float depth=NAN;const bool read=::rmgxr::screen_depth::ReadDepth(&api,gEyeFramebuffers[gRenderBank][eye],kEyeWidth,kEyeHeight,int(x*(kEyeWidth-1)),int(y*(kEyeHeight-1)),depth);
  LOG(LOG_MINIMAL,"1.23E LAYER-PIXEL frame=%u draw=%u eye=%u after=%u xy=[%.3g %.3g] read=%u rgba=[%u %u %u %u] depth=%.9g",route->Frame(),route->DrawIndex(),eye,unsigned(after),x,y,unsigned(read),unsigned(api.color[0]),unsigned(api.color[1]),unsigned(api.color[2]),unsigned(api.color[3]),depth);
 }
#endif
}
