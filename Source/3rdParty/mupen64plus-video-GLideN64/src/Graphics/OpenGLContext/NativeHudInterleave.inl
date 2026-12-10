#include <vector>
// Resolve only an interleaved raster segment, before the following live world
// draw. Final labels/menus stay on the separate configurable HUD layer.
#include "RMGXRHudInterleave.h"
#include "RMGXRBackdropScreen.h"
inline ::rmgxr::hud_interleave::Segment gHudSegment;
inline GLuint gHudSegmentProgram=0,gHudSegmentVao=0,gSolidSkyTexture=0;
inline void DestroyHudInterleave(){
 if(gSolidSkyTexture)glDeleteTextures(1,&gSolidSkyTexture);gSolidSkyTexture=0;
 gHudSegment.Reset();if(gHudSegmentProgram)glDeleteProgram(gHudSegmentProgram);
 if(gHudSegmentVao)glDeleteVertexArrays(1,&gHudSegmentVao);gHudSegmentProgram=gHudSegmentVao=0;
}
inline void ObserveHudSegment(bool ndc,bool naturalAlpha,bool sourceDepth){
 const bool candidate=!ndc&&naturalAlpha&&!sourceDepth&&overlay::SharedCandidate()&&overlay::GenericUiTarget()&&
  gSP.texture.on&&gDP.otherMode.depthSource==G_ZS_PIXEL&&
  ::rmgxr::hud_interleave::QuarterPixelCamera(&gSP.matrix.projection[0][0],VI.width,VI.height);
 camera::Matrix lens;const bool ready=candidate&&gSharedLens.Get(SharedRomKey(),lens);
 gHudSegment.Observe(gDirectSerial,gDirectHudDraws-1,ready,ready?&lens:nullptr);
}
inline const bool gHudSegmentObserver=[](){::rmgxr::hud_interleave::observe=ObserveHudSegment;return true;}();
inline bool CreateHudInterleave(){
 if(gHudSegmentProgram)return true;
 const char*vertex=R"GLSL(#version 330 core
uniform vec4 plane[4];out vec2 uv;
void main(){uv=vec2((gl_VertexID&1)==0?0.0:1.0,(gl_VertexID&2)==0?0.0:1.0);
 vec4 clip=mat4(plane[0],plane[1],plane[2],plane[3])*vec4(uv*2.0-1.0,0.0,1.0);
 gl_Position=vec4(clip.xy,.9999*clip.w,clip.w);}
)GLSL";
 const char*fragment="#version 330 core\nuniform sampler2D image;uniform vec4 solidBounds;in vec2 uv;out vec4 colour;void main(){if(solidBounds.z>0.0&&(uv.x<solidBounds.x||uv.x>=solidBounds.y))discard;colour=texture(image,uv);}";
 GLuint shaders[2]{};bool okay=true;
 for(unsigned i=0;i<2;++i){shaders[i]=glCreateShader(i?GL_FRAGMENT_SHADER:GL_VERTEX_SHADER);const char*s=i?fragment:vertex;glShaderSource(shaders[i],1,&s,nullptr);glCompileShader(shaders[i]);GLint status=0;glGetShaderiv(shaders[i],GL_COMPILE_STATUS,&status);okay&=status!=0;}
 if(okay){gHudSegmentProgram=glCreateProgram();for(auto shader:shaders)glAttachShader(gHudSegmentProgram,shader);glLinkProgram(gHudSegmentProgram);GLint status=0;glGetProgramiv(gHudSegmentProgram,GL_LINK_STATUS,&status);okay=status!=0;}
 for(auto shader:shaders)if(shader)glDeleteShader(shader);
 if(!okay){DestroyHudInterleave();return false;}glGenVertexArrays(1,&gHudSegmentVao);if(!gHudSegmentVao){DestroyHudInterleave();return false;}return true;
}
inline bool FlushHudInterleave(bool beforeBackdrop=false,const camera::Matrix*sourceLens=nullptr,const std::array<camera::Matrix,2>*backdropPlanes=nullptr){
 // A proved full-raster sprite canvas becomes an earlier source segment when
 // genuine world geometry follows. Drain it once; later captions stay HUD.
 const bool spriteSegment=overlay::gSharedPhase.spriteCanvas&&overlay::gSharedPhase.world&&
  !overlay::gSharedPhase.spriteCanvasDrained&&overlay::gSharedPhase.spriteCanvasScope==overlay::DmaMenuScope();
 if(spriteSegment&&gDirectHudDraws){camera::Matrix inverse;
  if(camera::InversePerspective(overlay::gSharedPhase.spriteCanvasProjection.data(),inverse))gHudSegment.Adopt(gDirectSerial,gDirectHudDraws,inverse);
 }

 auto&objects=overlay::gSharedPhase.screenObjects;
 const bool objectSegment=objects.active&&!objects.drained&&!objects.closed&&overlay::gSharedPhase.world&&
  objects.Matches(overlay::DmaMenuScope(),&gSP.matrix.projection[0][0])&&gDirectHudDraws==objects.pending;
 if(objectSegment&&gDirectHudDraws){camera::Matrix inverse;
  if(camera::InversePerspective(objects.projection.data(),inverse)||camera::InverseCameraProjection(objects.projection.data(),inverse,true))gHudSegment.Adopt(gDirectSerial,gDirectHudDraws,inverse);
 }

 const bool pixelSegment=overlay::gSharedPhase.pixelCanvas&&overlay::gSharedPhase.world&&
  !overlay::gSharedPhase.pixelCanvasDrained&&overlay::gSharedPhase.pixelCanvasScope==overlay::DmaMenuScope();
 if(pixelSegment&&gDirectHudDraws){camera::Matrix inverse;if(gSharedLens.Get(SharedRomKey(),inverse))gHudSegment.Adopt(gDirectSerial,gDirectHudDraws,inverse);}

 const bool gradientSegment=(overlay::gSharedPhase.world||beforeBackdrop)&&!overlay::gSharedPhase.solidGradient.drained&&
  overlay::gSharedPhase.solidGradient.complete&&overlay::gSharedPhase.solidGradient.scope==overlay::DmaMenuScope();
 if(gradientSegment&&gDirectHudDraws){camera::Matrix inverse;if(sourceLens){inverse=*sourceLens;gHudSegment.Adopt(gDirectSerial,gDirectHudDraws,inverse);}else if(gSharedLens.Get(SharedRomKey(),inverse))gHudSegment.Adopt(gDirectSerial,gDirectHudDraws,inverse);}
 if(!gHudSegment.Ready(gDirectSerial,gDirectHudDraws))return false;
 if(!gNativeCamera||!gExternalTargets||!gHudFramebuffer)return false;
 std::array<camera::Matrix,2>transforms{};
 const bool controlled=(spriteSegment||pixelSegment||gradientSegment)&&::rmgxr::backdrop_screen::current.enabled;
 for(unsigned eye=0;eye<2;++eye){if(objectSegment){camera::Matrix plane{};plane[0]=plane[5]=plane[15]=1;plane[14]=objects.depth;transforms[eye]=camera::Multiply(gNativeClipFromGameView[eye],camera::Multiply(gHudSegment.lens,plane));}else if(gradientSegment&&backdropPlanes){transforms[eye]=(*backdropPlanes)[eye];for(float value:transforms[eye])if(!std::isfinite(value))return false;}else if(controlled)transforms[eye]=::rmgxr::backdrop_screen::current.clip[eye];else if(!backdrop::RotationOnly(gHudSegment.lens,gNativeClipFromGameView[eye],transforms[eye]))return false;}
 if(!CreateHudInterleave()||!ClearTargetsIfNeeded())return false;
 {
  SkyGlState state;GLint source=0,type=0,srcRGB=0,dstRGB=0,srcAlpha=0,dstAlpha=0,eqRGB=0,eqAlpha=0;GLfloat clear[4]{};
  glBindFramebuffer(GL_DRAW_FRAMEBUFFER,gHudFramebuffer);
  ptrGetFramebufferAttachmentParameteriv(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE,&type);
  ptrGetFramebufferAttachmentParameteriv(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME,&source);
  if(type!=GL_TEXTURE||!source)return false;
  glGetIntegerv(GL_BLEND_SRC_RGB,&srcRGB);glGetIntegerv(GL_BLEND_DST_RGB,&dstRGB);glGetIntegerv(GL_BLEND_SRC_ALPHA,&srcAlpha);glGetIntegerv(GL_BLEND_DST_ALPHA,&dstAlpha);
  glGetIntegerv(GL_BLEND_EQUATION_RGB,&eqRGB);glGetIntegerv(GL_BLEND_EQUATION_ALPHA,&eqAlpha);glGetFloatv(GL_COLOR_CLEAR_VALUE,clear);
  for(auto cap:SkyGlState::caps)glDisable(cap);glDepthMask(GL_FALSE);glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
  glEnable(GL_BLEND);ptrBlendEquationSeparate(GL_FUNC_ADD,GL_FUNC_ADD);glBlendFuncSeparate(GL_ONE,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
  glUseProgram(gHudSegmentProgram);glBindVertexArray(gHudSegmentVao);glBindTexture(GL_TEXTURE_2D,GLuint(source));
  // Confirmed opaque primitive-colour rows retain their source pixel colours,
  // independent of framebuffer-blender colour/alpha in the generic HUD image.
  const auto&sky=overlay::gSharedPhase.solidGradient;
  const bool solid=gradientSegment&&sky.bandCount&&sky.rasterWidth>0&&sky.rasterHeight>=64&&sky.rasterHeight<=4096;
  const GLint bounds=glGetUniformLocation(gHudSegmentProgram,"solidBounds");
  const float limits[4]={solid?sky.clip[0]/sky.rasterWidth:0,solid?sky.clip[2]/sky.rasterWidth:0,solid?1.f:0.f,0};glUniform4fv(bounds,1,limits);
  if(solid){
   const unsigned height=unsigned(std::lround(sky.rasterHeight));std::vector<unsigned char>pixels(height*4);
   for(unsigned y=0;y<height;++y){const auto pixel=sky.Pixel(.5f,(y+.5f)/height);std::copy(pixel.begin(),pixel.end(),pixels.begin()+y*4);}
   if(!gSolidSkyTexture)glGenTextures(1,&gSolidSkyTexture);glBindTexture(GL_TEXTURE_2D,gSolidSkyTexture);
   glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);glPixelStorei(GL_UNPACK_ALIGNMENT,1);glPixelStorei(GL_UNPACK_ROW_LENGTH,0);glPixelStorei(GL_UNPACK_SKIP_ROWS,0);glPixelStorei(GL_UNPACK_SKIP_PIXELS,0);
   glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,1,height,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
  }
  glUniform1i(glGetUniformLocation(gHudSegmentProgram,"image"),0);const GLint matrix=glGetUniformLocation(gHudSegmentProgram,"plane");
  for(unsigned eye=0;eye<2;++eye){glBindFramebuffer(GL_DRAW_FRAMEBUFFER,gEyeFramebuffers[gRenderBank][eye]);glViewport(0,0,kEyeWidth,kEyeHeight);glUniform4fv(matrix,4,transforms[eye].data());glDrawArrays(GL_TRIANGLE_STRIP,0,4);}
  // The host must not composite this segment a second time above the world.
  glBindFramebuffer(GL_DRAW_FRAMEBUFFER,gHudFramebuffer);glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT);glClearColor(clear[0],clear[1],clear[2],clear[3]);
  ptrBlendEquationSeparate(eqRGB,eqAlpha);glBlendFuncSeparate(srcRGB,dstRGB,srcAlpha,dstAlpha);
 }
 if(gradientSegment)overlay::gSharedPhase.solidGradient.drained=true;
 if(objectSegment){objects.drained=true;static unsigned notes=0;if(notes++<8)LOG(LOG_MINIMAL,"1.07W CONNECTED-OBJECT-PLANE prefix=%u clip-depth=%f band=%f..%f; native eye placement, no replay",objects.pending,objects.depth,objects.top,objects.bottom);}
 if(spriteSegment)overlay::gSharedPhase.spriteCanvasDrained=true;
 if(pixelSegment)overlay::gSharedPhase.pixelCanvasDrained=true;
 gHudSegment.Reset();gDirectHudDraws=0;++gDirectPairs;gFrameHasDraws=true;
 static unsigned notes=0;if(notes++<8)LOG(LOG_MINIMAL,"1.04C ORDERED-RASTER source-camera sprite layer resolved before following world; HUD cleared; no replay");
 return true;
}

inline const bool gGradientBackdropFlush=[](){::rmgxr::hud_interleave::beforeBackdrop=+[](const camera::Matrix&inverse){return FlushHudInterleave(true,&inverse);};return true;}();

inline const bool gGradientBackdropPlanes=[](){::rmgxr::hud_interleave::beforeBackdropPlanes=+[](const camera::Matrix&inverse,const std::array<camera::Matrix,2>&planes){return FlushHudInterleave(true,&inverse,&planes);};return true;}();
