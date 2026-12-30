// Included inside native_stereo_probe. The host retains ownership of both
// eye images. Never reattach a host texture or use a previous frame's pair.
#ifdef OS_WINDOWS
namespace instanced {
struct Targets {
    GLuint fb[3]{}, textures[2]{};
    EyeHandlePair destination{};
    unsigned width=0, height=0;
    std::uint64_t serial=0;
    bool active=false, failed=false;
    PFNGLBLITNAMEDFRAMEBUFFERPROC blit=nullptr;
    PFNGLDRAWELEMENTSINSTANCEDBASEVERTEXPROC draw=nullptr;

    void release() {
        if (fb[0]) glDeleteFramebuffers(3,fb);
        if (textures[0]) glDeleteTextures(2,textures);
        *this={};
    }

    bool create(unsigned w, unsigned h, const EyeHandlePair& eyes) {
        if (failed) return false;
        if (fb[0] && width==w && height==h) return true;
        release();
        failed=true;

        GLint major=0, minor=0, count=0;
        if (!ptrGetIntegerv || !ptrGetStringi) return false;
        ptrGetIntegerv(GL_MAJOR_VERSION,&major);
        ptrGetIntegerv(GL_MINOR_VERSION,&minor);
        ptrGetIntegerv(GL_NUM_EXTENSIONS,&count);
        bool dsa=major>4 || (major==4 && minor>=5);
        bool layers=false;
        for (int i=0;i<count && !(layers && dsa);++i) {
            auto s=reinterpret_cast<const char*>(ptrGetStringi(GL_EXTENSIONS,i));
            if (!s) continue;
            if (!std::strcmp(s,"GL_ARB_shader_viewport_layer_array")) layers=true;
            if (!std::strcmp(s,"GL_ARB_direct_state_access")) dsa=true;
        }
        if (!layers || !dsa) return false;
#define XR_LAYER_PROC(type, var, api) \
        auto var=reinterpret_cast<type>(wglGetProcAddress(#api)); \
        if (!var) return false
        XR_LAYER_PROC(PFNGLCREATETEXTURESPROC,createTextures,glCreateTextures);
        XR_LAYER_PROC(PFNGLTEXTURESTORAGE3DPROC,allocate,glTextureStorage3D);
        XR_LAYER_PROC(PFNGLCREATEFRAMEBUFFERSPROC,createBuffers,glCreateFramebuffers);
        XR_LAYER_PROC(PFNGLNAMEDFRAMEBUFFERTEXTUREPROC,attach,glNamedFramebufferTexture);
        XR_LAYER_PROC(PFNGLNAMEDFRAMEBUFFERTEXTURELAYERPROC,attachLayer,glNamedFramebufferTextureLayer);
        XR_LAYER_PROC(PFNGLCHECKNAMEDFRAMEBUFFERSTATUSPROC,status,glCheckNamedFramebufferStatus);
        XR_LAYER_PROC(PFNGLGETNAMEDFRAMEBUFFERATTACHMENTPARAMETERIVPROC,query,glGetNamedFramebufferAttachmentParameteriv);
        XR_LAYER_PROC(PFNGLBLITNAMEDFRAMEBUFFERPROC,copy,glBlitNamedFramebuffer);
        XR_LAYER_PROC(PFNGLDRAWELEMENTSINSTANCEDBASEVERTEXPROC,issue,glDrawElementsInstancedBaseVertex);
#undef XR_LAYER_PROC

        // A presenter may choose sRGB. Keep the attachment encoding and all
        // four eight-bit channels identical for the entire swapchain lifetime.
        GLint encoding=0;
        for (const auto eye : eyes) {
            GLint format=0;
            query(eye,GL_COLOR_ATTACHMENT0,GL_FRAMEBUFFER_ATTACHMENT_COLOR_ENCODING,&format);
            if ((format!=GL_LINEAR && format!=GL_SRGB) || (encoding && encoding!=format)) return false;
            encoding=format;
            for (GLenum field : {GL_FRAMEBUFFER_ATTACHMENT_RED_SIZE,GL_FRAMEBUFFER_ATTACHMENT_GREEN_SIZE,
                                 GL_FRAMEBUFFER_ATTACHMENT_BLUE_SIZE,GL_FRAMEBUFFER_ATTACHMENT_ALPHA_SIZE}) {
                GLint bits=0;
                query(eye,GL_COLOR_ATTACHMENT0,field,&bits);
                if (bits!=8) return false;
            }
        }

        blit=copy;
        draw=issue;
        createTextures(GL_TEXTURE_2D_ARRAY,2,textures);
        createBuffers(3,fb);
        for (int i=0;i<2;++i) {
            const GLenum format=i ? GL_DEPTH24_STENCIL8 : (encoding==GL_SRGB ? GL_SRGB8_ALPHA8 : GL_RGBA8);
            allocate(textures[i],1,format,w,h,2);
            const GLenum attachment=i ? GL_DEPTH_STENCIL_ATTACHMENT : GL_COLOR_ATTACHMENT0;
            attach(fb[2],attachment,textures[i],0);
            for (int j=0;j<2;++j) attachLayer(fb[j],attachment,textures[i],0,j);
        }
        for (auto id : fb) {
            if (!id || status(id,GL_DRAW_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE) {
                release();
                failed=true;
                return false;
            }
        }
        width=w;
        height=h;
        failed=false;
        LOG(LOG_MINIMAL,"Native stereo layered targets ready: %ux%u per eye, sRGB=%u",w,h,unsigned(encoding==GL_SRGB));
        return true;
    }

    void submit() {
        if (!active || serial!=gDirectSerial || destination[0]==0 || destination[1]==0) return;
        if (!gFrameHasDraws) return;
        // Draw and read bindings are untouched. Disable conversion for a
        // bit-preserving blit of the already-encoded colour channels.
        const bool scissor=glIsEnabled(GL_SCISSOR_TEST);
        const bool srgb=glIsEnabled(GL_FRAMEBUFFER_SRGB);
        if (scissor) glDisable(GL_SCISSOR_TEST);
        if (srgb) glDisable(GL_FRAMEBUFFER_SRGB);
        for (int i=0;i<2;++i)
            blit(fb[i],destination[i],0,0,width,height,0,0,width,height,GL_COLOR_BUFFER_BIT,GL_NEAREST);
        if (srgb) glEnable(GL_FRAMEBUFFER_SRGB);
        if (scissor) glEnable(GL_SCISSOR_TEST);
    }
};
inline thread_local Targets targets;
inline thread_local stereo_draw::Demand demand;
inline thread_local bool indexed=false, issuing=false;

inline void Acquire(bool enabled, EyeHandlePair& eyes) {
    auto& t=targets;
    if (t.serial!=gDirectSerial || !t.destination[0]) {
        const bool needed=demand.Next(stereo_draw::TooieUS(HEADER),kEyeWidth,kEyeHeight);
        const bool wasActive=t.active;
        t.active=enabled && needed && t.create(kEyeWidth,kEyeHeight,eyes);
        if (wasActive!=t.active)
            LOG(LOG_MINIMAL,"Native stereo layer routing %s", t.active?"on":"off");
        t.serial=gDirectSerial;
        t.destination=eyes;
    }
    if (!t.active || t.destination!=eyes || t.width!=kEyeWidth || t.height!=kEyeHeight) {
        t.active=false;
        return;
    }
    eyes={t.fb[0],t.fb[1]};
    stereo_draw::state.resolve=[] { targets.submit(); };
}
}
#endif
