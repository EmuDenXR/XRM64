inline GLuint gSplitBaseProgram=0,gSplitBaseVao=0;
inline void DestroySplitBase(){if(gSplitBaseProgram)glDeleteProgram(gSplitBaseProgram);if(gSplitBaseVao)glDeleteVertexArrays(1,&gSplitBaseVao);gSplitBaseProgram=gSplitBaseVao=0;}
inline bool CreateSplitBase(){
 if(gSplitBaseProgram&&gSplitBaseVao)return true;
 GLuint shaders[2]{};bool okay=true;
 for(unsigned i=0;i<2;++i){shaders[i]=glCreateShader(i?GL_FRAGMENT_SHADER:GL_VERTEX_SHADER);const char*s=i?split_base::Fragment:split_base::Vertex;glShaderSource(shaders[i],1,&s,nullptr);glCompileShader(shaders[i]);GLint status=0;glGetShaderiv(shaders[i],GL_COMPILE_STATUS,&status);okay&=status!=0;}
 if(okay){gSplitBaseProgram=glCreateProgram();for(auto shader:shaders)glAttachShader(gSplitBaseProgram,shader);glLinkProgram(gSplitBaseProgram);GLint status=0;glGetProgramiv(gSplitBaseProgram,GL_LINK_STATUS,&status);okay=status!=0;}
 for(auto shader:shaders)if(shader)glDeleteShader(shader);
 if(!okay){DestroySplitBase();return false;}glGenVertexArrays(1,&gSplitBaseVao);if(!gSplitBaseVao){DestroySplitBase();return false;}return true;
}
#include "NativeSplitRasterObserve.inl"
inline void DrawSplitBase(){
 auto&pair=overlay::gSharedPhase.splitBase;
 if(!pair.complete||pair.painted||pair.target!=gDP.colorImage.address||gMixedRealityMode||manual_draw::current.active||!gExternalTargets||!gTargetsReady)return;
 camera::Matrix lens;if(!camera_policy::Inverse(&gSP.matrix.projection[0][0],lens))return;
 std::array<std::array<float,3>,2>planes{};
 for(unsigned eye=0;eye<2;++eye)if(!split_base::Plane(lens,camera::Multiply(gNativeClipFromGameView[eye],gSceneCameraLock.Correction()),1-2*pair.split/pair.height,planes[eye]))return;
 if(!(IS_GL_FUNCTION_VALID(ColorMaski))||!CreateSplitBase())return;
 struct Api{
  void GetIntegerv(GLenum p,GLint*v){::glGetIntegerv(p,v);}
  void GetBooleanv(GLenum p,GLboolean*v){::glGetBooleanv(p,v);}
  GLboolean IsEnabled(GLenum p){return ::glIsEnabled(p);}
  void Disable(GLenum p){::glDisable(p);}
  void Enable(GLenum p){::glEnable(p);}
  void ColorMaski(GLuint i,GLboolean a,GLboolean b,GLboolean c,GLboolean d){ptrColorMaski(i,a,b,c,d);}
  void DepthMask(GLboolean a){::glDepthMask(a);}
  void UseProgram(GLuint p){::glUseProgram(p);}
  void BindVertexArray(GLuint p){::glBindVertexArray(p);}
  void BindFramebuffer(GLenum p,GLuint v){::glBindFramebuffer(p,v);}
  void Viewport(GLint a,GLint b,GLsizei c,GLsizei d){::glViewport(a,b,c,d);}
  void Uniform4fv(GLint a,GLsizei b,const GLfloat*c){::glUniform4fv(a,b,c);}
  void Uniform3fv(GLint a,GLsizei b,const GLfloat*c){::glUniform3fv(a,b,c);}
  GLint GetUniformLocation(GLuint a,const char*b){return ::glGetUniformLocation(a,b);}
  void DrawArrays(GLenum a,GLint b,GLsizei c){::glDrawArrays(a,b,c);}
 }api;
 split_base::Paint(api,gSplitBaseProgram,gSplitBaseVao,gEyeFramebuffers[gRenderBank],kEyeWidth,kEyeHeight,planes,pair);
 pair.painted=true;++gDirectPairs;gFrameHasDraws=true;
 static unsigned notes=0;if(notes++<6)LOG(LOG_MINIMAL,"1.22A SPLIT-RASTER-BASE two proved opaque source fills; far ray colours before cloud/world geometry, target=%u",pair.target);
}
