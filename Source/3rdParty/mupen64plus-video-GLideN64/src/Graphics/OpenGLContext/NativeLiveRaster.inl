inline GLuint gLiveRasterVao=0,gLiveRasterVbo=0;
inline void DestroyLiveRaster(){if(gLiveRasterVbo)glDeleteBuffers(1,&gLiveRasterVbo);if(gLiveRasterVao)glDeleteVertexArrays(1,&gLiveRasterVao);gLiveRasterVao=gLiveRasterVbo=0;}
inline bool DrawLiveRaster(){
 const auto*v=::rmgxr::mixed_raster::liveVertices;if(!v)return false;
 GLint vao=0,buffer=0;glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&vao);glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&buffer);
 if(!gLiveRasterVao)glGenVertexArrays(1,&gLiveRasterVao);if(!gLiveRasterVbo)glGenBuffers(1,&gLiveRasterVbo);
 if(!gLiveRasterVao||!gLiveRasterVbo){glBindVertexArray(GLuint(vao));glBindBuffer(GL_ARRAY_BUFFER,GLuint(buffer));return false;}
 glBindVertexArray(gLiveRasterVao);glBindBuffer(GL_ARRAY_BUFFER,gLiveRasterVbo);
 using V=::rmgxr::mixed_raster::LiveVertex;const auto guarded=::rmgxr::mixed_raster::GuardedQuad(*v,gEnvironmentCanvasSize,gSP.viewport.vscale[0],gSP.viewport.vscale[1]);glBufferData(GL_ARRAY_BUFFER,sizeof(guarded),guarded.data(),GL_STREAM_DRAW);
 // GLideN64's triangle attribute ABI, shared by buffered/unbuffered shaders.
 const unsigned index[]={0,1,2,3,4,8},size[]={4,4,2,1,4,2};const size_t offset[]={offsetof(V,position),offsetof(V,color),offsetof(V,uv),offsetof(V,lights),offsetof(V,modify),offsetof(V,bary)};
 for(unsigned i=0;i<6;++i){glEnableVertexAttribArray(index[i]);glVertexAttribPointer(index[i],size[i],GL_FLOAT,GL_FALSE,sizeof(V),reinterpret_cast<const void*>(offset[i]));}
 glDrawArrays(GL_TRIANGLES,0,6);glBindVertexArray(GLuint(vao));glBindBuffer(GL_ARRAY_BUFFER,GLuint(buffer));return true;
}
