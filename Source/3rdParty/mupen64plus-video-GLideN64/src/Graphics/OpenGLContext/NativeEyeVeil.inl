// Duplicate the current authored fullscreen solid command into both eyes.
// Retain its existing combiner/blending, but bypass world depth and head-plane
// placement. Original game/desktop command still executes exactly once.
template<class DrawFn>inline void DrawEyeVeil(GLint program,DrawFn&&draw,bool ndc,unsigned route){
    const auto original=[&]{if(route!=1)draw();};
    if(!EnsureTargets()||!ClearTargetsIfNeeded()){original();return;}
    const GLint enabled=glGetUniformLocation(program,"uRMGXRDirectProjectionEnabled"),matrix=glGetUniformLocation(program,"uRMGXRDirectClipFromPlane"),mapping=glGetUniformLocation(program,"uRMGXRDirectSourceToNdc");
    if(enabled<0||matrix<0||mapping<0){original();return;}
    {
        SkyGlState state;glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glDisable(GL_SCISSOR_TEST);glDepthMask(GL_FALSE);
        const GLint native=glGetUniformLocation(program,"uRMGXRNativeCameraEnabled");if(native>=0)SetIntegerUniform(program,uniform_locations::Slot::NativeCameraEnabled,0);
        camera::Matrix identity{};identity[0]=identity[5]=identity[10]=identity[15]=1;auto source=raster_mapping::SourceToNdc(VI.width,VI.height,ndc);
        const std::array<float,4>clip{float(gDP.scissor.ulx),float(gDP.scissor.uly),float(gDP.scissor.lrx),float(gDP.scissor.lry)};
        if(!ndc&&raster_mapping::BoundedVisibleScissor(VI.width,::rmgxr::two_d::LogicalHeight(VI.height),clip))source=raster_mapping::VisibleSourceToNdc(VI.width,VI.height,clip);
        const float visibleHeight=::rmgxr::two_d::LogicalHeight(VI.height);
        const bool centredMask=clip[0]>=0&&clip[1]>=0&&clip[2]<=VI.width&&clip[3]<=visibleHeight&&
            clip[2]-clip[0]>=VI.width*.9f&&clip[3]-clip[1]>=visibleHeight*.75f&&
            std::abs(clip[0]+clip[2]-VI.width)<=2&&std::abs(clip[1]+clip[3]-visibleHeight)<=2;
        if(!ndc&&centredMask)source=raster_mapping::VisibleSourceToNdc(VI.width,VI.height,clip);
        if(ndc&&(centredMask||raster_mapping::BoundedVisibleScissor(VI.width,visibleHeight,clip))){
            const float w=VI.width,h=::rmgxr::two_d::LogicalHeight(VI.height),cw=clip[2]-clip[0],ch=clip[3]-clip[1];
            source={w/cw,h/ch,(w-clip[0]-clip[2])/cw,(clip[1]+clip[3]-h)/ch};
        }
        glUniform4fv(matrix,4,identity.data());glUniform4fv(mapping,1,source.data());SetIntegerUniform(program,uniform_locations::Slot::DirectProjectionEnabled,1);
        for(unsigned eye=0;eye<2;++eye){glBindFramebuffer(GL_DRAW_FRAMEBUFFER,gEyeFramebuffers[gRenderBank][eye]);glViewport(0,0,kEyeWidth,kEyeHeight);draw();}
        ResetStereoPass(program);++gDirectPairs;gFrameHasDraws=true;
    }
    original();
}
