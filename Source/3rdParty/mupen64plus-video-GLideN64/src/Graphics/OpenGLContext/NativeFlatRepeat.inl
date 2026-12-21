// Legacy COPY uses scratch tiles; screen strips continue live source UVs.
// No dome, edge stretching, full background image or retained draw callbacks.
inline GLuint gFlatRepeatProgram=0,gFlatRepeatVao=0,gFlatRepeatVbo=0,gFlatRepeatTexture=0,gFlatRepeatFbo=0;
inline GLint gFlatRepeatEye=-1,gFlatRepeatCanvas=-1;
inline bool gFlatRepeatFailed=false;
inline ::rmgxr::flat_repeat::PhaseControl gFlatRepeatPhase;
inline ::rmgxr::flat_repeat::StripPhases gFlatStripPhases;
inline void DestroyFlatRepeat(){
 if(gFlatRepeatProgram)glDeleteProgram(gFlatRepeatProgram);
 if(gFlatRepeatVao)glDeleteVertexArrays(1,&gFlatRepeatVao);
 if(gFlatRepeatVbo)glDeleteBuffers(1,&gFlatRepeatVbo);
 if(gFlatRepeatTexture)glDeleteTextures(1,&gFlatRepeatTexture);
 if(gFlatRepeatFbo)glDeleteFramebuffers(1,&gFlatRepeatFbo);
 gFlatRepeatProgram=gFlatRepeatVao=gFlatRepeatVbo=gFlatRepeatTexture=gFlatRepeatFbo=0;
 gFlatRepeatEye=gFlatRepeatCanvas=-1;gFlatRepeatFailed=false;gFlatRepeatPhase.Reset();gFlatStripPhases.Reset();
}
inline bool CreateFlatRepeat(){
 if(gFlatRepeatFailed)return false;if(gFlatRepeatProgram&&gFlatRepeatFbo)return true;
 const char*vs=R"GLSL(#version 330 core
layout(location=0)in vec4 xyuv;out vec2 uv;uniform vec4 eye[4];
void main(){vec4 p=mat4(eye[0],eye[1],eye[2],eye[3])*vec4(xyuv.xy,0,1);gl_Position=vec4(p.xy,0,p.w);uv=xyuv.zw;}
)GLSL";
 const char*fs=R"GLSL(#version 330 core
