#include "RMGXRHudInterleave.h"
#include "RMGXRHudBlendPolicy.h"
#include "RMGXRHudSourceOwner.h"
inline ::rmgxr::hud_source::Owner gHudSourceOwner;
inline void ResetHudSourceOwner(){gHudSourceOwner={};}
inline thread_local bool gRasterDotCoverage=false;
struct RasterDotCoverageScope {
 bool previous=gRasterDotCoverage;
 template<class Params>explicit RasterDotCoverageScope(const Params&p){
  gRasterDotCoverage=false;
  if(!::rmgxr::overlay::SharedCandidate()||!::rmgxr::overlay::GenericUiTarget()||!p.texrect||p.rmgxrCopyPass||p.rmgxrCpuPresentation||!p.vertices||p.verticesCount!=4||gDP.otherMode.depthSource!=G_ZS_PIXEL)return;
  for(unsigned t=0;t<2;++t)if(gSP.textureTile[t]&&gSP.textureTile[t]->textureMode!=TEXTUREMODE_NORMAL)return;
  float l=1e30f,t=l,r=-l,b=-l;for(unsigned i=0;i<4;++i){const auto&v=p.vertices[i];if(!std::isfinite(v.x)||!std::isfinite(v.y))return;l=std::min(l,v.x);r=std::max(r,v.x);t=std::min(t,v.y);b=std::max(b,v.y);}
  const auto&m=gDP.otherMode;
  gRasterDotCoverage=::rmgxr::hud_blend::RasterDotCoverage(m.cycleType,m.alphaCompare,m.cvgXAlpha,m.alphaCvgSel,m.depthCompare,m.depthUpdate,gDP.textureImage.format,gDP.textureImage.size,r-l,b-t,m.c1_m1a,m.c1_m1b,m.c1_m2a,m.c1_m2b);
 }
 ~RasterDotCoverageScope(){gRasterDotCoverage=previous;}
};
// Live draw only: independent HUD target; original game/desktop draw once.
template<typename DrawFn> inline void DrawHud(GLint program,DrawFn&& draw,bool ndcGeometry,unsigned route,bool preserveAlpha=false,bool sourceDepth=false,bool sourceColorCopy=false,bool replaceSource=false,bool sourceViewport=false){
    const auto original=[&]{if(route!=1)draw();};
    const auto location=[&](::rmgxr::uniform_locations::Slot slot){return ::rmgxr::uniform_locations::Local().Get(unsigned(program),slot,[](unsigned id,const char*name){return glGetUniformLocation(id,name);});};

    if(!EnsureTargets(true)){::rmgxr::inspector::RouteReason(::rmgxr::inspector::Reason::TargetsUnavailable);original();return;}
    if(::rmgxr::hud_interleave::pixelProbe)::rmgxr::hud_interleave::pixelProbe(0,program,ndcGeometry);
    GLint read=0,write=0,viewport[4]{},scissor[4]{},srcRGB=0,dstRGB=0,srcAlpha=0,dstAlpha=0;
    GLboolean depthMask=GL_TRUE;
    const GLint hudAlpha=location(::rmgxr::uniform_locations::Slot::HudPass);
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read);glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&write);
    glGetIntegerv(GL_VIEWPORT,viewport);glGetIntegerv(GL_SCISSOR_BOX,scissor);glGetBooleanv(GL_DEPTH_WRITEMASK,&depthMask);
    glGetIntegerv(GL_BLEND_SRC_RGB,&srcRGB);glGetIntegerv(GL_BLEND_DST_RGB,&dstRGB);glGetIntegerv(GL_BLEND_SRC_ALPHA,&srcAlpha);glGetIntegerv(GL_BLEND_DST_ALPHA,&dstAlpha);
    const bool depth=glIsEnabled(GL_DEPTH_TEST),cull=glIsEnabled(GL_CULL_FACE),blend=glIsEnabled(GL_BLEND),scissorOn=glIsEnabled(GL_SCISSOR_TEST);
    // HUD alpha reconstruction must not expose a draw the original GL pass
    // deliberately makes invisible. Execute the original for its side effects.
    if(!sourceDepth&&blend&&srcRGB==GL_ZERO&&dstRGB==GL_ONE&&srcAlpha==GL_ZERO&&dstAlpha==GL_ONE){
        GLint eqRGB=0,eqAlpha=0;glGetIntegerv(GL_BLEND_EQUATION_RGB,&eqRGB);glGetIntegerv(GL_BLEND_EQUATION_ALPHA,&eqAlpha);
        if(::rmgxr::hud_blend::ColorIdentity(blend,srcRGB,dstRGB,srcAlpha,dstAlpha,eqRGB,eqAlpha)){
            ::rmgxr::inspector::RouteReason(::rmgxr::inspector::Reason::SourceColorIdentity);
            original();
            if(::rmgxr::hud_interleave::pixelProbe)::rmgxr::hud_interleave::pixelProbe(2,program,ndcGeometry);
            return;
        }
    }
    // Two completed source images may arrive within one acquired XR frame.
    // A whole-view encoded HUD prefix replaces its prior source owner's UI;
    // blending both prefixes doubles opacity instead of presenting the latest.
    if(replaceSource&&gHudSourceOwner.Replace(gDirectSerial,gDP.colorImage.address,gDirectHudDraws!=0)){
        GLfloat clear[4],clearDepth=1;GLboolean colorMask[4];glGetFloatv(GL_COLOR_CLEAR_VALUE,clear);glGetFloatv(GL_DEPTH_CLEAR_VALUE,&clearDepth);glGetBooleanv(GL_COLOR_WRITEMASK,colorMask);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER,gHudFramebuffer);glDisable(GL_SCISSOR_TEST);glColorMask(1,1,1,1);glDepthMask(GL_TRUE);glClearColor(0,0,0,0);glClearDepth(1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        glClearColor(clear[0],clear[1],clear[2],clear[3]);glClearDepth(clearDepth);glColorMask(colorMask[0],colorMask[1],colorMask[2],colorMask[3]);glDepthMask(depthMask);if(scissorOn)glEnable(GL_SCISSOR_TEST);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,write);gDirectHudDraws=0;
    }
    auto source=raster_mapping::SourceToNdc(VI.width,VI.height,ndcGeometry);
    if(sourceViewport&&ndcGeometry&&VI.width&&VI.height)source={2*gSP.viewport.vscale[0]/VI.width,2*gSP.viewport.vscale[1]/::rmgxr::two_d::LogicalHeight(VI.height),2*gSP.viewport.vtrans[0]/VI.width-1,1-2*gSP.viewport.vtrans[1]/::rmgxr::two_d::LogicalHeight(VI.height)};
    camera::Matrix identity{};identity[0]=identity[5]=identity[10]=identity[15]=1;
    const GLint enabled=location(::rmgxr::uniform_locations::Slot::DirectProjectionEnabled),matrix=location(::rmgxr::uniform_locations::Slot::DirectClipFromPlane),mapping=location(::rmgxr::uniform_locations::Slot::DirectSourceToNdc);
    if(enabled>=0&&matrix>=0&&mapping>=0){
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER,gHudFramebuffer);glViewport(0,0,gHudWidth,gHudHeight);
        if(sourceDepth){if(depth)glEnable(GL_DEPTH_TEST);else glDisable(GL_DEPTH_TEST);glDepthMask(depthMask);}
        else{glDisable(GL_DEPTH_TEST);glDepthMask(GL_FALSE);}
        glDisable(GL_CULL_FACE);glEnable(GL_BLEND);
        // Accumulate premultiplied color with correct alpha for OpenXR's quad.
        glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
        if(scissorOn){const auto box=raster_mapping::ProjectScissor(viewport,scissor,source,identity.data(),gHudWidth,gHudHeight,sourceViewport?1e-4:0);glScissor(box[0],box[1],box[2],box[3]);}
        glUniform4fv(matrix,4,identity.data());glUniform4fv(mapping,1,source.data());SetIntegerUniform(program,uniform_locations::Slot::DirectProjectionEnabled,1);
        const GLint native=location(::rmgxr::uniform_locations::Slot::NativeCameraEnabled);if(native>=0)SetIntegerUniform(program,uniform_locations::Slot::NativeCameraEnabled,0);
        const auto&m=gDP.otherMode;
        const bool coverage=preserveAlpha&&(gRasterDotCoverage||(sourceDepth&&::rmgxr::hud_blend::SourceCoverageAlpha(m.cycleType,m.alphaCompare,m.cvgXAlpha,m.alphaCvgSel,m.depthCompare,m.depthUpdate)));
        if(hudAlpha>=0)glUniform1i(hudAlpha,sourceColorCopy?2:coverage?3:preserveAlpha?1:0);
        if(coverage){static unsigned reports=0;if(reports++<4)LOG(LOG_MINIMAL,"1.23D HUD-COVERAGE source alpha from proved raster coverage; raw RGB/depth retained");}
        draw();++gDirectHudDraws;
        ObservePaperDialogueHud(source);
        if(::rmgxr::hud_interleave::pixelProbe)::rmgxr::hud_interleave::pixelProbe(1,program,ndcGeometry);
        if(::rmgxr::hud_interleave::observe)::rmgxr::hud_interleave::observe(ndcGeometry,preserveAlpha,sourceDepth);
        if(hudAlpha>=0)glUniform1i(hudAlpha,0);
        if(gDirectHudDraws==1&&(gDirectSerial<4||gDirectSerial%120==0))LOG(LOG_MINIMAL,"0.15A HUD live draw serial=%llu; independent transparent layer",static_cast<unsigned long long>(gDirectSerial));
    }
    if(enabled<0||matrix<0||mapping<0)::rmgxr::inspector::RouteReason(::rmgxr::inspector::Reason::HudShaderUnavailable);
    ResetStereoPass(program);glBindFramebuffer(GL_READ_FRAMEBUFFER,read);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,write);
    glViewport(viewport[0],viewport[1],viewport[2],viewport[3]);glScissor(scissor[0],scissor[1],scissor[2],scissor[3]);
    glBlendFuncSeparate(srcRGB,dstRGB,srcAlpha,dstAlpha);glDepthMask(depthMask);
    if(depth)glEnable(GL_DEPTH_TEST);else glDisable(GL_DEPTH_TEST);if(cull)glEnable(GL_CULL_FACE);else glDisable(GL_CULL_FACE);
    if(blend)glEnable(GL_BLEND);else glDisable(GL_BLEND);if(scissorOn)glEnable(GL_SCISSOR_TEST);else glDisable(GL_SCISSOR_TEST);
    original();
    if(::rmgxr::hud_interleave::pixelProbe)::rmgxr::hud_interleave::pixelProbe(2,program,ndcGeometry);
}
