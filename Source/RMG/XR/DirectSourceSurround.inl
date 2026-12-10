// Copy only the persistent source surround, leaving the native interior open.
// No runtime eye texture is touched and no source callback is replayed.
bool CopyDirectSurround(){
    directSurroundFresh=false;
    const char*trial=std::getenv("RMG_XR_EXPERIMENTAL_SOURCE_SURROUND");
    if(!trial||trial[0]!='1'||!directSurroundQuery)return false;
    std::uint64_t serial=0,pairs=0,hud=0;
    if(!directGetStats||!directGetStats(&serial,&pairs,&hud)||serial!=directSerial||!pairs)return false;
    float aperture[4]{};const bool active=directSurroundQuery(aperture)!=0;
    if(!active&&!directSurroundActive)return false;
    if(active)for(float v:aperture)if(!std::isfinite(v)||v<0||v>1)return false;
    if(active&&(aperture[0]>=aperture[1]||aperture[2]>=aperture[3]||aperture[0]<.05f||aperture[1]>.95f||aperture[2]<.05f||aperture[3]>.95f))return false;
    RMGXRDirectEyeFrame target;target.requestHud=1;
    if(!BeginDirectFrame(&target)||!directHudReady)return false;
    // Publish a fresh transparent image on exit so a held old border disappears.
    directSurroundFresh=true;directSurroundActive=active;
    if(!active)return true;
    GLint read=0,write=0,viewport[4]{},scissor[4]{};GLfloat color[4]{};GLboolean mask[4]{};
    gl->glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read);gl->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&write);gl->glGetIntegerv(GL_VIEWPORT,viewport);gl->glGetIntegerv(GL_SCISSOR_BOX,scissor);
    gl->glGetFloatv(GL_COLOR_CLEAR_VALUE,color);gl->glGetBooleanv(GL_COLOR_WRITEMASK,mask);const bool clipped=gl->glIsEnabled(GL_SCISSOR_TEST);
    if(viewport[2]<=0||viewport[3]<=0){directSurroundFresh=false;return false;}
    const auto source=rmgxr::source_surround::Ring(aperture,unsigned(viewport[2]),unsigned(viewport[3]));
    const auto dest=rmgxr::source_surround::Ring(aperture,hudSwapchainWidth,hudSwapchainHeight);
    gl->glBindFramebuffer(GL_READ_FRAMEBUFFER,glContext->defaultFramebufferObject());gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,directHudFbo);gl->glDisable(GL_SCISSOR_TEST);
    for(unsigned i=0;i<4;++i){const auto&s=source[i];const auto&d=dest[i];
        gl->glBlitFramebuffer(viewport[0]+s[0],viewport[1]+s[1],viewport[0]+s[2],viewport[1]+s[3],d[0],d[1],d[2],d[3],GL_COLOR_BUFFER_BIT,GL_LINEAR);
    }
    // N64 framebuffer alpha/coverage is not UI opacity. Preserve RGB.
    gl->glEnable(GL_SCISSOR_TEST);gl->glColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_TRUE);gl->glClearColor(0,0,0,1);
    for(const auto&d:dest){gl->glScissor(d[0],d[1],d[2]-d[0],d[3]-d[1]);gl->glClear(GL_COLOR_BUFFER_BIT);}
    gl->glColorMask(mask[0],mask[1],mask[2],mask[3]);gl->glClearColor(color[0],color[1],color[2],color[3]);gl->glScissor(scissor[0],scissor[1],scissor[2],scissor[3]);if(!clipped)gl->glDisable(GL_SCISSOR_TEST);
    gl->glBindFramebuffer(GL_READ_FRAMEBUFFER,read);gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,write);
    static unsigned logs=0;if(logs++<6)LogInfo("0.96E SOURCE-SURROUND: four source strips on HUD; native interior untouched");
    return true;
}
