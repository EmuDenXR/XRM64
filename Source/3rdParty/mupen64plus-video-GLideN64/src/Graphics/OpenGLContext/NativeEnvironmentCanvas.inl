#include "RMGXRMixedRasterSky.h"
// Per-live-draw scratch surface, cleared before every callback. No merged image,
// previous-frame content, stored callback, ROM table or display-list replay.
inline GLuint gEnvironmentCanvasProgram=0,gEnvironmentCanvasVao=0,gEnvironmentCanvasTexture=0,gEnvironmentCanvasFramebuffer=0;
inline unsigned gEnvironmentCanvasSize=0;
inline bool gEnvironmentCanvasComplete=false;
struct EnvironmentCanvasUniforms{GLint canvas=-1,domain=-1,lens=-1,rays=-1,edgeFill=-1;};
inline EnvironmentCanvasUniforms gEnvironmentCanvasUniforms;
struct RetainedMixedSky {std::array<unsigned,4>targets{};unsigned targetCount=0,targetNext=0;bool HasTarget(unsigned address)const{for(unsigned i=0;i<targetCount;++i)if(targets[i]==address)return true;return false;}void ObserveTarget(unsigned address){if(HasTarget(address))return;targets[targetNext]=address;targetNext=(targetNext+1)%targets.size();targetCount=std::min(unsigned(targets.size()),targetCount+1);}
 GLuint texture=0;unsigned size=0,age=0,sourceDepth=0;int edgeFill=1;bool valid=false,live=false,painted=false,cameraValid=false,cameraUpdated=false,pendingCalibration=false;std::array<float,4>bounds{},lens{};camera::Matrix view{};};
inline RetainedMixedSky gRetainedMixedSky;
struct MixedSkyAudit {unsigned remaining=0,copies=0,paints=0,clears=0,inactive=0,basis=0,noCamera=0,skipped=0,resets=0,wrongTarget=0;};
inline MixedSkyAudit gMixedSkyAudit;
inline void ArmMixedSkyAudit(){gMixedSkyAudit={};gMixedSkyAudit.remaining=90;}

