struct SilhouetteRun {uint64_t serial=0,epoch=0;unsigned color=0,depth=0;camera::Matrix projection{};bool armed=false;};
inline SilhouetteRun gSilhouetteRun;inline uint64_t gSilhouetteEpoch=0;
struct SilhouetteMaskTarget{GLuint fbo=0,depth=0;uint64_t epoch=0;};
inline std::array<SilhouetteMaskTarget,16>gSilhouetteTargets{};
inline void DestroySilhouetteMasks(){for(auto&t:gSilhouetteTargets){t={};}gSilhouetteRun={};}
struct SilhouetteDepthScope {
 bool active=false,enabled=false,attached=false;GLint function=GL_ALWAYS,reference=0,valueMask=0,writeMask=0,fail=GL_KEEP,zfail=GL_KEEP,zpass=GL_KEEP;
 SilhouetteDepthScope(bool triangles,bool copy){
  auto&r=gSilhouetteRun;const auto&c=gDP.combine;const auto&m=gDP.otherMode;
  const bool primitive=c.mRGB1==31&&c.aRGB1==3&&c.saA1==7&&c.sbA1==7&&c.mA1==7&&c.aA1==3;
  const bool producer=triangles&&!copy&&primitive&&m.cycleType==G_CYC_1CYCLE&&m.depthCompare&&m.depthUpdate&&m.depthSource==G_ZS_PIXEL&&m.c1_m1a==3&&m.c1_m1b==3&&m.c1_m2a==1&&m.c1_m2b==2;
  const bool scoped=r.serial==gDirectSerial&&r.color==gDP.colorImage.address&&r.depth==gDP.depthImageAddress&&std::equal(r.projection.begin(),r.projection.end(),&gSP.matrix.projection[0][0]);
  if(!scoped)r.armed=false;
  const bool consumer=triangles&&!copy&&r.armed&&primitive&&m.depthCompare&&!m.depthUpdate&&m.depthMode==ZMODE_DEC&&m.depthSource==G_ZS_PIXEL&&gDP.primColor.r==0&&gDP.primColor.g==0&&gDP.primColor.b==0;
  if(!producer&&!consumer){r.armed=false;return;}
  if(producer){if(!r.armed)r.epoch=++gSilhouetteEpoch;r.serial=gDirectSerial;r.color=gDP.colorImage.address;r.depth=gDP.depthImageAddress;std::copy_n(&gSP.matrix.projection[0][0],16,r.projection.begin());r.armed=true;}
  // Do not borrow a stencil plane while another pass is using it, or
  // overwrite asymmetric face state with the common front/back operations.
  if(glIsEnabled(GL_STENCIL_TEST))return;
  const GLenum front[]{GL_STENCIL_FUNC,GL_STENCIL_REF,GL_STENCIL_VALUE_MASK,GL_STENCIL_WRITEMASK,GL_STENCIL_FAIL,GL_STENCIL_PASS_DEPTH_FAIL,GL_STENCIL_PASS_DEPTH_PASS};
  const GLenum back[]{GL_STENCIL_BACK_FUNC,GL_STENCIL_BACK_REF,GL_STENCIL_BACK_VALUE_MASK,GL_STENCIL_BACK_WRITEMASK,GL_STENCIL_BACK_FAIL,GL_STENCIL_BACK_PASS_DEPTH_FAIL,GL_STENCIL_BACK_PASS_DEPTH_PASS};
  for(unsigned i=0;i<7;++i){GLint a=0,b=0;glGetIntegerv(front[i],&a);glGetIntegerv(back[i],&b);if(a!=b)return;}
  GLint fbo=0;glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&fbo);if(!fbo)return;
  SilhouetteMaskTarget*target=nullptr;for(auto&t:gSilhouetteTargets)if(t.fbo==GLuint(fbo)){target=&t;break;}
  if(!target)for(auto&t:gSilhouetteTargets)if(!t.fbo){target=&t;t.fbo=GLuint(fbo);break;}
  if(!target)return;GLint bits=0,typeStencil=0;ptrGetFramebufferAttachmentParameteriv(GL_DRAW_FRAMEBUFFER,GL_STENCIL_ATTACHMENT,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE,&typeStencil);if(typeStencil!=GL_NONE)ptrGetFramebufferAttachmentParameteriv(GL_DRAW_FRAMEBUFFER,GL_STENCIL_ATTACHMENT,GL_FRAMEBUFFER_ATTACHMENT_STENCIL_SIZE,&bits);
  GLint currentDepth=0;ptrGetFramebufferAttachmentParameteriv(GL_DRAW_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME,&currentDepth);
  if(target->depth!=GLuint(currentDepth)){target->depth=GLuint(currentDepth);target->epoch=0;}
  if(!bits){
   // Use the stencil plane of the SAME packed depth image. Separate S8 and
   // D24 attachments are not portable framebuffer combinations.
   GLint type=0,name=0,level=0;
   ptrGetFramebufferAttachmentParameteriv(GL_DRAW_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE,&type);
   ptrGetFramebufferAttachmentParameteriv(GL_DRAW_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME,&name);
   if(!name)return;
   if(type==GL_TEXTURE){
    ptrGetFramebufferAttachmentParameteriv(GL_DRAW_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LEVEL,&level);
    glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER,GL_STENCIL_ATTACHMENT,GL_TEXTURE_2D,GLuint(name),level);
   }else if(type==GL_RENDERBUFFER)glFramebufferRenderbuffer(GL_DRAW_FRAMEBUFFER,GL_STENCIL_ATTACHMENT,GL_RENDERBUFFER,GLuint(name));
   else return;
   if(glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE){glFramebufferRenderbuffer(GL_DRAW_FRAMEBUFFER,GL_STENCIL_ATTACHMENT,GL_RENDERBUFFER,0);return;}
   ptrGetFramebufferAttachmentParameteriv(GL_DRAW_FRAMEBUFFER,GL_STENCIL_ATTACHMENT,GL_FRAMEBUFFER_ATTACHMENT_STENCIL_SIZE,&bits);if(!bits){glFramebufferRenderbuffer(GL_DRAW_FRAMEBUFFER,GL_STENCIL_ATTACHMENT,GL_RENDERBUFFER,0);return;}attached=true;
  }
  active=true;enabled=glIsEnabled(GL_STENCIL_TEST);glGetIntegerv(GL_STENCIL_FUNC,&function);glGetIntegerv(GL_STENCIL_REF,&reference);glGetIntegerv(GL_STENCIL_VALUE_MASK,&valueMask);glGetIntegerv(GL_STENCIL_WRITEMASK,&writeMask);glGetIntegerv(GL_STENCIL_FAIL,&fail);glGetIntegerv(GL_STENCIL_PASS_DEPTH_FAIL,&zfail);glGetIntegerv(GL_STENCIL_PASS_DEPTH_PASS,&zpass);
  glEnable(GL_STENCIL_TEST);
  if(producer){glStencilMask(128);if(target->epoch!=r.epoch){GLint clear=0;glGetIntegerv(GL_STENCIL_CLEAR_VALUE,&clear);const bool scissor=glIsEnabled(GL_SCISSOR_TEST);glDisable(GL_SCISSOR_TEST);glClearStencil(0);glClear(GL_STENCIL_BUFFER_BIT);glClearStencil(clear);if(scissor)glEnable(GL_SCISSOR_TEST);target->epoch=r.epoch;}
   glStencilFunc(GL_ALWAYS,128,128);glStencilOp(GL_KEEP,GL_KEEP,GL_REPLACE);
  }else{glStencilMask(0);glStencilFunc(GL_EQUAL,128,128);glStencilOp(GL_KEEP,GL_KEEP,GL_KEEP);}
 }
 ~SilhouetteDepthScope(){if(active){glStencilFunc(function,reference,valueMask);glStencilMask(writeMask);glStencilOp(fail,zfail,zpass);if(enabled)glEnable(GL_STENCIL_TEST);else glDisable(GL_STENCIL_TEST);if(attached)glFramebufferRenderbuffer(GL_DRAW_FRAMEBUFFER,GL_STENCIL_ATTACHMENT,GL_RENDERBUFFER,0);}}
};
