// Optional live-material experiment. Private current-frame vertices; no replay.
inline GLuint gProjectiveSkyVao=0,gProjectiveSkyVbo=0;
inline ::rmgxr::projective_sky::LayerPublications gFadingLayerPublications;
inline void DestroyProjectiveSky(){
 if(gProjectiveSkyVao)glDeleteVertexArrays(1,&gProjectiveSkyVao);
 if(gProjectiveSkyVbo)glDeleteBuffers(1,&gProjectiveSkyVbo);
 gProjectiveSkyVao=gProjectiveSkyVbo=0;gFadingLayerPublications={};
}
inline bool DrawProjectiveSky(GLint program){
 using namespace ::rmgxr;
 if(gProjectiveSkyPlane.depthLayer&&gFadingLayerPublications.Contains(gDirectSerial,gProjectiveSkyPlane))return true;
 std::array<sky::RayMatrix,2>rays{};
 std::array<std::vector<projective_sky::Vertex>,2>meshes;
 for(unsigned eye=0;eye<2;++eye){
  if(!sky::Unproject(gNativeClipFromGameView[eye],rays[eye]))return false;
  meshes[eye]=projective_sky::Mesh(gProjectiveSkyPlane,rays[eye],gProjectiveSkyPlane.depthLayer?gProjectiveSkyPlane.sourceFx:gSP.matrix.projection[0][0],gProjectiveSkyPlane.depthLayer?gProjectiveSkyPlane.sourceFy:gSP.matrix.projection[1][1],VI.width,VI.height);
 }
 const auto location=[&](uniform_locations::Slot slot){return uniform_locations::Local().Get(unsigned(program),slot,[](unsigned id,const char*name){return glGetUniformLocation(id,name);});};
 const auto native=location(uniform_locations::Slot::NativeCameraEnabled),direct=location(uniform_locations::Slot::DirectProjectionEnabled),plane=location(uniform_locations::Slot::DirectClipFromPlane),mapping=location(uniform_locations::Slot::DirectSourceToNdc);
 if(native<0||direct<0||plane<0||mapping<0)return false;
 SkyGlState state;GLint previousDepthFunc=0;glGetIntegerv(GL_DEPTH_FUNC,&previousDepthFunc);
 struct BufferState{GLint previous=0;BufferState(){glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&previous);}~BufferState(){glBindBuffer(GL_ARRAY_BUFFER,previous);}}bufferState;
 if(!gProjectiveSkyVao)glGenVertexArrays(1,&gProjectiveSkyVao);
 if(!gProjectiveSkyVbo)glGenBuffers(1,&gProjectiveSkyVbo);
 if(!gProjectiveSkyVao||!gProjectiveSkyVbo){DestroyProjectiveSky();return false;}
 glBindVertexArray(gProjectiveSkyVao);glBindBuffer(GL_ARRAY_BUFFER,gProjectiveSkyVbo);
 using V=projective_sky::Vertex;
 const auto attribute=[&](unsigned index,int size,size_t offset){glEnableVertexAttribArray(index);glVertexAttribPointer(index,size,GL_FLOAT,GL_FALSE,sizeof(V),reinterpret_cast<const void*>(offset));};
 attribute(0,4,offsetof(V,position));attribute(1,4,offsetof(V,color));attribute(2,2,offsetof(V,st));attribute(3,1,offsetof(V,lights));attribute(4,4,offsetof(V,modify));attribute(8,2,offsetof(V,bary));
 glUseProgram(program);ResetStereoPass(program);SetIntegerUniform(program,uniform_locations::Slot::NativeCameraEnabled,0);SetIntegerUniform(program,uniform_locations::Slot::DirectProjectionEnabled,1);
 if(gProjectiveSkyPlane.depthLayer){const auto depth=location(uniform_locations::Slot::ScreenDepth);if(depth>=0)SetIntegerUniform(program,uniform_locations::Slot::ScreenDepth,1);}
 camera::Matrix identity{};identity[0]=identity[5]=identity[10]=identity[15]=1;
 const auto source=raster_mapping::SourceToNdc(VI.width,VI.height,false);
 glUniform4fv(plane,4,identity.data());glUniform4fv(mapping,1,source.data());
 for(auto cap:SkyGlState::caps)if(!gProjectiveSkyPlane.depthLayer||cap!=GL_BLEND)glDisable(cap);
 if(gProjectiveSkyPlane.depthLayer){glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);}
 glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glDepthMask(GL_FALSE);
 GLfloat clear[4]{};glGetFloatv(GL_COLOR_CLEAR_VALUE,clear);
 const auto&fog=gProjectiveSkyPlane.lo;
 for(unsigned eye=0;eye<2;++eye){
  glBindFramebuffer(GL_DRAW_FRAMEBUFFER,gEyeFramebuffers[gRenderBank][eye]);glViewport(0,0,kEyeWidth,kEyeHeight);
  // The proven opaque sky precedes world geometry. Fill only color; eye depth
  // and all subsequent world/HUD passes retain their existing lifecycle.
  if(!gProjectiveSkyPlane.depthLayer){glClearColor(fog[0],fog[1],fog[2],1);glClear(GL_COLOR_BUFFER_BIT);}
  const auto&mesh=meshes[eye];if(!mesh.empty()){glBufferData(GL_ARRAY_BUFFER,mesh.size()*sizeof(V),mesh.data(),GL_STREAM_DRAW);glDrawArrays(GL_TRIANGLES,0,GLsizei(mesh.size()));}
 }
 glClearColor(clear[0],clear[1],clear[2],clear[3]);glDepthFunc(previousDepthFunc);ResetStereoPass(program);
 if(gProjectiveSkyPlane.depthLayer)gFadingLayerPublications.Publish(gDirectSerial,gProjectiveSkyPlane);
 ++gDirectPairs;gFrameHasDraws=true;
 static unsigned logs=0;if(logs++<6)LOG(LOG_MINIMAL,"0.89A PROJECTIVE-SKY-EYES live combiner; owned same-tick mesh; rotation only; depth preserved");
 return true;
}