inline const bool gMixedClearHook=[](){::rmgxr::eye_clear::callback=+[](){gRetainedMixedSky.painted=false;if(gMixedSkyAudit.remaining)++gMixedSkyAudit.clears;};return true;}();
inline void ResetRetainedMixedSky(){gRetainedMixedSky.targetCount=gRetainedMixedSky.targetNext=0;if(gMixedSkyAudit.remaining)++gMixedSkyAudit.resets;gRetainedMixedSky.valid=false;gRetainedMixedSky.live=gRetainedMixedSky.painted=gRetainedMixedSky.cameraValid=gRetainedMixedSky.cameraUpdated=false;}
inline void EndRetainedMixedFrame(bool source,bool world){if(gMixedSkyAudit.remaining&&source){const auto&a=gMixedSkyAudit;const auto&h=gRetainedMixedSky;LOG(LOG_MINIMAL,"1.04S SKY-AUDIT serial=%llu keep=%u valid=%u live=%u painted=%u camera=%u age=%u copies=%u paints=%u clears=%u inactive=%u badBasis=%u noCamera=%u skipped=%u resets=%u wrongTarget=%u",static_cast<unsigned long long>(gDirectSerial),unsigned(world),unsigned(h.valid),unsigned(h.live),unsigned(h.painted),unsigned(h.cameraValid),h.age,a.copies,a.paints,a.clears,a.inactive,a.basis,a.noCamera,a.skipped,a.resets,a.wrongTarget);const unsigned remaining=a.remaining-1;gMixedSkyAudit={};gMixedSkyAudit.remaining=remaining;}if(source){if(!world||(++gRetainedMixedSky.age>600&&gRetainedMixedSky.edgeFill!=3))ResetRetainedMixedSky();gRetainedMixedSky.live=gRetainedMixedSky.painted=gRetainedMixedSky.cameraUpdated=false;}}
#include "NativeLiveRaster.inl"
inline void DestroyEnvironmentCanvas(){DestroyLiveRaster();if(gRetainedMixedSky.texture)glDeleteTextures(1,&gRetainedMixedSky.texture);gRetainedMixedSky={};
 if(gEnvironmentCanvasProgram)glDeleteProgram(gEnvironmentCanvasProgram);if(gEnvironmentCanvasVao)glDeleteVertexArrays(1,&gEnvironmentCanvasVao);if(gEnvironmentCanvasTexture)glDeleteTextures(1,&gEnvironmentCanvasTexture);if(gEnvironmentCanvasFramebuffer)glDeleteFramebuffers(1,&gEnvironmentCanvasFramebuffer);
 gEnvironmentCanvasProgram=gEnvironmentCanvasVao=gEnvironmentCanvasTexture=gEnvironmentCanvasFramebuffer=gEnvironmentCanvasSize=0;
 gEnvironmentCanvasComplete=false;gEnvironmentCanvasUniforms={};
}
// A source-image border is a finite sample, not authored detail at every
// longitude up to the pole. Resolve bounded edge colors per vertex, not with
// extra per-pixel texture scans; never stretch cloud fragments into rays.
inline const char*EnvironmentCanvasVertex(){return R"GLSL(#version 330 core
out vec2 skyNdc;flat out vec3 topEdge;flat out vec3 bottomEdge;
uniform sampler2D canvas;uniform int edgeFill;
void main(){
 vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);skyNdc=p*2.0-1.0;gl_Position=vec4(skyNdc,1.0,1.0);
 topEdge=bottomEdge=vec3(0.0);
 if(edgeFill!=0){float topL=1e10,bottomL=1e10;
  for(int i=0;i<8;++i){float u=(float(i)+.5)/8.;vec3 t=textureLod(canvas,vec2(u,1),0).rgb,b=textureLod(canvas,vec2(u,0),0).rgb;
   float tl=dot(t,vec3(.2126,.7152,.0722)),bl=dot(b,vec3(.2126,.7152,.0722));
   if(edgeFill==2||edgeFill==3){topEdge+=t*.125;bottomEdge+=b*.125;}
   else{if(tl<topL){topL=tl;topEdge=t;}if(bl<bottomL){bottomL=bl;bottomEdge=b;}}
  }
 }
}
)GLSL";}
inline const char*EnvironmentCanvasFragment(){return R"GLSL(#version 330 core
in vec2 skyNdc;out vec4 skyColor;flat in vec3 topEdge;flat in vec3 bottomEdge;
uniform int edgeFill;
uniform sampler2D canvas;uniform vec4 rays[3];
uniform vec4 canvasDomain;uniform vec4 canvasLens;
void main(){
 vec3 d=mat3(rays[0].xyz,rays[1].xyz,rays[2].xyz)*vec3(skyNdc,1.0);
 float horizontal=length(d.xz);
 float repeats=canvasLens.x;
 float angle=horizontal>.000001?atan(d.x,-d.z):0.0;
 float turn=angle*repeats/6.28318530718+.5+canvasLens.z;
 float u=edgeFill==3?1.-abs(mod(turn,2.)-1.):fract(turn);
 // Keep sky up and the ground tint below its horizon. No rotated pole faces.
 float sourceY=canvasLens.y*d.y/max(horizontal,.000001)-canvasLens.w;
 float rawV=(sourceY-canvasDomain.z)/(canvasDomain.w-canvasDomain.z);
 float v=clamp(rawV,0.0,1.0);
 skyColor=texture(canvas,vec2(u,v));
 if(edgeFill!=0){
  // Keep the entire authored angular image unchanged. Only its extrapolated
  // top/bottom border transitions to a source sky color, before pole collapse.
  float outside=max(-rawV,rawV-1.0),weight=smoothstep(0.0,.2,outside);
  vec3 edge=rawV>1.0?topEdge:bottomEdge;
  skyColor=mix(skyColor,vec4(edge,1.0),weight);
 }
}
)GLSL";}
// Opt-in image evidence ONLY while Inspector has an active source capture.
// Bounded to two live canvas draws per process; never a per-frame readback.
inline void DumpEnvironmentCanvasTarget(const char*tag,GLuint target,unsigned width,unsigned height,unsigned sample,const char*directory=nullptr){
 const char*dir=directory?directory:std::getenv("RMG_XR_CANVAS_DIAGNOSTICS");if(!dir||!*dir||!::rmgxr::inspector::CurrentRoute()||sample>2||!target||!width||!height||width>8192||height>8192)return;
 GLint read=0,pbo=0,alignment=0,row=0,rows=0,pixels=0;
 glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read);glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING,&pbo);glGetIntegerv(GL_PACK_ALIGNMENT,&alignment);glGetIntegerv(GL_PACK_ROW_LENGTH,&row);glGetIntegerv(GL_PACK_SKIP_ROWS,&rows);glGetIntegerv(GL_PACK_SKIP_PIXELS,&pixels);
 glBindFramebuffer(GL_READ_FRAMEBUFFER,target);glBindBuffer(GL_PIXEL_PACK_BUFFER,0);glPixelStorei(GL_PACK_ALIGNMENT,1);glPixelStorei(GL_PACK_ROW_LENGTH,0);glPixelStorei(GL_PACK_SKIP_ROWS,0);glPixelStorei(GL_PACK_SKIP_PIXELS,0);
 std::vector<unsigned char>rgba(size_t(width)*height*4);glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,rgba.data());
 glBindFramebuffer(GL_READ_FRAMEBUFFER,read);glBindBuffer(GL_PIXEL_PACK_BUFFER,pbo);glPixelStorei(GL_PACK_ALIGNMENT,alignment);glPixelStorei(GL_PACK_ROW_LENGTH,row);glPixelStorei(GL_PACK_SKIP_ROWS,rows);glPixelStorei(GL_PACK_SKIP_PIXELS,pixels);
 char path[1536]{};std::snprintf(path,sizeof(path),"%s/canvas-%llu-%u-%s.ppm",dir,static_cast<unsigned long long>(gDirectSerial),sample,tag);FILE*file=std::fopen(path,"wb");
 if(file){std::fprintf(file,"P6\n%u %u\n255\n",width,height);for(unsigned y=height;y-->0;)for(unsigned x=0;x<width;++x)std::fwrite(&rgba[(size_t(y)*width+x)*4],1,3,file);std::fclose(file);}
 std::snprintf(path,sizeof(path),"%s/canvas-%llu-%u-%s-alpha.pgm",dir,static_cast<unsigned long long>(gDirectSerial),sample,tag);file=std::fopen(path,"wb");
 if(file){std::fprintf(file,"P5\n%u %u\n255\n",width,height);for(unsigned y=height;y-->0;)for(unsigned x=0;x<width;++x)std::fwrite(&rgba[(size_t(y)*width+x)*4+3],1,1,file);std::fclose(file);}
 LOG(LOG_MINIMAL,"0.78G CANVAS-PIXEL-EVIDENCE tag=%s serial=%llu sample=%u size=%ux%u",tag,static_cast<unsigned long long>(gDirectSerial),sample,width,height);
}
inline bool CreateEnvironmentCanvas(unsigned size){
 if(!gEnvironmentCanvasProgram){
  GLuint shaders[2]{};bool okay=true;
  for(unsigned i=0;i<2;++i){shaders[i]=glCreateShader(i?GL_FRAGMENT_SHADER:GL_VERTEX_SHADER);const char*source=i?EnvironmentCanvasFragment():EnvironmentCanvasVertex();glShaderSource(shaders[i],1,&source,nullptr);glCompileShader(shaders[i]);GLint status=0;glGetShaderiv(shaders[i],GL_COMPILE_STATUS,&status);okay&=status!=0;}
  if(okay){gEnvironmentCanvasProgram=glCreateProgram();for(auto shader:shaders)glAttachShader(gEnvironmentCanvasProgram,shader);glLinkProgram(gEnvironmentCanvasProgram);GLint status=0;glGetProgramiv(gEnvironmentCanvasProgram,GL_LINK_STATUS,&status);okay=status!=0;}
  for(auto shader:shaders)if(shader)glDeleteShader(shader);
  if(!okay){DestroyEnvironmentCanvas();return false;}
  gEnvironmentCanvasUniforms={glGetUniformLocation(gEnvironmentCanvasProgram,"canvas"),glGetUniformLocation(gEnvironmentCanvasProgram,"canvasDomain"),glGetUniformLocation(gEnvironmentCanvasProgram,"canvasLens"),glGetUniformLocation(gEnvironmentCanvasProgram,"rays"),glGetUniformLocation(gEnvironmentCanvasProgram,"edgeFill")};
  glGenVertexArrays(1,&gEnvironmentCanvasVao);glGenTextures(1,&gEnvironmentCanvasTexture);glGenFramebuffers(1,&gEnvironmentCanvasFramebuffer);
  if(!gEnvironmentCanvasVao||!gEnvironmentCanvasTexture||!gEnvironmentCanvasFramebuffer){DestroyEnvironmentCanvas();return false;}
 }
 // This FBO/texture is privately owned. Recheck storage only on creation,
 // resize or a previous incomplete allocation, not every live sky draw.
 glBindFramebuffer(GL_DRAW_FRAMEBUFFER,gEnvironmentCanvasFramebuffer);
 if(gEnvironmentCanvasComplete&&gEnvironmentCanvasSize==size)return true;
 glBindTexture(GL_TEXTURE_2D,gEnvironmentCanvasTexture);
 if(gEnvironmentCanvasSize!=size){glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,size,size,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);gEnvironmentCanvasSize=size;}
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
 glBindFramebuffer(GL_DRAW_FRAMEBUFFER,gEnvironmentCanvasFramebuffer);glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,gEnvironmentCanvasTexture,0);
 gEnvironmentCanvasComplete=glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;return gEnvironmentCanvasComplete;
}
template<class Draw>bool DrawEnvironmentCanvas(GLint program,Draw&&draw){
 if(::rmgxr::manual_draw::current.active)return false;
 if(!::rmgxr::mixed_raster::opaqueCapture)ResetRetainedMixedSky();
 std::array<sky::RayMatrix,2>rays{};for(unsigned eye=0;eye<2;++eye)if(!sky::Unproject(gNativeClipFromGameView[eye],rays[eye]))return false;
 const auto roll=gEnvironmentCanvasRoll;
 for(auto&ray:rays)for(unsigned c=0;c<3;++c){const float x=ray[c*4],y=ray[c*4+1];ray[c*4]=roll[0]*x+roll[1]*y;ray[c*4+1]=-roll[1]*x+roll[0]*y;}
 const auto location=[&](::rmgxr::uniform_locations::Slot slot){return ::rmgxr::uniform_locations::Local().Get(unsigned(program),slot,[](unsigned id,const char*name){return glGetUniformLocation(id,name);});};
 const GLint native=location(::rmgxr::uniform_locations::Slot::NativeCameraEnabled),direct=location(::rmgxr::uniform_locations::Slot::DirectProjectionEnabled),matrix=location(::rmgxr::uniform_locations::Slot::NativeClipFromGameClip);
 const GLint plane=location(::rmgxr::uniform_locations::Slot::DirectClipFromPlane),mapping=location(::rmgxr::uniform_locations::Slot::DirectSourceToNdc);
 const bool opaqueSource=::rmgxr::mixed_raster::opaqueCapture||::rmgxr::mixed_raster::opaqueLive;
 const GLint opaque=opaqueSource?location(::rmgxr::uniform_locations::Slot::HudPass):-1;
 if(opaqueSource&&opaque<0)return false;
 if(native<0||direct<0||matrix<0||(gEnvironmentRasterCanvasDraw&&(plane<0||mapping<0)))return false;
 SkyGlState state;GLfloat clear[4]{};glGetFloatv(GL_COLOR_CLEAR_VALUE,clear);
 GLint srcRGB,dstRGB,srcA,dstA,eqRGB,eqA;glGetIntegerv(GL_BLEND_SRC_RGB,&srcRGB);glGetIntegerv(GL_BLEND_DST_RGB,&dstRGB);glGetIntegerv(GL_BLEND_SRC_ALPHA,&srcA);glGetIntegerv(GL_BLEND_DST_ALPHA,&dstA);glGetIntegerv(GL_BLEND_EQUATION_RGB,&eqRGB);glGetIntegerv(GL_BLEND_EQUATION_ALPHA,&eqA);
 if(eqRGB!=GL_FUNC_ADD||eqA!=GL_FUNC_ADD)return false;
 if(!CreateEnvironmentCanvas(std::clamp(std::max<unsigned>(kEyeWidth,kEyeHeight),512U,2048U)))return false;
 // Restore source texture0 before the original shader samples it into scratch.
 glBindTexture(GL_TEXTURE_2D,state.texture);glUseProgram(program);glBindVertexArray(state.vao);
 for(auto cap:SkyGlState::caps)glDisable(cap);glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glDepthMask(GL_FALSE);glViewport(0,0,gEnvironmentCanvasSize,gEnvironmentCanvasSize);glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT);
 glEnable(GL_BLEND);glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
 const auto&b=gEnvironmentCanvasBounds;camera::Matrix capture{};capture[0]=2/(b[1]-b[0]);capture[5]=2/(b[3]-b[2]);capture[12]=-(b[1]+b[0])/(b[1]-b[0]);capture[13]=-(b[3]+b[2])/(b[3]-b[2]);capture[15]=1;
 if(roll[0]!=1||roll[1]!=0){camera::Matrix unroll{};unroll[0]=unroll[5]=roll[0];unroll[4]=roll[1]*gSP.matrix.projection[0][0]/gSP.matrix.projection[1][1];unroll[1]=-roll[1]*gSP.matrix.projection[1][1]/gSP.matrix.projection[0][0];unroll[10]=unroll[15]=1;capture=camera::Multiply(capture,unroll);}
 ResetStereoPass(program);SetIntegerUniform(program,uniform_locations::Slot::DirectProjectionEnabled,1);
 if(gEnvironmentRasterCanvasDraw){
  // The original shader has already applied XYSCREEN*W and the fixed 640-raster
  // normalization. Use that output so varying reciprocal W still interpolates UVs.
  const float sx=gSP.viewport.vscale[0],sy=gSP.viewport.vscale[1];
  const float source[]{320/sx,-320/sy,(320-gSP.viewport.vtrans[0])/sx,(gSP.viewport.vtrans[1]-320)/sy};
  SetIntegerUniform(program,uniform_locations::Slot::NativeCameraEnabled,0);glUniform4fv(mapping,1,source);glUniform4fv(plane,4,capture.data());
 }else{SetIntegerUniform(program,uniform_locations::Slot::NativeCameraEnabled,1);glUniform4fv(matrix,4,capture.data());}
 if(opaque>=0)glUniform1i(opaque,2);
 if(!::rmgxr::mixed_raster::liveVertices||!DrawLiveRaster())draw();if(opaque>=0)glUniform1i(opaque,0);ResetStereoPass(program);
 static unsigned captured=0;unsigned sample=0;const char*diagnostics=std::getenv("RMG_XR_CANVAS_DIAGNOSTICS");
 if(diagnostics&&*diagnostics&&::rmgxr::inspector::CurrentRoute()&&captured<2){sample=++captured;DumpEnvironmentCanvasTarget("source-canvas",gEnvironmentCanvasFramebuffer,gEnvironmentCanvasSize,gEnvironmentCanvasSize,sample);
  LOG(LOG_MINIMAL,"0.78G CANVAS-DOMAIN bounds=[%.7g %.7g %.7g %.7g] lens=[%.7g %.7g] viewport=[%.7g %.7g %.7g %.7g] scissor=[%.7g %.7g %.7g %.7g] texture0=%d",b[0],b[1],b[2],b[3],gSP.matrix.projection[0][0],gSP.matrix.projection[1][1],gSP.viewport.vscale[0],gSP.viewport.vscale[1],gSP.viewport.vtrans[0],gSP.viewport.vtrans[1],gDP.scissor.ulx,gDP.scissor.uly,gDP.scissor.lrx,gDP.scissor.lry,state.texture);
 }

 const auto displayBounds=::rmgxr::mixed_raster::opaqueCapture?std::array<float,4>{b[0],b[1],-1,1}:b;
 glUseProgram(gEnvironmentCanvasProgram);glBindVertexArray(gEnvironmentCanvasVao);glBindTexture(GL_TEXTURE_2D,gEnvironmentCanvasTexture);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,(::rmgxr::mixed_raster::opaqueCapture||::rmgxr::mixed_raster::periodicRaster)?GL_REPEAT:GL_CLAMP_TO_EDGE);glUniform1i(gEnvironmentCanvasUniforms.canvas,0);glUniform1i(gEnvironmentCanvasUniforms.edgeFill,::rmgxr::mixed_raster::opaqueCapture?1: ::rmgxr::mixed_raster::poleFill?2:0);glUniform4fv(gEnvironmentCanvasUniforms.domain,1,displayBounds.data());const bool factored=gEnvironmentCanvasLens[0]>0;const float fx=factored?gEnvironmentCanvasLens[0]:std::abs(gSP.matrix.projection[0][0]);const float fy=factored?gEnvironmentCanvasLens[1]:gSP.matrix.projection[1][1];const float halfAngle=std::atan((b[1]-b[0])*.5f/std::max(fx,.000001f));const float repeats=std::clamp(std::floor(3.14159265359f/std::max(halfAngle,.000001f)+.5f),1.f,64.f);const float lens[]{repeats,fy,gEnvironmentCanvasPhase,factored?0.f:gSP.matrix.projection[2][1]};glUniform4fv(gEnvironmentCanvasUniforms.lens,1,lens);glBlendFuncSeparate(GL_ONE,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
 if(!::rmgxr::mixed_raster::opaqueCapture)for(unsigned eye=0;eye<2;++eye){glBindFramebuffer(GL_DRAW_FRAMEBUFFER,gEyeFramebuffers[gRenderBank][eye]);glViewport(0,0,kEyeWidth,kEyeHeight);glUniform4fv(gEnvironmentCanvasUniforms.rays,3,rays[eye].data());glDrawArrays(GL_TRIANGLES,0,3);}
 if(::rmgxr::mixed_raster::opaqueCapture){if(gMixedSkyAudit.remaining)++gMixedSkyAudit.copies;auto&held=gRetainedMixedSky;GLint read=0;glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read);
  if(!held.texture)glGenTextures(1,&held.texture);glBindTexture(GL_TEXTURE_2D,held.texture);
  if(held.size!=gEnvironmentCanvasSize){glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,gEnvironmentCanvasSize,gEnvironmentCanvasSize,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);held.size=gEnvironmentCanvasSize;}
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
  glBindFramebuffer(GL_READ_FRAMEBUFFER,gEnvironmentCanvasFramebuffer);glCopyTexSubImage2D(GL_TEXTURE_2D,0,0,0,0,0,held.size,held.size);glBindFramebuffer(GL_READ_FRAMEBUFFER,GLuint(read));
  held.edgeFill=1;held.ObserveTarget(gDP.colorImage.address);held.valid=held.texture!=0;held.live=true;held.pendingCalibration=true;held.age=0;held.bounds=displayBounds;std::copy(lens,lens+4,held.lens.begin());
 }
 if(sample)DumpEnvironmentCanvasTarget("left-eye",gEyeFramebuffers[gRenderBank][0],kEyeWidth,kEyeHeight,sample);
 glClearColor(clear[0],clear[1],clear[2],clear[3]);glBlendFuncSeparate(srcRGB,dstRGB,srcA,dstA);++gDirectPairs;gFrameHasDraws=true;
 static unsigned logs=0;if(logs++<6)LOG(LOG_MINIMAL,"0.78H ENVIRONMENT-CANVAS-SUBMIT scratch=%u; upright cylindrical sky, clamped poles, both eyes",gEnvironmentCanvasSize);
 return true;
}

