inline void PublishSourceBandSky(){
 if(gSourceBandPainted==gDirectSerial||!gSourceBand.Sky(gDirectSerial,gDP.colorImage.address))return;
 camera::Matrix inverse;if(!camera::InverseCameraProjection(gSourceBand.projection.data(),inverse,true))return;
 ModelCardState saved;for(auto cap:SkyGlState::caps)glDisable(cap);glColorMask(1,1,1,1);glDepthMask(GL_FALSE);
 if(!CreateEnvironmentCanvas(std::clamp(std::max(kEyeWidth,kEyeHeight),512U,2048U)))return;
 // Create binds its private target: restore original source before copying.
 glBindFramebuffer(GL_DRAW_FRAMEBUFFER,saved.state.fbo);
 if(!CopyCapturedSourceBand(gEnvironmentCanvasFramebuffer,gEnvironmentCanvasSize))return;
 glBindTexture(GL_TEXTURE_2D,gEnvironmentCanvasTexture);
 const auto&r=gSourceBand.bounds;const float w=gSourceBand.width,h=gSourceBand.height;
 const float domain[]{2*r[0]/w-1,2*r[2]/w-1,1-2*r[3]/h,1-2*r[1]/h};const float half=std::atan((r[2]-r[0])/w*inverse[0]);
 const float repeats=std::clamp(2*std::round(3.14159265359f/std::max(half,.0001f)/2),2.f,64.f);const float lens[]{repeats,1/inverse[5],0,0};
 // Retain only this proved opaque material, not a composited source frame.
 auto&held=gRetainedMixedSky;GLint read=0;glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read);
 if(!held.texture)glGenTextures(1,&held.texture);if(!held.texture)return;glBindTexture(GL_TEXTURE_2D,held.texture);
 if(held.size!=gEnvironmentCanvasSize){glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,gEnvironmentCanvasSize,gEnvironmentCanvasSize,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);held.size=gEnvironmentCanvasSize;}
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
 glBindFramebuffer(GL_READ_FRAMEBUFFER,gEnvironmentCanvasFramebuffer);glCopyTexSubImage2D(GL_TEXTURE_2D,0,0,0,0,0,held.size,held.size);glBindFramebuffer(GL_READ_FRAMEBUFFER,read);
 held.sourceDepth=gDP.depthImageAddress;held.ObserveTarget(gDP.colorImage.address);held.valid=true;held.live=true;held.pendingCalibration=true;held.painted=false;held.age=0;held.edgeFill=3;std::copy(domain,domain+4,held.bounds.begin());std::copy(lens,lens+4,held.lens.begin());
 camera::Matrix current;if(camera_policy::Inverse(&gSP.matrix.projection[0][0],current))RenderRetainedMixedSky(current);
 gSourceBandPainted=gDirectSerial;++gDirectPairs;gFrameHasDraws=true;
}
