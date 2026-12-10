inline bool DrawRoomLightMask(){
 if(!gRoomLightQuad)return false;GLint vao=0,buffer=0;glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&vao);glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&buffer);
 if(!gLiveRasterVao)glGenVertexArrays(1,&gLiveRasterVao);if(!gLiveRasterVbo)glGenBuffers(1,&gLiveRasterVbo);
 if(!gLiveRasterVao||!gLiveRasterVbo)return false;
 glBindVertexArray(gLiveRasterVao);glBindBuffer(GL_ARRAY_BUFFER,gLiveRasterVbo);glBufferData(GL_ARRAY_BUFFER,sizeof(*gRoomLightQuad),gRoomLightQuad->data(),GL_STREAM_DRAW);
 using V=screen_attachment::LightVertex;const unsigned index[]{5,6,7,9},size[]{4,2,2,2};const size_t offset[]{offsetof(V,position),offsetof(V,uv),offsetof(V,uv),offsetof(V,bary)};
 for(unsigned i=0;i<4;++i){glEnableVertexAttribArray(index[i]);glVertexAttribPointer(index[i],size[i],GL_FLOAT,GL_FALSE,sizeof(V),reinterpret_cast<const void*>(offset[i]));}
 glDrawArrays(GL_TRIANGLES,0,6);glBindVertexArray(GLuint(vao));glBindBuffer(GL_ARRAY_BUFFER,GLuint(buffer));return true;
}
