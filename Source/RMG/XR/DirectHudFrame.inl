// Included inside Impl. HUD runtime image is borrowed only after acquire/wait.
GLuint directHudFbo=0,directHudDepth=0,directHudImage=0;
GLuint directHudFallbackFbo=0;
::rmgxr::eye_target::Cache directHudTargetCache;
unsigned directHudDepthWidth=0,directHudDepthHeight=0;
unsigned directHudOwnership=0;
bool directHudReady=false,directHudLastValid=false,directHudLastOnly=false;
bool DirectHudRequested() const {const char*p=std::getenv("RMG_XR_NATIVE_HUD");return p&&p[0]=='1';}
bool BeginDirectHud(){
    if(!DirectHudRequested()||hudSwapchain==XR_NULL_HANDLE)return false;
    if(directHudReady)return true;
    uint32_t index=0;
#ifdef RMG_XR_ASYNC_PRESENTER
    if(xrPresenter.Enabled()){
        directHudImage=xrPresenter.Target(gl,::rmgxr::async_xr::Presenter::Hud,0,&index);
        if(!directHudImage){directFatal=true;return false;}
        directHudOwnership=2;
    }else
#endif
    {
    XrSwapchainImageAcquireInfo acquire{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};
    if(!DirectCheck(xrAcquireSwapchainImage(hudSwapchain,&acquire,&index),"0.15A HUD acquire"))return false;
    directHudOwnership=1;
    XrSwapchainImageWaitInfo wait{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};wait.timeout=XR_INFINITE_DURATION;
    XrResult result;do{result=rmgxr::perf::Measure(rmgxr::perf::Bucket::WaitImage,[&]{return xrWaitSwapchainImage(hudSwapchain,&wait);});}while(result==XR_TIMEOUT_EXPIRED);
    if(!DirectCheck(result,"0.15A HUD wait"))return false;
    directHudOwnership=2;
    if(index>=hudSwapchainImages.size()){directFatal=true;return false;}
    directHudImage=hudSwapchainImages[index].image;
    }
    GLint fbo=0,renderbuffer=0;GLfloat color[4]{},clearDepth=1;GLboolean mask[4]{},depthMask=GL_TRUE;
    gl->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&fbo);gl->glGetFloatv(GL_COLOR_CLEAR_VALUE,color);gl->glGetBooleanv(GL_COLOR_WRITEMASK,mask);
    gl->glGetFloatv(GL_DEPTH_CLEAR_VALUE,&clearDepth);gl->glGetBooleanv(GL_DEPTH_WRITEMASK,&depthMask);
    const bool scissor=gl->glIsEnabled(GL_SCISSOR_TEST);
    if(!directHudDepth||directHudDepthWidth!=hudSwapchainWidth||directHudDepthHeight!=hudSwapchainHeight){
        gl->glGetIntegerv(GL_RENDERBUFFER_BINDING,&renderbuffer);
        if(!directHudDepth)gl->glGenRenderbuffers(1,&directHudDepth);
        if(!directHudDepth){directFatal=true;return false;}
        gl->glBindRenderbuffer(GL_RENDERBUFFER,directHudDepth);
        gl->glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,hudSwapchainWidth,hudSwapchainHeight);
        gl->glBindRenderbuffer(GL_RENDERBUFFER,renderbuffer);
        directHudDepthWidth=hudSwapchainWidth;directHudDepthHeight=hudSwapchainHeight;
        LogInfo("XRM64 0.69A HUD source-depth attachment allocated");
    }
    auto attach=[&](GLuint target){
        gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,target);
        gl->glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,directHudImage,0);
        gl->glFramebufferRenderbuffer(GL_DRAW_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,directHudDepth);
        const GLenum attachment=GL_COLOR_ATTACHMENT0;gl->glDrawBuffers(1,&attachment);
        return gl->glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
    };
    bool complete=false;
    if(directUsesEyeFboCache){
        const ::rmgxr::eye_target::ImageKey key{directHudImage,directHudDepth,hudSwapchainWidth,hudSwapchainHeight};
        directHudFbo=SelectDirectTarget(directHudTargetCache,directHudFallbackFbo,index,key,attach);
        complete=directHudFbo!=0;
        if(complete)gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,directHudFbo);
    }else{
        if(!directHudFbo)gl->glGenFramebuffers(1,&directHudFbo);
        complete=directHudFbo&&attach(directHudFbo);
    }
    if(complete){gl->glDisable(GL_SCISSOR_TEST);gl->glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);gl->glClearColor(0,0,0,0);gl->glDepthMask(GL_TRUE);gl->glClearDepthf(1);gl->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}
    gl->glDepthMask(depthMask);gl->glClearDepthf(clearDepth);
    gl->glClearColor(color[0],color[1],color[2],color[3]);gl->glColorMask(mask[0],mask[1],mask[2],mask[3]);
    if(scissor)gl->glEnable(GL_SCISSOR_TEST);else gl->glDisable(GL_SCISSOR_TEST);gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo);
    if(!complete){directFatal=true;return false;}directHudReady=true;return true;
}
bool FinishDirectHud(bool fresh,bool freshWorld,bool heldWorld,bool allowLayer){
    const bool acquired=directHudOwnership!=0;
    if(directHudOwnership==2){
#ifdef RMG_XR_ASYNC_PRESENTER
        if(xrPresenter.Enabled())directHudOwnership=0;
        else
#endif
        {
        XrSwapchainImageReleaseInfo release{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};
        if(DirectCheck(xrReleaseSwapchainImage(hudSwapchain,&release),"0.15A HUD release"))directHudOwnership=0;else fresh=false;
        }
    }else if(acquired)fresh=false;
    if(fresh&&!directFatal){directHudLastValid=true;directHudLastOnly=!freshWorld&&!heldWorld;}
    else if(acquired||freshWorld){directHudLastValid=false;directHudLastOnly=false;}
    directHudReady=false;
    // HUD-only source frames can retain their last released image across empty
    // VI/resolve updates. Fresh world or empty acquired HUD supersedes old UI.
    const bool hudOnlyHold=!fresh&&!acquired&&directHudLastValid&&directHudLastOnly;
    if(hudOnlyHold&&allowLayer&&!directFatal&&directState.shouldRender){static unsigned notes=0;if(notes<3){++notes;LogInfo("1.08C HUD-ONLY-HOLD retained released UI across no-draw update; no reacquire or texture read");}}
    return ::rmgxr::hud_history::CanSubmit(allowLayer,directFatal,directState.shouldRender,
        directHudLastValid,fresh,acquired,heldWorld,directHudLastOnly);
}
void DestroyDirectHud(){
    if(gl&&directUsesEyeFboCache){
        directHudTargetCache.Reset([&](GLuint fbo){gl->glDeleteFramebuffers(1,&fbo);});
        if(directHudFallbackFbo)gl->glDeleteFramebuffers(1,&directHudFallbackFbo);
    }else if(gl&&directHudFbo)gl->glDeleteFramebuffers(1,&directHudFbo);
    directHudTargetCache={};directHudFallbackFbo=0;
    if(gl&&directHudDepth)gl->glDeleteRenderbuffers(1,&directHudDepth);
    directHudDepth=0;directHudDepthWidth=directHudDepthHeight=0;
    directHudFbo=0;directHudImage=0;directHudOwnership=0;directHudReady=directHudLastValid=directHudLastOnly=false;
}