// Invoked only with currently acquired eye targets and a current world draw.
// Reuse a proved static environment material, never replay game commands.
inline void PaintRetainedMixedSky(const camera::Matrix&current,bool farOnly=false){
 auto&held=gRetainedMixedSky;if(!held.valid)return;if(!held.HasTarget(gDP.colorImage.address)){if(gMixedSkyAudit.remaining)++gMixedSkyAudit.wrongTarget;return;}
 if(held.painted){if(gMixedSkyAudit.remaining)++gMixedSkyAudit.skipped;return;}if(held.pendingCalibration){held.view=current;held.cameraValid=held.cameraUpdated=true;held.pendingCalibration=false;}if(!held.cameraValid||(held.age>600&&held.edgeFill!=3)){if(gMixedSkyAudit.remaining)++gMixedSkyAudit.noCamera;return;}
 std::array<sky::RayMatrix,2> rays{};for(unsigned eye=0;eye<2;++eye){sky::RayMatrix raw;if(!sky::Unproject(gNativeClipFromGameView[eye],raw))return;
  for(unsigned c=0;c<3;++c)for(unsigned r=0;r<3;++r){rays[eye][c*4+r]=0;for(unsigned a=0;a<3;++a)for(unsigned k=0;k<3;++k)rays[eye][c*4+r]+=held.view[k*4+r]*current[k*4+a]*raw[c*4+a];}
 }
 SkyGlState state;GLint sr,dr,sa,da,er,ea;glGetIntegerv(GL_BLEND_SRC_RGB,&sr);glGetIntegerv(GL_BLEND_DST_RGB,&dr);glGetIntegerv(GL_BLEND_SRC_ALPHA,&sa);glGetIntegerv(GL_BLEND_DST_ALPHA,&da);glGetIntegerv(GL_BLEND_EQUATION_RGB,&er);glGetIntegerv(GL_BLEND_EQUATION_ALPHA,&ea);if(er!=GL_FUNC_ADD||ea!=GL_FUNC_ADD)return;
 for(auto cap:SkyGlState::caps)glDisable(cap);glDepthMask(GL_FALSE);glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glUseProgram(gEnvironmentCanvasProgram);glBindVertexArray(gEnvironmentCanvasVao);glBindTexture(GL_TEXTURE_2D,held.texture);
 GLint savedDepthFunc=GL_LESS;if(farOnly){glGetIntegerv(GL_DEPTH_FUNC,&savedDepthFunc);glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);}
 glUniform1i(gEnvironmentCanvasUniforms.canvas,0);glUniform1i(gEnvironmentCanvasUniforms.edgeFill,held.edgeFill);glUniform4fv(gEnvironmentCanvasUniforms.domain,1,held.bounds.data());glUniform4fv(gEnvironmentCanvasUniforms.lens,1,held.lens.data());
 for(unsigned eye=0;eye<2;++eye){glBindFramebuffer(GL_DRAW_FRAMEBUFFER,gEyeFramebuffers[gRenderBank][eye]);glViewport(0,0,kEyeWidth,kEyeHeight);glUniform4fv(gEnvironmentCanvasUniforms.rays,3,rays[eye].data());glDrawArrays(GL_TRIANGLES,0,3);}
 if(farOnly)glDepthFunc(GLenum(savedDepthFunc));glBlendFuncSeparate(sr,dr,sa,da);held.painted=true;if(gMixedSkyAudit.remaining)++gMixedSkyAudit.paints;
}

