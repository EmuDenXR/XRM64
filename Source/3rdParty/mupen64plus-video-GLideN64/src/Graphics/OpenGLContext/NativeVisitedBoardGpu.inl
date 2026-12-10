// Owned bounded tile images. Source callbacks run only synchronously during
// the original live background draw; none are stored for later replay.
struct VisitedImage {std::uint64_t key=0,age=0;GLuint texture=0;unsigned width=0,height=0;};
inline std::vector<VisitedImage> gVisitedImages;
inline GLuint gVisitedProgram=0,gVisitedVao=0,gVisitedVbo=0,gVisitedFbo=0;
inline GLint gVisitedEye=-1,gVisitedLens=-1,gVisitedClip=-1,gVisitedCanvas=-1;
inline bool gVisitedFailed=false;
inline const char*gVisitedCaptureReason="idle";
inline GLint gVisitedProbeSrc=0,gVisitedProbeDst=0;
inline unsigned gVisitedCaptures=0;
inline bool VisitedIndexedBlendAvailable(){
#ifdef IS_GL_FUNCTION_VALID
    return IS_GL_FUNCTION_VALID(Enablei)&&IS_GL_FUNCTION_VALID(Disablei);
#else
    return true; // Core 3.3 GPU fixture provides these entry points directly.
#endif
}
inline std::size_t VisitedBytes(){std::size_t n=0;for(const auto&i:gVisitedImages)n+=std::size_t(i.width)*i.height*4;return n;}
inline void PruneVisitedImages(std::uint64_t keepAge=0){
    for(auto it=gVisitedImages.begin();it!=gVisitedImages.end();){
        if(!keepAge||it->age!=keepAge){glDeleteTextures(1,&it->texture);it=gVisitedImages.erase(it);}else ++it;
    }
}
inline void DestroyVisitedGpu(){
    PruneVisitedImages();
    if(gVisitedProgram)glDeleteProgram(gVisitedProgram);
    if(gVisitedVao)glDeleteVertexArrays(1,&gVisitedVao);
    if(gVisitedVbo)glDeleteBuffers(1,&gVisitedVbo);
    if(gVisitedFbo)glDeleteFramebuffers(1,&gVisitedFbo);
    gVisitedProgram=gVisitedVao=gVisitedVbo=gVisitedFbo=0;gVisitedFailed=false;
    gVisitedEye=gVisitedLens=gVisitedClip=gVisitedCanvas=-1;
}
inline bool CreateVisitedGpu(){
    if(gVisitedFailed)return false;if(gVisitedProgram&&gVisitedFbo)return true;
    const char*vs=R"GLSL(#version 330 core
layout(location=0)in vec3 position;layout(location=1)in vec2 texcoord;
out vec3 viewPosition;out vec2 uv;uniform vec4 eye[4];
void main(){viewPosition=position;uv=texcoord;vec4 q=mat4(eye[0],eye[1],eye[2],eye[3])*vec4(position,1);gl_Position=vec4(q.xy,0,q.w);}
)GLSL";
    const char*fs=R"GLSL(#version 330 core
