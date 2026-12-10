// An original full source depth reset starts another authored depth layer.
// Preserve previous eye colors, and never acquire or initialize runtime targets.
inline void ClearEyeDepthFromSource(){
    // The same original command also separates authored HUD depth layers.
    if(gExternalTargets&&gNativeCamera&&Enabled()&&DirectEnabled()&&gHudFramebuffer&&gDirectHudDraws){
        GLint previous=0;GLboolean mask=GL_TRUE;GLfloat depth=1;glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&previous);glGetBooleanv(GL_DEPTH_WRITEMASK,&mask);glGetFloatv(GL_DEPTH_CLEAR_VALUE,&depth);const bool scissor=glIsEnabled(GL_SCISSOR_TEST);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER,gHudFramebuffer);glDisable(GL_SCISSOR_TEST);glDepthMask(GL_TRUE);glClearDepth(1);glClear(GL_DEPTH_BUFFER_BIT);
        glClearDepth(depth);glDepthMask(mask);if(scissor)glEnable(GL_SCISSOR_TEST);else glDisable(GL_SCISSOR_TEST);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,previous);
    }
    if(!gExternalTargets||!gNativeCamera||!Enabled()||!DirectEnabled()||!gFrameHasDraws||
       !gEyeFramebuffers[gRenderBank][0]||!gEyeFramebuffers[gRenderBank][1])return;
    GLint previous=0;GLboolean depthMask=GL_TRUE;GLfloat clearDepth=1;
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&previous);
    glGetBooleanv(GL_DEPTH_WRITEMASK,&depthMask);glGetFloatv(GL_DEPTH_CLEAR_VALUE,&clearDepth);
    const bool scissor=glIsEnabled(GL_SCISSOR_TEST);
    glDisable(GL_SCISSOR_TEST);glDepthMask(GL_TRUE);glClearDepth(1.0);
    for(unsigned eye=0;eye<2;++eye){
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER,gEyeFramebuffers[gRenderBank][eye]);
        glClear(GL_DEPTH_BUFFER_BIT);
    }
    glClearDepth(clearDepth);glDepthMask(depthMask);
    if(scissor)glEnable(GL_SCISSOR_TEST);else glDisable(GL_SCISSOR_TEST);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,previous);
}