inline void RenderRetainedMixedSky(const camera::Matrix&inverse){
 auto&held=gRetainedMixedSky;if(!held.valid){if(gMixedSkyAudit.remaining)++gMixedSkyAudit.inactive;return;}if(!held.HasTarget(gDP.colorImage.address)){if(gMixedSkyAudit.remaining)++gMixedSkyAudit.wrongTarget;return;}
 if(held.painted){if(gMixedSkyAudit.remaining)++gMixedSkyAudit.skipped;return;}
 camera::Matrix source{},root{},current{};std::copy(&gSP.matrix.projection[0][0],&gSP.matrix.projection[0][0]+16,source.begin());std::copy(&gSP.matrix.modelView[0][0][0],&gSP.matrix.modelView[0][0][0]+16,root.begin());
 if(!::rmgxr::mixed_raster::SceneBasis(inverse,source,root,current)){if(gMixedSkyAudit.remaining)++gMixedSkyAudit.basis;return;}
 PaintRetainedMixedSky(current);
}

inline void RenderRetainedMixedSkyFromProjection(){
 const auto&held=gRetainedMixedSky;
 // Preserve audit accounting, including when the projection cannot invert.
 if(!gMixedSkyAudit.remaining&&(!held.valid||!held.HasTarget(gDP.colorImage.address)||held.painted))return;
 camera::Matrix lens;
 if(camera_policy::Inverse(&gSP.matrix.projection[0][0],lens))RenderRetainedMixedSky(lens);
}

inline void CompleteDeferredMixedSky(){
 auto&held=gRetainedMixedSky;if(!held.valid||held.painted||!gFrameHasDraws)return;
 camera::Matrix view=held.view;if(!held.cameraValid){view={};view[0]=view[5]=view[10]=view[15]=1;}
 PaintRetainedMixedSky(view,true);
}