in vec3 viewPosition;in vec2 uv;out vec4 color;
uniform vec4 lens,clipBounds;uniform sampler2D canvas;
void main(){
    if(viewPosition.z>=-.0001)discard;
    vec2 source=(-viewPosition.xy/viewPosition.z-lens.zw)/lens.xy;
    // Only extend outside the live source window. Never paint over its pixels.
    if(source.x>=clipBounds.x&&source.x<=clipBounds.z&&source.y>=clipBounds.y&&source.y<=clipBounds.w)discard;
    color=vec4(texture(canvas,uv).rgb,1);
}
)GLSL";
    GLuint shaders[2]{};bool good=true;
    for(unsigned i=0;i<2;++i){shaders[i]=glCreateShader(i?GL_FRAGMENT_SHADER:GL_VERTEX_SHADER);if(!shaders[i]){good=false;continue;}const char*src=i?fs:vs;glShaderSource(shaders[i],1,&src,nullptr);glCompileShader(shaders[i]);GLint ok=0;glGetShaderiv(shaders[i],GL_COMPILE_STATUS,&ok);good=good&&ok;}
    if(good){gVisitedProgram=glCreateProgram();good=gVisitedProgram!=0;if(good){for(auto s:shaders)glAttachShader(gVisitedProgram,s);glLinkProgram(gVisitedProgram);GLint ok=0;glGetProgramiv(gVisitedProgram,GL_LINK_STATUS,&ok);good=ok!=0;}}
    for(auto s:shaders)if(s)glDeleteShader(s);
    if(good){
        gVisitedEye=glGetUniformLocation(gVisitedProgram,"eye");gVisitedLens=glGetUniformLocation(gVisitedProgram,"lens");gVisitedClip=glGetUniformLocation(gVisitedProgram,"clipBounds");gVisitedCanvas=glGetUniformLocation(gVisitedProgram,"canvas");
        glGenVertexArrays(1,&gVisitedVao);glGenBuffers(1,&gVisitedVbo);glGenFramebuffers(1,&gVisitedFbo);
        good=gVisitedEye>=0&&gVisitedLens>=0&&gVisitedClip>=0&&gVisitedCanvas>=0&&gVisitedVao&&gVisitedVbo&&gVisitedFbo;
    }
    if(!good){DestroyVisitedGpu();gVisitedFailed=true;}return good;
}
// Reject without restoring or writing any GL state. A failed candidate must
// not broadcast an indexed blend/color-mask state to other draw buffers.
struct VisitedBlendProbe {
    bool blend=false;GLint srcRgb=0,dstRgb=0,eqRgb=0;GLboolean color[4]{};
    VisitedBlendProbe(){blend=glIsEnabled(GL_BLEND);glGetIntegerv(GL_BLEND_SRC_RGB,&srcRgb);glGetIntegerv(GL_BLEND_DST_RGB,&dstRgb);glGetIntegerv(GL_BLEND_EQUATION_RGB,&eqRgb);glGetBooleanv(GL_COLOR_WRITEMASK,color);}
};
inline bool VisitedNoMemoryCoefficient(){
    // ShaderBlender1/2 use muxF=(0,1,0,0). With final force-blend off,
    // dstFactor selects muxF[last m1a]; cycle two can carry cycle one's
    // coefficient through entry zero. Reject every potentially nonzero path.
    if(gDP.otherMode.forceBlender)return false;
    if(gDP.otherMode.cycleType==G_CYC_1CYCLE)return gDP.otherMode.c1_m1a!=1;
    if(gDP.otherMode.cycleType==G_CYC_2CYCLE)return gDP.otherMode.c2_m1a>=2||
        (gDP.otherMode.c2_m1a==0&&gDP.otherMode.c1_m1a!=1&&gDP.otherMode.c1_m2a!=1);
    return false;
}
inline bool VisitedOpaque(const VisitedBlendProbe&s){
    if(gDP.otherMode.alphaCompare||!s.color[0]||!s.color[1]||!s.color[2])return false;
    if(!s.blend)return true;
    return s.eqRgb==GL_FUNC_ADD&&s.srcRgb==GL_ONE&&
        (s.dstRgb==GL_ZERO||(s.dstRgb==GL_SRC1_COLOR&&VisitedNoMemoryCoefficient()));
}
struct VisitedGpuState {
    GLint program=0,vao=0,fbo=0,viewport[4]{},active=0,texture=0,unpack=0,buffer=0;
    GLboolean depthMask=0;GLfloat clear[4]{};std::array<GLboolean,13> enabled{};
    VisitedGpuState(){
        glGetIntegerv(GL_CURRENT_PROGRAM,&program);glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&vao);glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&fbo);glGetIntegerv(GL_VIEWPORT,viewport);
        glGetIntegerv(GL_ACTIVE_TEXTURE,&active);glActiveTexture(GL_TEXTURE0);glGetIntegerv(GL_TEXTURE_BINDING_2D,&texture);
        glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING,&unpack);glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&buffer);glGetBooleanv(GL_DEPTH_WRITEMASK,&depthMask);glGetFloatv(GL_COLOR_CLEAR_VALUE,clear);
        for(unsigned i=0;i<SkyGlState::caps.size();++i)enabled[i]=glIsEnabled(SkyGlState::caps[i]);
    }
    void Disable(){for(auto cap:SkyGlState::caps)if(cap!=GL_BLEND)glDisable(cap);glDisablei(GL_BLEND,0);glDepthMask(GL_FALSE);}
    ~VisitedGpuState(){
        glUseProgram(program);glBindVertexArray(vao);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo);glViewport(viewport[0],viewport[1],viewport[2],viewport[3]);
        glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,texture);glActiveTexture(active);glBindBuffer(GL_PIXEL_UNPACK_BUFFER,unpack);glBindBuffer(GL_ARRAY_BUFFER,buffer);glDepthMask(depthMask);glClearColor(clear[0],clear[1],clear[2],clear[3]);
        for(unsigned i=0;i<SkyGlState::caps.size();++i){const auto cap=SkyGlState::caps[i];if(cap==GL_BLEND){if(enabled[i])glEnablei(cap,0);else glDisablei(cap,0);}else if(enabled[i])glEnable(cap);else glDisable(cap);}
    }
};
// pixels are source N64 raster coordinates, intersected with its scissor.
template<class Draw>bool CaptureVisitedImage(GLint program,Draw&&draw,std::uint64_t key,const std::array<float,4>&pixels){
    gVisitedCaptureReason="reuse";gVisitedProbeSrc=gVisitedProbeDst=0;
    for(auto&i:gVisitedImages)if(i.key==key){i.age=gDirectSerial;return true;}
    gVisitedCaptureReason="invalid-key-or-raster";if(!key||VI.width==0||VI.height==0)return false;
    gVisitedCaptureReason="indexed-blend-unavailable";if(!VisitedIndexedBlendAvailable())return false;
    const float w=pixels[2]-pixels[0],h=pixels[3]-pixels[1];
    gVisitedCaptureReason="tile-size";if(!std::isfinite(w)||!std::isfinite(h)||w<1||h<1||w>128||h>128)return false;
    const unsigned width=unsigned(std::ceil(w*2)),height=unsigned(std::ceil(h*2));
    const auto slot=[&](uniform_locations::Slot s){return UniformLocation(unsigned(program),s);};
    const GLint enabled=slot(uniform_locations::Slot::DirectProjectionEnabled),matrix=slot(uniform_locations::Slot::DirectClipFromPlane),mapping=slot(uniform_locations::Slot::DirectSourceToNdc);
    gVisitedCaptureReason="shader-uniforms";if(enabled<0||matrix<0||mapping<0)return false;
    const VisitedBlendProbe probe;gVisitedProbeSrc=probe.srcRgb;gVisitedProbeDst=probe.dstRgb;gVisitedCaptureReason="unsafe-blend-or-mask";if(!VisitedOpaque(probe))return false;
    VisitedGpuState state;gVisitedCaptureReason="gpu-program";if(!CreateVisitedGpu())return false;
    constexpr std::size_t budget=16*1024*1024;
    while(!gVisitedImages.empty()&&(gVisitedImages.size()>=128||VisitedBytes()+width*height*4>budget)){
        auto oldest=std::min_element(gVisitedImages.begin(),gVisitedImages.end(),[](const VisitedImage&a,const VisitedImage&b){return a.age<b.age;});
        if(oldest->age==gDirectSerial){gVisitedCaptureReason="budget-live-pinned";return false;}
        glDeleteTextures(1,&oldest->texture);gVisitedImages.erase(oldest);
    }
    gVisitedCaptureReason="texture-allocation";GLuint texture=0;glGenTextures(1,&texture);if(!texture)return false;
    glBindTexture(GL_TEXTURE_2D,texture);glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,width,height,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,gVisitedFbo);glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,texture,0);
    gVisitedCaptureReason="framebuffer-incomplete";if(glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE){glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,0,0);glDeleteTextures(1,&texture);return false;}
    glViewport(0,0,width,height);state.Disable();
    glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);
    glBindTexture(GL_TEXTURE_2D,state.texture);glUseProgram(program);glBindVertexArray(state.vao);ResetStereoPass(program);
    camera::Matrix capture{};capture[0]=float(VI.width)/w;capture[5]=float(VI.height)/h;
    capture[12]=(float(VI.width)-pixels[0]-pixels[2])/w;capture[13]=(pixels[1]+pixels[3]-float(VI.height))/h;capture[15]=1;
    const auto source=raster_mapping::SourceToNdc(VI.width,VI.height,false);
    SetIntegerUniform(program,uniform_locations::Slot::DirectProjectionEnabled,1);glUniform4fv(matrix,4,capture.data());glUniform4fv(mapping,1,source.data());
    draw();ResetStereoPass(program);
    glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,0,0);
    gVisitedImages.push_back({key,gDirectSerial,texture,width,height});gVisitedCaptureReason="captured";++gVisitedCaptures;return true;
}
inline unsigned RenderVisitedImages(const std::vector<::rmgxr::visited_board::Tile>&history,const camera::Matrix&raster,const ::rmgxr::telephoto::Plan&fit,const std::array<float,4>&pixels){
    if(!VisitedIndexedBlendAvailable()||gVisitedImages.empty()||history.empty()||raster[0]<=0||raster[5]<=0||VI.width==0||VI.height==0)return 0;
    GLboolean color[4];glGetBooleanv(GL_COLOR_WRITEMASK,color);if(!color[0]||!color[1]||!color[2])return 0;
    VisitedGpuState state;if(!CreateVisitedGpu())return 0;state.Disable();
    glUseProgram(gVisitedProgram);glBindVertexArray(gVisitedVao);glBindBuffer(GL_ARRAY_BUFFER,gVisitedVbo);
    glEnableVertexAttribArray(0);glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,5*sizeof(float),nullptr);
    glEnableVertexAttribArray(1);glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,5*sizeof(float),reinterpret_cast<const void*>(3*sizeof(float)));
    const std::array<float,4>lens{raster[0],raster[5],raster[12],raster[13]};
    const std::array<float,4>clip{2*pixels[0]/VI.width-1,1-2*pixels[3]/VI.height,2*pixels[2]/VI.width-1,1-2*pixels[1]/VI.height};
    glUniform4fv(gVisitedLens,1,lens.data());glUniform4fv(gVisitedClip,1,clip.data());glUniform1i(gVisitedCanvas,0);
    unsigned rendered=0;
    std::vector<const ::rmgxr::visited_board::Tile*>ordered;ordered.reserve(history.size());
    for(const auto&t:history)if(t.age!=gDirectSerial&&t.seen>=2)ordered.push_back(&t);
    std::stable_sort(ordered.begin(),ordered.end(),[](const auto*a,const auto*b){return a->age<b->age;});
    for(const auto*entry:ordered){const auto&t=*entry;
        // Only history, not a duplicate of any tile drawn live this frame.
        if(t.age==gDirectSerial)continue;
        const VisitedImage*image=nullptr;for(const auto&i:gVisitedImages)if(i.key==t.key){image=&i;break;}if(!image)continue;
        float vertices[6*5]{};unsigned n=0;
        for(unsigned corner:{0U,2U,1U,1U,2U,3U}){const auto&p=t.corners[corner];for(float v:p)vertices[n++]=v;vertices[n++]=(corner&1)?1.f:0.f;vertices[n++]=(corner&2)?0.f:1.f;}
        glBufferData(GL_ARRAY_BUFFER,sizeof(vertices),vertices,GL_STREAM_DRAW);glBindTexture(GL_TEXTURE_2D,image->texture);
        for(unsigned eye=0;eye<2;++eye){
            const auto matrix=::rmgxr::telephoto::ShiftView(gNativeClipFromGameView[eye],fit);
            glBindFramebuffer(GL_DRAW_FRAMEBUFFER,gEyeFramebuffers[gRenderBank][eye]);glViewport(0,0,kEyeWidth,kEyeHeight);glUniform4fv(gVisitedEye,4,matrix.data());
            inspector::ObserveDraw([&]{glDrawArrays(GL_TRIANGLES,0,6);},[&]{return eye?inspector::Pass::RightEye:inspector::Pass::LeftEye;});
        }++rendered;
    }
    if(rendered){++gDirectPairs;gFrameHasDraws=true;}return rendered;
}
