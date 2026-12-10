// Current-source-frame upper opening geometry and one live edge-color sample.
// No retained scene images, source replay, image stretch or CPU readback.
inline GLuint gCylinderCapVao=0,gCylinderCapVbo=0,gCylinderCapTexture=0,gCylinderCapFbo=0,gCylinderCapProgram=0;
inline GLint gCylinderCapMatrix=-1,gCylinderCapSampler=-1;
inline bool gCylinderCapColor=false,gCylinderCapPainted=false;
inline camera::Matrix gCylinderCapInverse{};
inline std::vector<::rmgxr::cylindrical_sky::Point>gCylinderCapMesh;
inline void ResetCylindricalCapFrame(){gCylinderCapColor=gCylinderCapPainted=false;gCylinderCapMesh.clear();}
inline void DestroyCylindricalCap(){
 if(gCylinderCapProgram)glDeleteProgram(gCylinderCapProgram);if(gCylinderCapVao)glDeleteVertexArrays(1,&gCylinderCapVao);if(gCylinderCapVbo)glDeleteBuffers(1,&gCylinderCapVbo);
 if(gCylinderCapTexture)glDeleteTextures(1,&gCylinderCapTexture);if(gCylinderCapFbo)glDeleteFramebuffers(1,&gCylinderCapFbo);
 gCylinderCapVao=gCylinderCapVbo=gCylinderCapTexture=gCylinderCapFbo=gCylinderCapProgram=0;gCylinderCapMatrix=gCylinderCapSampler=-1;ResetCylindricalCapFrame();
}
inline bool CreateCylindricalCap(){
 if(gCylinderCapProgram)return true;
 const char*vertex="#version 330 core\nlayout(location=0)in vec4 position;uniform vec4 transform[4];void main(){vec4 p=mat4(transform[0],transform[1],transform[2],transform[3])*position;gl_Position=vec4(p.xy,p.w*.9999,p.w);}";
 const char*fragment="#version 330 core\nuniform sampler2D edgeColor;out vec4 color;void main(){color=vec4(texture(edgeColor,vec2(.5)).rgb,1);}";
 GLuint shaders[2]{};bool okay=true;
 for(unsigned i=0;i<2;++i){shaders[i]=glCreateShader(i?GL_FRAGMENT_SHADER:GL_VERTEX_SHADER);const char*s=i?fragment:vertex;glShaderSource(shaders[i],1,&s,nullptr);glCompileShader(shaders[i]);GLint status=0;glGetShaderiv(shaders[i],GL_COMPILE_STATUS,&status);okay&=status!=0;}
 if(okay){gCylinderCapProgram=glCreateProgram();for(auto s:shaders)glAttachShader(gCylinderCapProgram,s);glLinkProgram(gCylinderCapProgram);GLint status=0;glGetProgramiv(gCylinderCapProgram,GL_LINK_STATUS,&status);okay=status!=0;}
 for(auto s:shaders)if(s)glDeleteShader(s);
 if(!okay){DestroyCylindricalCap();return false;}
 gCylinderCapMatrix=glGetUniformLocation(gCylinderCapProgram,"transform");gCylinderCapSampler=glGetUniformLocation(gCylinderCapProgram,"edgeColor");
 glGenVertexArrays(1,&gCylinderCapVao);glGenBuffers(1,&gCylinderCapVbo);glGenTextures(1,&gCylinderCapTexture);glGenFramebuffers(1,&gCylinderCapFbo);
 if(!gCylinderCapVao||!gCylinderCapVbo||!gCylinderCapTexture||!gCylinderCapFbo){DestroyCylindricalCap();return false;}
 glBindTexture(GL_TEXTURE_2D,gCylinderCapTexture);glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
 glBindFramebuffer(GL_DRAW_FRAMEBUFFER,gCylinderCapFbo);glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,gCylinderCapTexture,0);
 if(glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE){DestroyCylindricalCap();return false;}return true;
}
inline void QueueCylindricalCap(GLint program){
 if(!gCylindricalCapTriangle||!gCylindricalCapSample||gCylinderCapPainted||gCylinderCapMesh.size()+3>384)return;
 if(!gCylinderCapColor){
  SkyGlState state;GLint buffer=0;glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&buffer);
  struct RestoreBuffer{GLint value;~RestoreBuffer(){glBindBuffer(GL_ARRAY_BUFFER,value);}}restore{buffer};
  if(!CreateCylindricalCap())return;
  const auto native=UniformLocation(program,uniform_locations::Slot::NativeCameraEnabled),matrix=UniformLocation(program,uniform_locations::Slot::NativeClipFromGameClip),direct=UniformLocation(program,uniform_locations::Slot::DirectProjectionEnabled);
  if(native<0||matrix<0||direct<0)return;
  glBindFramebuffer(GL_DRAW_FRAMEBUFFER,gCylinderCapFbo);glViewport(0,0,1,1);glBindTexture(GL_TEXTURE_2D,state.texture);glUseProgram(program);
  for(auto cap:SkyGlState::caps)glDisable(cap);glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glDepthMask(GL_FALSE);
  glBindVertexArray(gCylinderCapVao);glBindBuffer(GL_ARRAY_BUFFER,gCylinderCapVbo);
  using V=::rmgxr::mixed_raster::LiveVertex;glBufferData(GL_ARRAY_BUFFER,sizeof(*gCylindricalCapSample),gCylindricalCapSample->data(),GL_STREAM_DRAW);
  const unsigned index[]={0,1,2,3,4,8},size[]={4,4,2,1,4,2};const size_t offset[]={offsetof(V,position),offsetof(V,color),offsetof(V,uv),offsetof(V,lights),offsetof(V,modify),offsetof(V,bary)};
  for(unsigned i=0;i<6;++i){glEnableVertexAttribArray(index[i]);glVertexAttribPointer(index[i],size[i],GL_FLOAT,GL_FALSE,sizeof(V),reinterpret_cast<const void*>(offset[i]));}
  GLfloat clear[4]{};glGetFloatv(GL_COLOR_CLEAR_VALUE,clear);glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT);glClearColor(clear[0],clear[1],clear[2],clear[3]);
  camera::Matrix identity{};identity[0]=identity[5]=identity[10]=identity[15]=1;
  ResetStereoPass(program);SetIntegerUniform(program,uniform_locations::Slot::NativeCameraEnabled,1);SetIntegerUniform(program,uniform_locations::Slot::DirectProjectionEnabled,1);glUniform4fv(matrix,4,identity.data());SetIntegerUniform(program,uniform_locations::Slot::ScreenDepth,1);
  glDrawArrays(GL_TRIANGLES,0,6);ResetStereoPass(program);gCylinderCapColor=true;gCylinderCapInverse=gEnvironmentDmaInverse;
 }
 if(gCylinderCapColor)gCylinderCapMesh.insert(gCylinderCapMesh.end(),gCylindricalCapTriangle->begin(),gCylindricalCapTriangle->end());
}
inline void FlushCylindricalCap(){
 if(!gCylinderCapColor||gCylinderCapPainted||gCylinderCapMesh.empty()||!gTargetsReady)return;
 std::array<camera::Matrix,2>transforms{};for(unsigned eye=0;eye<2;++eye)if(!environment_mesh::RotationOnly(gCylinderCapInverse,gNativeClipFromGameView[eye],transforms[eye]))return;
 SkyGlState state;GLfloat depthRange[2]{};glGetFloatv(GL_DEPTH_RANGE,depthRange);GLint buffer=0,depthFunc=0;glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&buffer);glGetIntegerv(GL_DEPTH_FUNC,&depthFunc);
 glUseProgram(gCylinderCapProgram);glBindVertexArray(gCylinderCapVao);glBindBuffer(GL_ARRAY_BUFFER,gCylinderCapVbo);glBufferData(GL_ARRAY_BUFFER,gCylinderCapMesh.size()*sizeof(gCylinderCapMesh[0]),gCylinderCapMesh.data(),GL_STREAM_DRAW);
 glEnableVertexAttribArray(0);glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,sizeof(gCylinderCapMesh[0]),nullptr);
 for(auto cap:SkyGlState::caps)glDisable(cap);glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);glDepthRangef(1,1);glDepthMask(GL_FALSE);glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
 glBindTexture(GL_TEXTURE_2D,gCylinderCapTexture);glUniform1i(gCylinderCapSampler,0);
 for(unsigned eye=0;eye<2;++eye){glBindFramebuffer(GL_DRAW_FRAMEBUFFER,gEyeFramebuffers[gRenderBank][eye]);glViewport(0,0,kEyeWidth,kEyeHeight);glUniform4fv(gCylinderCapMatrix,4,transforms[eye].data());glDrawArrays(GL_TRIANGLES,0,GLsizei(gCylinderCapMesh.size()));}
 glDepthFunc(depthFunc);glDepthRangef(depthRange[0],depthRange[1]);glBindBuffer(GL_ARRAY_BUFFER,buffer);gCylinderCapPainted=true;
 static unsigned reports=0;if(reports++<4)LOG(LOG_MINIMAL,"1.10C CYLINDRICAL-ZENITH live source edge color, %u rim triangles; no UV stretch or source draw",unsigned(gCylinderCapMesh.size()/3));
}
