#include "RMGXRBackdropScreen.h"
#include "RMGXRFlatRepeat.h"
// One live texrect -> a cleared scratch tile -> owned angular mesh in both eyes.
// Never accumulate a complete image, retain a callback or reuse previous pixels.
inline GLuint gRasterPanoramaProgram=0,gRasterPanoramaVao=0,gRasterPanoramaVbo=0,gRasterPanoramaTexture=0,gRasterPanoramaFbo=0;
inline bool gRasterPanoramaFailed=false,gRasterPreviousWorld=false;
struct RasterPanoramaUniforms {GLint eye=-1,rays=-1,frame=-1,tile=-1,lens=-1,viewport=-1,canvas=-1;};
inline RasterPanoramaUniforms gRasterPanoramaUniforms;
inline void DestroyRasterPanorama(){
 if(gRasterPanoramaProgram)glDeleteProgram(gRasterPanoramaProgram);
 if(gRasterPanoramaVao)glDeleteVertexArrays(1,&gRasterPanoramaVao);
 if(gRasterPanoramaVbo)glDeleteBuffers(1,&gRasterPanoramaVbo);
 if(gRasterPanoramaTexture)glDeleteTextures(1,&gRasterPanoramaTexture);
 if(gRasterPanoramaFbo)glDeleteFramebuffers(1,&gRasterPanoramaFbo);
 gRasterPanoramaProgram=gRasterPanoramaVao=gRasterPanoramaVbo=gRasterPanoramaTexture=gRasterPanoramaFbo=0;
 gRasterPanoramaFailed=gRasterPreviousWorld=false;gRasterPanoramaUniforms={};raster_panorama::stream.Reset();
}
inline const char* RasterPanoramaVertex(){return R"GLSL(#version 330 core
layout(location=0)in vec3 direction;
uniform vec4 eye[4];
void main(){vec4 p=mat4(eye[0],eye[1],eye[2],eye[3])*vec4(direction,0.0);gl_Position=vec4(p.xy,.9999*p.w,p.w);}
)GLSL";}
inline const char* RasterPanoramaFragment(){return R"GLSL(#version 330 core
out vec4 skyColor;
uniform sampler2D canvas;
uniform vec4 rays[3];
uniform vec4 frame,tile,lens,viewport;
void main(){
 vec2 n=2.0*(gl_FragCoord.xy-viewport.xy)/viewport.zw-1.0;
 vec3 d=mat3(rays[0].xyz,rays[1].xyz,rays[2].xyz)*vec3(n,1.0);
 float angle=atan(d.x,-d.z);
 float u=fract(angle*lens.x/6.28318530718+.5);
 vec2 source=vec2(mix(frame.x,frame.z,u),(d.y/max(length(d.xz),.000001)-lens.z)/lens.y);
 source.y=clamp(source.y,frame.y+lens.w,frame.w-lens.w);
 // Half-open domains give exactly one owner at every seam. Geometry overlaps
 // slightly to cover angular chord error, never overlapping image ownership.
 if(source.x<tile.x||source.x>=tile.z||source.y<tile.y||source.y>=tile.w)discard;
 vec2 uv=(source-tile.xy)/(tile.zw-tile.xy);
 skyColor=texture(canvas,uv);
}
)GLSL";}
struct RasterPanoramaState:SkyGlState {
 GLint srcRgb=0,dstRgb=0,srcAlpha=0,dstAlpha=0,eqRgb=0,eqAlpha=0,buffer=0;
 GLfloat clear[4]{};
 RasterPanoramaState(){glGetIntegerv(GL_BLEND_SRC_RGB,&srcRgb);glGetIntegerv(GL_BLEND_DST_RGB,&dstRgb);glGetIntegerv(GL_BLEND_SRC_ALPHA,&srcAlpha);glGetIntegerv(GL_BLEND_DST_ALPHA,&dstAlpha);glGetIntegerv(GL_BLEND_EQUATION_RGB,&eqRgb);glGetIntegerv(GL_BLEND_EQUATION_ALPHA,&eqAlpha);glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&buffer);glGetFloatv(GL_COLOR_CLEAR_VALUE,clear);}
 ~RasterPanoramaState(){glBlendFuncSeparate(srcRgb,dstRgb,srcAlpha,dstAlpha);glBindBuffer(GL_ARRAY_BUFFER,buffer);glClearColor(clear[0],clear[1],clear[2],clear[3]);}
};
inline bool CreateRasterPanorama(){
 if(gRasterPanoramaFailed)return false;
 if(gRasterPanoramaProgram&&gRasterPanoramaFbo)return true;
 GLuint shaders[2]{};bool good=true;
 for(unsigned i=0;i<2;++i){shaders[i]=glCreateShader(i?GL_FRAGMENT_SHADER:GL_VERTEX_SHADER);const char* source=i?RasterPanoramaFragment():RasterPanoramaVertex();glShaderSource(shaders[i],1,&source,nullptr);glCompileShader(shaders[i]);GLint ok=0;glGetShaderiv(shaders[i],GL_COMPILE_STATUS,&ok);good=good&&ok;}
 if(good){gRasterPanoramaProgram=glCreateProgram();for(auto s:shaders)glAttachShader(gRasterPanoramaProgram,s);glLinkProgram(gRasterPanoramaProgram);GLint ok=0;glGetProgramiv(gRasterPanoramaProgram,GL_LINK_STATUS,&ok);good=ok!=0;}
 for(auto s:shaders)if(s)glDeleteShader(s);
 if(good){
  auto location=[&](const char* n){return glGetUniformLocation(gRasterPanoramaProgram,n);};
  gRasterPanoramaUniforms={location("eye"),location("rays"),location("frame"),location("tile"),location("lens"),location("viewport"),location("canvas")};
  glGenVertexArrays(1,&gRasterPanoramaVao);glGenBuffers(1,&gRasterPanoramaVbo);glGenTextures(1,&gRasterPanoramaTexture);glGenFramebuffers(1,&gRasterPanoramaFbo);
  good=gRasterPanoramaVao&&gRasterPanoramaVbo&&gRasterPanoramaTexture&&gRasterPanoramaFbo;
  if(good){
   glBindTexture(GL_TEXTURE_2D,gRasterPanoramaTexture);glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);
   glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,2048,64,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
   glBindFramebuffer(GL_DRAW_FRAMEBUFFER,gRasterPanoramaFbo);glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,gRasterPanoramaTexture,0);
   good=glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
  }
 }
 if(!good){DestroyRasterPanorama();gRasterPanoramaFailed=true;return false;}
 return true;
}
inline void ObserveDirectRDPBackdrop(){
 const char* flag=::rmgxr::frame_environment::Get(::rmgxr::frame_environment::Key::RASTER_PANORAMA);
 const char* flat=::rmgxr::frame_environment::Get(::rmgxr::frame_environment::Key::FLAT_REPEAT);
 const bool collect=(flag&&flag[0]=='1')||(flat&&flat[0]=='1');
 auto& tile=raster_panorama::drawTile;
 // Shared-classified full-width pixel strips, including CI/I/RGBA one-cycle
 // layers. This is a separate proof from the contiguous COPY row learner.
 if(flat&&flat[0]=='1'&&::rmgxr::backdrop_screen::current.enabled&&tile.valid&&!tile.command.copy&&
    tile.phasePeriod>0&&gRasterPreviousWorld&&!overlay::gSharedPhase.world&&
    !gDP.otherMode.depthCompare&&!gDP.otherMode.depthUpdate&&gDP.otherMode.depthSource==G_ZS_PIXEL&&
    gDP.otherMode.cycleType<G_CYC_COPY&&gDP.colorImage.width==VI.width&&gDP.colorImage.address!=gDP.depthImageAddress){
    raster_panorama::Command c;c.source=gDP.textureImage.address;c.format=gDP.textureImage.format;c.size=gDP.textureImage.size;
    c.x=gDP.scissor.ulx;c.y=gDP.scissor.uly;c.w=gDP.scissor.lrx-c.x;c.h=gDP.scissor.lry-c.y;
    c.width=unsigned(std::max(0.f,c.w));c.height=unsigned(std::max(0.f,c.h));c.screenStrip=true;
    const auto* textureTile=gSP.textureTile[0];
    const unsigned mask=textureTile?textureTile->masks:0;
    const float texelPeriod=(mask&&mask<16?float(1u<<mask):float(gDP.textureImage.width))*(textureTile&&textureTile->mirrors?2.f:1.f);
    c.wrapPhase=tile.phase;c.wrapPhaseValid=true;c.phasePeriod=tile.phasePeriod*texelPeriod;c.slope0=tile.slope0;c.slope1=tile.slope1;
    auto candidate=tile;candidate.command=c;
    if(::rmgxr::flat_repeat::Valid(candidate,VI.width,VI.height)){tile.command=c;return;}
 }
 if(!collect||!tile.valid||tile.command.copy||overlay::gSharedPhase.world||
    gDP.otherMode.cycleType!=G_CYC_COPY||gDP.textureImage.format!=G_IM_FMT_CI||gDP.textureImage.size!=G_IM_SIZ_8b||
    gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||gDP.colorImage.width!=VI.width||gDP.colorImage.address==gDP.depthImageAddress)return;
 if(raster_panorama::stream.Observe(SharedRomKey(),VI.width,VI.height,gDP.textureImage.address,gDP.textureImage.width,tile.pixels)){
  raster_panorama::Command inferred;
  if(gRasterPreviousWorld&&raster_panorama::stream.Current(inferred,RDRAMSize))tile.command=inferred;
 }
}
template<class Draw> bool DrawRasterPanorama(GLint program,Draw&&draw,bool ndc,unsigned route){
 const char* flag=::rmgxr::frame_environment::Get(::rmgxr::frame_environment::Key::RASTER_PANORAMA);
 if(!flag||flag[0]!='1'||route==2||ndc||!gRasterPreviousWorld||overlay::gSharedPhase.world||!raster_panorama::drawTile.valid||
    !gNativeCamera||!gExternalTargets||gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||gDP.colorImage.width!=VI.width||gDP.colorImage.address==gDP.depthImageAddress)return false;
 camera::Matrix inverse{};if(!gSharedLens.Get(SharedRomKey(),inverse))return false;
 raster_panorama::Plan plan;if(!raster_panorama::MakePlan(raster_panorama::drawTile,VI.width,VI.height,inverse,plan))return false;
 const auto& command=raster_panorama::drawTile.command;
 if(gDP.scissor.ulx>command.x+.5f||gDP.scissor.uly>command.y+.5f||gDP.scissor.lrx<command.x+command.w-.5f||gDP.scissor.lry<command.y+command.h-.5f)return false;

 std::array<sky::RayMatrix,2>rays{};for(unsigned eye=0;eye<2;++eye)if(!sky::Unproject(gNativeClipFromGameView[eye],rays[eye]))return false;
 auto slot=[&](uniform_locations::Slot s){return UniformLocation(unsigned(program),s);};
 const GLint enabled=slot(uniform_locations::Slot::DirectProjectionEnabled),matrix=slot(uniform_locations::Slot::DirectClipFromPlane),mapping=slot(uniform_locations::Slot::DirectSourceToNdc);
 if(enabled<0||matrix<0||mapping<0||!EnsureTargets()||!ClearTargetsIfNeeded())return false;
 const auto mesh=raster_panorama::Mesh(plan);if(mesh.empty())return false;
 RasterPanoramaState state;if(state.eqRgb!=GL_FUNC_ADD||state.eqAlpha!=GL_FUNC_ADD)return false;if(!CreateRasterPanorama())return false;
 glBindFramebuffer(GL_DRAW_FRAMEBUFFER,gRasterPanoramaFbo);glViewport(0,0,2048,64);
 for(auto cap:SkyGlState::caps)glDisable(cap);glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glDepthMask(GL_FALSE);
 const bool opaque=!state.enabled[2]&&!gDP.otherMode.alphaCompare;
 glClearColor(0,0,0,opaque?1.f:0.f);glClear(GL_COLOR_BUFFER_BIT);glEnable(GL_BLEND);glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
 if(opaque){glDisable(GL_BLEND);glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_FALSE);}
 glBindTexture(GL_TEXTURE_2D,state.texture);glUseProgram(program);glBindVertexArray(state.vao);ResetStereoPass(program);
 const auto& b=plan.tile;camera::Matrix capture{};capture[0]=2/(b[2]-b[0]);capture[5]=2/(b[3]-b[1]);capture[12]=-(b[2]+b[0])/(b[2]-b[0]);capture[13]=-(b[3]+b[1])/(b[3]-b[1]);capture[15]=1;
 const auto source=raster_mapping::SourceToNdc(VI.width,VI.height,false);
 SetIntegerUniform(program,uniform_locations::Slot::DirectProjectionEnabled,1);glUniform4fv(matrix,4,capture.data());glUniform4fv(mapping,1,source.data());draw();ResetStereoPass(program);glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glEnable(GL_BLEND);
 glUseProgram(gRasterPanoramaProgram);glBindVertexArray(gRasterPanoramaVao);glBindBuffer(GL_ARRAY_BUFFER,gRasterPanoramaVbo);
 glBufferData(GL_ARRAY_BUFFER,mesh.size()*sizeof(raster_panorama::Vertex),mesh.data(),GL_STREAM_DRAW);glEnableVertexAttribArray(0);glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(raster_panorama::Vertex),nullptr);
 glBindTexture(GL_TEXTURE_2D,gRasterPanoramaTexture);glUniform1i(gRasterPanoramaUniforms.canvas,0);
 glUniform4fv(gRasterPanoramaUniforms.frame,1,plan.frame.data());glUniform4fv(gRasterPanoramaUniforms.tile,1,plan.tile.data());
 const float lens[]={float(plan.repeats),plan.vertical,plan.offset,1.f/VI.height};const float viewport[]={0,0,float(kEyeWidth),float(kEyeHeight)};
 glUniform4fv(gRasterPanoramaUniforms.lens,1,lens);glUniform4fv(gRasterPanoramaUniforms.viewport,1,viewport);glBlendFuncSeparate(GL_ONE,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
 for(unsigned eye=0;eye<2;++eye){glBindFramebuffer(GL_DRAW_FRAMEBUFFER,gEyeFramebuffers[gRenderBank][eye]);glViewport(0,0,kEyeWidth,kEyeHeight);glUniform4fv(gRasterPanoramaUniforms.eye,4,gNativeClipFromGameView[eye].data());glUniform4fv(gRasterPanoramaUniforms.rays,3,rays[eye].data());inspector::ObserveDraw([&]{glDrawArrays(GL_TRIANGLES,0,GLsizei(mesh.size()));},[&]{return eye?inspector::Pass::RightEye:inspector::Pass::LeftEye;});inspector::RouteCover(eye,inspector::Cover::RasterPanorama);}
 ++gDirectPairs;gFrameHasDraws=true;
 static unsigned notes=0;if(notes++<6)LOG(LOG_MINIMAL,"0.91B RASTER-PANORAMA source=%x image=%ux%u frame=%.2f/%.2f/%.2f/%.2f repeats=%u; live strip, no merged image",raster_panorama::drawTile.command.source,raster_panorama::drawTile.command.width,raster_panorama::drawTile.command.height,raster_panorama::drawTile.command.x,raster_panorama::drawTile.command.y,raster_panorama::drawTile.command.w,raster_panorama::drawTile.command.h,plan.repeats);
 return true;
}
