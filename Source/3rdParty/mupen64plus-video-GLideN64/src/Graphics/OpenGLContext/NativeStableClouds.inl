// Own bounded sprite images, never callbacks, source VAOs or display lists.
struct StableCloudImage{GLuint texture=0,fbo=0;std::uint64_t key=0;std::array<float,4>rect{},lens{};unsigned repeats=0;};
inline std::array<StableCloudImage,4>gStableClouds{};
inline GLuint gStableCloudProgram=0,gStableCloudVao=0;
inline std::uint64_t gStableSeed=0,gStableRendered=0,gStablePalette=0;
inline bool gStableReset=false,gStableFailed=false;
inline void ClearStableCloudImages(){
 for(auto&c:gStableClouds){if(c.fbo)glDeleteFramebuffers(1,&c.fbo);if(c.texture)glDeleteTextures(1,&c.texture);c={};}
 gStableSeed=gStableRendered=0;
}
inline void DestroyStableClouds(){ClearStableCloudImages();if(gStableCloudProgram)glDeleteProgram(gStableCloudProgram);if(gStableCloudVao)glDeleteVertexArrays(1,&gStableCloudVao);gStableCloudProgram=gStableCloudVao=0;gStablePalette=0;gStableReset=gStableFailed=false;}
inline void BeginStableSky(const ::rmgxr::gradient::Band&band){
 std::uint64_t hash=1469598103934665603ULL;for(const auto&row:{band.bottom,band.top})for(float value:row){hash^=std::uint64_t(std::lround(value*255));hash*=1099511628211ULL;}
 if(gStableReset||gStablePalette!=hash){ClearStableCloudImages();gStablePalette=hash;gStableReset=false;}
}
struct StableCloudGlState:SkyGlState{
 GLint srcRgb=0,dstRgb=0,srcAlpha=0,dstAlpha=0,eqRgb=0,eqAlpha=0;GLfloat clear[4]{};
 StableCloudGlState(){glGetIntegerv(GL_BLEND_SRC_RGB,&srcRgb);glGetIntegerv(GL_BLEND_DST_RGB,&dstRgb);glGetIntegerv(GL_BLEND_SRC_ALPHA,&srcAlpha);glGetIntegerv(GL_BLEND_DST_ALPHA,&dstAlpha);glGetIntegerv(GL_BLEND_EQUATION_RGB,&eqRgb);glGetIntegerv(GL_BLEND_EQUATION_ALPHA,&eqAlpha);glGetFloatv(GL_COLOR_CLEAR_VALUE,clear);}
 ~StableCloudGlState(){glBlendFuncSeparate(srcRgb,dstRgb,srcAlpha,dstAlpha);glClearColor(clear[0],clear[1],clear[2],clear[3]);}
};
inline bool CreateStableCloudProgram(){
 if(gStableCloudProgram)return true;if(gStableFailed)return false;
 const char*vertex=R"GLSL(#version 330 core
uniform vec4 cloudEye[4];uniform vec4 cloudRect;uniform vec4 cloudLens;uniform vec4 cloudWrap;
out vec2 cloudUv;
void main(){vec2 q=vec2(gl_VertexID&1,(gl_VertexID>>1)&1);cloudUv=q;vec2 n=mix(cloudRect.xy,cloudRect.zw,q);float a=n.x*.5*cloudWrap.x+cloudWrap.y;vec4 ray=vec4(sin(a),n.y*cloudLens.y+cloudLens.w,-cos(a),0);mat4 eye=mat4(cloudEye[0],cloudEye[1],cloudEye[2],cloudEye[3]);vec4 clip=eye*ray;gl_Position=vec4(clip.xy,clip.w,clip.w);}
)GLSL";
 const char*fragment=R"GLSL(#version 330 core