in vec2 uv;out vec4 color;uniform sampler2D canvas;
void main(){color=texture(canvas,uv);}
)GLSL";
 GLuint shaders[2]{};bool good=true;
 for(unsigned i=0;i<2;++i){shaders[i]=glCreateShader(i?GL_FRAGMENT_SHADER:GL_VERTEX_SHADER);if(!shaders[i]){good=false;continue;}const char*source=i?fs:vs;glShaderSource(shaders[i],1,&source,nullptr);glCompileShader(shaders[i]);GLint ok=0;glGetShaderiv(shaders[i],GL_COMPILE_STATUS,&ok);good=good&&ok;}
 if(good){gFlatRepeatProgram=glCreateProgram();good=gFlatRepeatProgram!=0;if(good){for(auto s:shaders)glAttachShader(gFlatRepeatProgram,s);glLinkProgram(gFlatRepeatProgram);GLint ok=0;glGetProgramiv(gFlatRepeatProgram,GL_LINK_STATUS,&ok);good=ok!=0;}}
 for(auto s:shaders)if(s)glDeleteShader(s);
 if(good){
  gFlatRepeatEye=glGetUniformLocation(gFlatRepeatProgram,"eye");gFlatRepeatCanvas=glGetUniformLocation(gFlatRepeatProgram,"canvas");
  glGenVertexArrays(1,&gFlatRepeatVao);glGenBuffers(1,&gFlatRepeatVbo);glGenTextures(1,&gFlatRepeatTexture);glGenFramebuffers(1,&gFlatRepeatFbo);
  good=gFlatRepeatEye>=0&&gFlatRepeatCanvas>=0&&gFlatRepeatVao&&gFlatRepeatVbo&&gFlatRepeatTexture&&gFlatRepeatFbo;
  if(good){glBindTexture(GL_TEXTURE_2D,gFlatRepeatTexture);glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,2048,64,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
   glBindFramebuffer(GL_DRAW_FRAMEBUFFER,gFlatRepeatFbo);glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,gFlatRepeatTexture,0);good=glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
  }
 }
 if(!good){DestroyFlatRepeat();gFlatRepeatFailed=true;return false;}return true;
}
template<class Draw>bool DrawFlatRepeat(GLint program,Draw&&draw,bool ndc,unsigned route,const std::array<camera::Matrix,2>* sky=nullptr){
 const char*flag=::rmgxr::frame_environment::Get(::rmgxr::frame_environment::Key::FLAT_REPEAT);
 if(!flag||flag[0]!='1'||route==2||ndc||!gRasterPreviousWorld||overlay::gSharedPhase.world||!gNativeCamera||!gExternalTargets||
    gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||(!raster_panorama::drawTile.command.screenStrip&&gDP.otherMode.cycleType!=G_CYC_COPY)||gDP.colorImage.width!=VI.width||gDP.colorImage.address==gDP.depthImageAddress)return false;
 if(!::rmgxr::flat_repeat::Valid(raster_panorama::drawTile,VI.width,VI.height))return false;
 const auto&c=raster_panorama::drawTile.command;
 if(c.screenStrip&&(!::rmgxr::backdrop_screen::current.enabled||gDP.otherMode.cycleType>=G_CYC_COPY))return false;
 if(c.screenStrip&&::rmgxr::backdrop_screen::current.copies==0&&::rmgxr::backdrop_screen::current.parallax==1.f){
  gFlatStripPhases.Update(gDirectSerial,SharedRomKey(),raster_panorama::drawTile,1.f);return false;
 }
 if(!::rmgxr::flat_repeat::SourceSafe(c,VI.width,VI.height,gDP.colorImage.address,gDP.colorImage.size,gDP.depthImageAddress))return false;
 if(gDP.scissor.ulx>c.x+.5f||gDP.scissor.uly>c.y+.5f||gDP.scissor.lrx<c.x+c.w-.5f||gDP.scissor.lry<c.y+c.h-.5f)return false;
 auto slot=[&](uniform_locations::Slot s){return UniformLocation(unsigned(program),s);};
 const GLint enabled=slot(uniform_locations::Slot::DirectProjectionEnabled),matrix=slot(uniform_locations::Slot::DirectClipFromPlane),mapping=slot(uniform_locations::Slot::DirectSourceToNdc);
 const GLint textureOffset=c.screenStrip?slot(uniform_locations::Slot::BackgroundTexOffset):-1;
 if(enabled<0||matrix<0||mapping<0||(c.screenStrip&&textureOffset<0)||!EnsureTargets())return false;
 std::array<camera::Matrix,2>planes{};camera::Matrix inverse{};const bool lens=gSharedLens.Get(SharedRomKey(),inverse);
 for(unsigned e=0;e<2;++e){
  if(sky)planes[e]=(*sky)[e];
  else if(::rmgxr::backdrop_screen::current.enabled)planes[e]=::rmgxr::backdrop_screen::current.clip[e];
  else if(lens){if(!backdrop::RotationOnly(inverse,gNativeClipFromGameView[e],planes[e]))return false;}
  else {planes[e]=gDirectProjection[e];if(planes[e][15]<=.000001f)return false;for(float v:planes[e])if(!std::isfinite(v))return false;}
 }
 const auto&settings=::rmgxr::backdrop_screen::current;
 const float shift=c.screenStrip?gFlatStripPhases.Update(gDirectSerial,SharedRomKey(),raster_panorama::drawTile,settings.parallax):gFlatRepeatPhase.Update(gDirectSerial,SharedRomKey(),c,settings.parallax);
 // A repeated screen snapshot has unrelated left/right edges. Continue the
 // original texture field across each adjacent plane instead: local source UV
 // plus the copy's full pixel displacement, using the original sampler rules.
 if(c.screenStrip){
  // Advancing a clamped image outside its authored UV range stretches its
  // edge texels. Only periodic source samplers can continue across copies.
  bool continuous=true;
  for(unsigned t=0;t<2;++t)if(std::abs(t?c.slope1:c.slope0)>1e-6f){
   const auto*tile=gSP.textureTile[t];
   if(!tile||!tile->masks||tile->clamps)continuous=false;
  }
  if(!ClearTargetsIfNeeded())return false;
  RasterPanoramaState state;if(state.eqRgb!=GL_FUNC_ADD||state.eqAlpha!=GL_FUNC_ADD)return false;
  GLint scissor[4]{};glGetIntegerv(GL_SCISSOR_BOX,scissor);
  const auto source=raster_mapping::SourceToNdc(VI.width,VI.height,false);
  glDisable(GL_DEPTH_TEST);glDepthMask(GL_FALSE);glDisable(GL_CULL_FACE);
  for(unsigned i=5;i<SkyGlState::caps.size();++i)glDisable(SkyGlState::caps[i]);
  SetIntegerUniform(program,uniform_locations::Slot::DirectProjectionEnabled,1);glUniform4fv(mapping,1,source.data());
  for(unsigned e=0;e<2;++e){
   glBindFramebuffer(GL_DRAW_FRAMEBUFFER,gEyeFramebuffers[gRenderBank][e]);glViewport(0,0,kEyeWidth,kEyeHeight);
   for(int copy=-int(settings.copies);copy<=int(settings.copies);++copy){
    auto plane=planes[e];const float pixels=copy*c.w,dx=2*pixels/VI.width;
    for(unsigned i=0;i<4;++i)plane[12+i]+=plane[i]*dx;
    glUniform4fv(matrix,4,plane.data());
    const float uvPixels=(continuous?pixels:0.f)-shift;
    const float offset[]{uvPixels*c.slope0,0,uvPixels*c.slope1,0};glUniform4fv(textureOffset,1,offset);
    if(state.enabled[3]){const auto box=raster_mapping::ProjectScissor(state.viewport,scissor,source,plane.data(),kEyeWidth,kEyeHeight);glEnable(GL_SCISSOR_TEST);glScissor(box[0],box[1],box[2],box[3]);}
    draw();
   }
   inspector::RouteCover(e,inspector::Cover::FlatRepeat);
  }
  const float zero[4]{};glUniform4fv(textureOffset,1,zero);ResetStereoPass(program);glScissor(scissor[0],scissor[1],scissor[2],scissor[3]);
  ++gDirectPairs;gFrameHasDraws=true;
  static unsigned notes[2]{};if(notes[continuous?1:0]++<6)LOG(LOG_MINIMAL,"0.98C SAMPLER-AWARE-STRIP copies=%u speed=%.3f texture-period=%.3f continuous=%u; clamped artwork keeps authored UVs per copy",2*settings.copies+1,settings.parallax,c.phasePeriod,unsigned(continuous));
  return true;
 }
 ::rmgxr::flat_repeat::Plan plan;if(!::rmgxr::flat_repeat::Make(raster_panorama::drawTile,VI.width,VI.height,plan,settings.copies,shift))return false;
 if(!ClearTargetsIfNeeded())return false;
 RasterPanoramaState state;if(state.eqRgb!=GL_FUNC_ADD||state.eqAlpha!=GL_FUNC_ADD||!CreateFlatRepeat())return false;
 glBindFramebuffer(GL_DRAW_FRAMEBUFFER,gFlatRepeatFbo);glViewport(0,0,2048,64);
 for(auto cap:SkyGlState::caps)glDisable(cap);glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glDepthMask(GL_FALSE);
 const bool opaque=!state.enabled[2]&&!gDP.otherMode.alphaCompare;
 glClearColor(0,0,0,opaque?1.f:0.f);glClear(GL_COLOR_BUFFER_BIT);glEnable(GL_BLEND);glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
 if(opaque){glDisable(GL_BLEND);glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_FALSE);}
 glBindTexture(GL_TEXTURE_2D,state.texture);glUseProgram(program);glBindVertexArray(state.vao);ResetStereoPass(program);
 const auto&b=plan.tile;camera::Matrix capture{};capture[0]=2/(b[2]-b[0]);capture[5]=2/(b[3]-b[1]);capture[12]=-(b[2]+b[0])/(b[2]-b[0]);capture[13]=-(b[3]+b[1])/(b[3]-b[1]);capture[15]=1;
 const auto source=raster_mapping::SourceToNdc(VI.width,VI.height,false);SetIntegerUniform(program,uniform_locations::Slot::DirectProjectionEnabled,1);glUniform4fv(matrix,4,capture.data());glUniform4fv(mapping,1,source.data());
 draw();
 ResetStereoPass(program);
 glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glEnable(GL_BLEND);glBlendFuncSeparate(GL_ONE,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
 glUseProgram(gFlatRepeatProgram);glBindVertexArray(gFlatRepeatVao);glBindBuffer(GL_ARRAY_BUFFER,gFlatRepeatVbo);glBufferData(GL_ARRAY_BUFFER,plan.mesh.size()*sizeof(::rmgxr::flat_repeat::Vertex),plan.mesh.data(),GL_STREAM_DRAW);glEnableVertexAttribArray(0);glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,sizeof(::rmgxr::flat_repeat::Vertex),nullptr);
 glBindTexture(GL_TEXTURE_2D,gFlatRepeatTexture);glUniform1i(gFlatRepeatCanvas,0);
 for(unsigned e=0;e<2;++e){glBindFramebuffer(GL_DRAW_FRAMEBUFFER,gEyeFramebuffers[gRenderBank][e]);glViewport(0,0,kEyeWidth,kEyeHeight);glUniform4fv(gFlatRepeatEye,4,planes[e].data());inspector::ObserveDraw([&]{glDrawArrays(GL_TRIANGLES,0,GLsizei(plan.mesh.size()));},[&]{return e?inspector::Pass::RightEye:inspector::Pass::LeftEye;});inspector::RouteCover(e,inspector::Cover::FlatRepeat);}
 ++gDirectPairs;gFrameHasDraws=true;static unsigned notes=0;static int lastCopies=-1;static float lastSpeed=-1;
 if(notes<6||lastCopies!=int(settings.copies)||lastSpeed!=settings.parallax){++notes;lastCopies=int(settings.copies);lastSpeed=settings.parallax;LOG(LOG_MINIMAL,"0.97D FLAT-REPEAT strip=%u image=%ux%u copies=%u speed=%.3f phase-valid=%u shift=%.3f custom-screen=%u; no dome or vertical extension",unsigned(c.screenStrip),c.width,c.height,2*settings.copies+1,settings.parallax,unsigned(c.wrapPhaseValid),shift,unsigned(settings.enabled));}
 return true;
}
