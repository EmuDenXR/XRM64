// Independent source tiles in array layers; never a merged panorama image.
inline GLuint gPanoramaProgram=0,gPanoramaVao=0,gPanoramaTexture=0;
struct PanoramaUniforms{GLint tiles=-1,origin=-1,tint=-1,rays=-1;};
inline PanoramaUniforms gPanoramaUniforms{};
inline panorama::Grid gPanoramaGrid{};
inline bool gPanoramaValid=false,gPanoramaFailed=false,gPanoramaUploaded=false,gPanoramaCurrentDraw=false;
inline uint64_t gPanoramaSerial=0,gPanoramaSearchSerial=0;
inline uint32_t gPanoramaHash=0;
inline camera::Matrix gPanoramaProjection{};
inline void DestroySharedPanorama(){
 if(gPanoramaProgram)glDeleteProgram(gPanoramaProgram);if(gPanoramaVao)glDeleteVertexArrays(1,&gPanoramaVao);if(gPanoramaTexture)glDeleteTextures(1,&gPanoramaTexture);
 gPanoramaProgram=gPanoramaVao=gPanoramaTexture=0;gPanoramaValid=gPanoramaFailed=gPanoramaUploaded=gPanoramaCurrentDraw=false;gPanoramaSerial=gPanoramaSearchSerial=0;gPanoramaHash=0;gPanoramaGrid={};gPanoramaUniforms={};
}
inline bool CreatePanoramaProgram(){
 if(!ptrTexImage3D)return false;if(gPanoramaProgram)return true;if(gPanoramaFailed)return false;
 GLuint shaders[2]{};bool okay=true;
 for(unsigned i=0;i<2;++i){shaders[i]=glCreateShader(i?GL_FRAGMENT_SHADER:GL_VERTEX_SHADER);const char*text=i?panorama::Fragment():sky::Vertex();glShaderSource(shaders[i],1,&text,nullptr);glCompileShader(shaders[i]);GLint status=0;glGetShaderiv(shaders[i],GL_COMPILE_STATUS,&status);okay&=status!=0;}
 if(okay){gPanoramaProgram=glCreateProgram();for(auto shader:shaders)glAttachShader(gPanoramaProgram,shader);glLinkProgram(gPanoramaProgram);GLint status=0;glGetProgramiv(gPanoramaProgram,GL_LINK_STATUS,&status);okay=status!=0;}
 for(auto shader:shaders)if(shader)glDeleteShader(shader);
 if(!okay){if(gPanoramaProgram)glDeleteProgram(gPanoramaProgram);gPanoramaProgram=0;gPanoramaFailed=true;return false;}
 gPanoramaUniforms={glGetUniformLocation(gPanoramaProgram,"skyTiles"),glGetUniformLocation(gPanoramaProgram,"skyOrigin"),glGetUniformLocation(gPanoramaProgram,"skyTint"),glGetUniformLocation(gPanoramaProgram,"skyRays")};
 glGenVertexArrays(1,&gPanoramaVao);glGenTextures(1,&gPanoramaTexture);return true;
}
inline bool SharedPanoramaMatchesCurrentDraw(){
 return gPanoramaValid&&gPanoramaUploaded&&gPanoramaSerial==gDirectSerial&&
  std::equal(gPanoramaProjection.begin(),gPanoramaProjection.end(),&gSP.matrix.projection[0][0])&&
  std::find(gPanoramaGrid.tiles.begin(),gPanoramaGrid.tiles.end(),gDP.textureImage.address)!=gPanoramaGrid.tiles.end();
}
inline bool SharedPanoramaOwnsCurrentDraw(){return gPanoramaCurrentDraw&&SharedPanoramaMatchesCurrentDraw();}
template<class Params>bool TrySharedPanorama(const Params&p,bool lle=false){
 gPanoramaCurrentDraw=false;
 if(::rmgxr::manual_draw::current.active)return false;
 if(!overlay::ScrollingRasterBackdrop(p,p.rmgxrScreenSpace,lle)||!DirectEnabled()||!Enabled()||p.rmgxrRoute==2||
    !p.combiner||!p.combiner->usesTexture()||gDP.textureImage.format!=G_IM_FMT_RGBA||gDP.textureImage.size!=G_IM_SIZ_16b||gSeenStereoGeometryThisFrame)return false;
 float u=0,pitch=0;const auto*m=&gSP.matrix.projection[0][0];const float height=two_d::LogicalHeight(VI.height);
 if(!panorama::Origin(m,float(VI.width),height,u,pitch))return false;
 ::rmgxr::perf::Scope prepareTiming(::rmgxr::perf::Bucket::SkyPrepare);
 panorama::Grid grid;
 if(gPanoramaValid&&gPanoramaGrid.segment<16&&(gSP.segment[gPanoramaGrid.segment]&0xffffffU)==gPanoramaGrid.base&&
    panorama::Validate(RDRAM,RDRAMSize,gPanoramaGrid.base,gPanoramaGrid.table,gPanoramaGrid.segment,gDP.textureImage.address,grid)){}
 else{
  gPanoramaValid=false;
  // Bound negative discovery work to one search every120 source frames.
  if(gPanoramaSearchSerial&&gDirectSerial>=gPanoramaSearchSerial&&gDirectSerial-gPanoramaSearchSerial<120)return false;
  gPanoramaSearchSerial=gDirectSerial;
  if(!panorama::Find(RDRAM,RDRAMSize,gSP.segment,gDP.textureImage.address,grid))return false;
 }
 if(!panorama::Matches(grid,gDP.textureImage.address,p,m,float(VI.width),height))return false;
 const unsigned first=!p.elements?0:unsigned(p.elementsType)==0x1401U?static_cast<const u8*>(p.elements)[0]:static_cast<const u16*>(p.elements)[0];
 const auto&v=p.vertices[first];const std::array<float,3>tint{v.r,v.g,v.b};for(float c:tint)if(!std::isfinite(c)||c<0||c>1.001f)return false;
 const unsigned count=p.elements?p.elementsCount:p.verticesCount;
 for(unsigned i=0;i<count;++i){const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?static_cast<const u8*>(p.elements)[i]:static_cast<const u16*>(p.elements)[i];const auto&vertex=p.vertices[j];if(!std::isfinite(vertex.a)||vertex.a<.999f||std::abs(vertex.r-v.r)>.001f||std::abs(vertex.g-v.g)>.001f||std::abs(vertex.b-v.b)>.001f)return false;}
 prepareTiming.Stop();
 // This path paints eyes before DrawPair's normal backdrop routing. Refresh
 // the frame policy before any cached match or GPU draw, including MR toggles.
 if(!EnsureTargets()||!gNativeCamera||!gExternalTargets)return false;
 if(::rmgxr::mixed_reality::Skip(gMixedRealityMode,gMixedRealityHideBackdrop,false,true,false)){
  // Retain only validated source-grid discovery, not a published eye image.
  // Returning to VR must upload afresh, without the negative-search cooldown.
  gPanoramaGrid=grid;gPanoramaValid=true;gPanoramaUploaded=false;gPanoramaSerial=0;return false;
 }
 if(SharedPanoramaMatchesCurrentDraw()){gPanoramaCurrentDraw=true;return true;}
 ::rmgxr::perf::Scope submitTiming(::rmgxr::perf::Bucket::SkySubmit);
 std::array<sky::RayMatrix,2>rays{};for(unsigned eye=0;eye<2;++eye)if(!sky::Unproject(gNativeClipFromGameView[eye],rays[eye]))return false;
 if(!CreatePanoramaProgram()||!ClearTargetsIfNeeded())return false;
 SkyGlState state;GLint imageHeight=0,skipImages=0;glGetIntegerv(GL_UNPACK_IMAGE_HEIGHT,&imageHeight);glGetIntegerv(GL_UNPACK_SKIP_IMAGES,&skipImages);GLint arrayBinding=0;glGetIntegerv(GL_TEXTURE_BINDING_2D_ARRAY,&arrayBinding);glBindTexture(GL_TEXTURE_2D_ARRAY,gPanoramaTexture);
 const auto hash=::rmgxr::perf::Measure(::rmgxr::perf::Bucket::SkyHash,[&]{return panorama::Fingerprint(RDRAM,grid);});
 if(!gPanoramaUploaded||gPanoramaGrid.base!=grid.base||gPanoramaGrid.table!=grid.table||gPanoramaHash!=hash){
  ::rmgxr::perf::Scope uploadTiming(::rmgxr::perf::Bucket::SkyUpload);
  std::vector<uint8_t>pixels;panorama::DecodeBorderedLayers(RDRAM,grid,pixels);
  glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);glPixelStorei(GL_UNPACK_ALIGNMENT,1);glPixelStorei(GL_UNPACK_ROW_LENGTH,0);glPixelStorei(GL_UNPACK_SKIP_ROWS,0);glPixelStorei(GL_UNPACK_SKIP_PIXELS,0);
  glPixelStorei(GL_UNPACK_IMAGE_HEIGHT,0);glPixelStorei(GL_UNPACK_SKIP_IMAGES,0);
  ptrTexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_RGBA8,34,34,64,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
  glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
  gPanoramaHash=hash;gPanoramaUploaded=true;
 }
 glUseProgram(gPanoramaProgram);glBindVertexArray(gPanoramaVao);for(auto cap:SkyGlState::caps)glDisable(cap);glDepthMask(GL_FALSE);glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
 glUniform1i(gPanoramaUniforms.tiles,0);glUniform2f(gPanoramaUniforms.origin,u,pitch);glUniform3fv(gPanoramaUniforms.tint,1,tint.data());
 for(unsigned eye=0;eye<2;++eye){glBindFramebuffer(GL_DRAW_FRAMEBUFFER,gEyeFramebuffers[gRenderBank][eye]);glViewport(0,0,kEyeWidth,kEyeHeight);glUniform4fv(gPanoramaUniforms.rays,3,rays[eye].data());glDrawArrays(GL_TRIANGLES,0,3);}
 glPixelStorei(GL_UNPACK_IMAGE_HEIGHT,imageHeight);glPixelStorei(GL_UNPACK_SKIP_IMAGES,skipImages);glBindTexture(GL_TEXTURE_2D_ARRAY,arrayBinding);
 gPanoramaGrid=grid;gPanoramaValid=gPanoramaCurrentDraw=true;gPanoramaSerial=gDirectSerial;std::copy(m,m+16,gPanoramaProjection.begin());++gDirectPairs;gFrameHasDraws=true;
 static unsigned logs=0;if(logs++<4||gDirectSerial%600==0)LOG(LOG_MINIMAL,"0.73B SHARED-TILE-SKY source array layers; no ROM key/merged image; segment=%u table=%x serial=%llu",grid.segment,grid.table,static_cast<unsigned long long>(gDirectSerial));
 return true;
}