uniform sampler2D cloudImage;in vec2 cloudUv;out vec4 cloudColor;void main(){cloudColor=texture(cloudImage,cloudUv);}
)GLSL";
 GLuint shaders[2]{};bool valid=true;
 for(unsigned i=0;i<2;++i){shaders[i]=glCreateShader(i?GL_FRAGMENT_SHADER:GL_VERTEX_SHADER);const char*text=i?fragment:vertex;glShaderSource(shaders[i],1,&text,nullptr);glCompileShader(shaders[i]);GLint ok=0;glGetShaderiv(shaders[i],GL_COMPILE_STATUS,&ok);valid&=ok!=0;}
 if(valid){gStableCloudProgram=glCreateProgram();for(auto shader:shaders)glAttachShader(gStableCloudProgram,shader);glLinkProgram(gStableCloudProgram);GLint ok=0;glGetProgramiv(gStableCloudProgram,GL_LINK_STATUS,&ok);valid=ok!=0;}
 for(auto shader:shaders)if(shader)glDeleteShader(shader);
 if(!valid){if(gStableCloudProgram)glDeleteProgram(gStableCloudProgram);gStableCloudProgram=0;gStableFailed=true;return false;}
 glGenVertexArrays(1,&gStableCloudVao);return true;
}
template<class DrawFn>bool CaptureStableCloud(GLint program,DrawFn&&draw,bool ndc,const ::rmgxr::gradient::Band&band,const camera::Matrix&inverse){
 for(const auto&c:gStableClouds)if(c.texture&&c.key==band.material)return true;
 // Freeze the initial set; camera culling cannot add/remove instances later.
 if(gStableSeed&&gStableSeed!=gDirectSerial)return true;
 auto slot=std::find_if(gStableClouds.begin(),gStableClouds.end(),[](const auto&c){return !c.texture;});if(slot==gStableClouds.end())return true;
 if(band.sprite[2]<=band.sprite[0]||band.sprite[3]<=band.sprite[1]||inverse[14]>=-.00001f)return false;
 StableCloudGlState state;if(state.eqRgb!=GL_FUNC_ADD||state.eqAlpha!=GL_FUNC_ADD)return false;if(!CreateStableCloudProgram())return false;
 auto&c=*slot;c.key=band.material;c.rect=band.sprite;c.lens={inverse[0]/-inverse[14],inverse[5]/-inverse[14],inverse[12]/-inverse[14],inverse[13]/-inverse[14]};c.repeats=unsigned(std::clamp(std::ceil(6.28318530718f/(2*std::atan(c.lens[0]))),4.f,16.f));
 glGenTextures(1,&c.texture);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,c.texture);glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,256,128,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
 glGenFramebuffers(1,&c.fbo);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,c.fbo);glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,c.texture,0);
 if(glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE){glDeleteFramebuffers(1,&c.fbo);glDeleteTextures(1,&c.texture);c={};return false;}
 // Restore the live sampled material while the original callback is valid.
 glBindTexture(GL_TEXTURE_2D,state.texture);glActiveTexture(state.active);glViewport(0,0,256,128);for(auto cap:SkyGlState::caps)glDisable(cap);glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glDepthMask(GL_FALSE);glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT);glEnable(GL_BLEND);glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
 ResetStereoPass(program);const auto mapping=raster_mapping::SourceToNdc(VI.width,VI.height,ndc);camera::Matrix m{};m[0]=2/(c.rect[2]-c.rect[0]);m[5]=2/(c.rect[3]-c.rect[1]);m[10]=m[15]=1;m[12]=-(c.rect[2]+c.rect[0])/(c.rect[2]-c.rect[0]);m[13]=-(c.rect[3]+c.rect[1])/(c.rect[3]-c.rect[1]);
 glUniform4fv(glGetUniformLocation(program,"uRMGXRDirectSourceToNdc"),1,mapping.data());glUniform4fv(glGetUniformLocation(program,"uRMGXRDirectClipFromPlane"),4,m.data());SetIntegerUniform(program,uniform_locations::Slot::DirectProjectionEnabled,1);draw();ResetStereoPass(program);gStableSeed=gDirectSerial;
 LOG(LOG_MINIMAL,"0.47C stable cloud sprite captured to owned GPU image; no callbacks retained");return true;
}
inline void RenderStableClouds(){
 if(!overlay::gSharedPhase.sky){gStableReset=true;return;}
 if(!gNativeCamera||!gExternalTargets||gStableRendered==gDirectSerial||!gStableCloudProgram||!EnsureTargets()||!ClearTargetsIfNeeded())return;
 StableCloudGlState state;if(state.eqRgb!=GL_FUNC_ADD||state.eqAlpha!=GL_FUNC_ADD)return;glUseProgram(gStableCloudProgram);glBindVertexArray(gStableCloudVao);glActiveTexture(GL_TEXTURE0);for(auto cap:SkyGlState::caps)glDisable(cap);glEnable(GL_BLEND);glBlendFuncSeparate(GL_ONE,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);glDepthMask(GL_FALSE);glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glUniform1i(glGetUniformLocation(gStableCloudProgram,"cloudImage"),0);
 unsigned rendered=0;
 for(const auto&c:gStableClouds)if(c.texture){glBindTexture(GL_TEXTURE_2D,c.texture);glUniform4fv(glGetUniformLocation(gStableCloudProgram,"cloudRect"),1,c.rect.data());glUniform4fv(glGetUniformLocation(gStableCloudProgram,"cloudLens"),1,c.lens.data());
  for(unsigned eye=0;eye<2;++eye){glBindFramebuffer(GL_DRAW_FRAMEBUFFER,gEyeFramebuffers[gRenderBank][eye]);glViewport(0,0,kEyeWidth,kEyeHeight);glUniform4fv(glGetUniformLocation(gStableCloudProgram,"cloudEye"),4,gNativeClipFromGameView[eye].data());
   for(unsigned copy=0;copy<c.repeats;++copy){const std::array<float,4>wrap{6.28318530718f/c.repeats,copy*6.28318530718f/c.repeats,0,0};glUniform4fv(glGetUniformLocation(gStableCloudProgram,"cloudWrap"),1,wrap.data());glDrawArrays(GL_TRIANGLE_STRIP,0,4);++rendered;}
  }
 }
 if(rendered){gStableRendered=gDirectSerial;++gDirectPairs;gFrameHasDraws=true;}
}
