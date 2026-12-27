#include "RMGXRAngularBackground.h"
// Native VR only. Draw an isolated, current-frame sample of the validated
// sky mesh and continue its edges *behind* the unchanged game sky. No eye
// readback, rendered-scene color key, cached frame, or translation.
inline bool SkySurroundEnabled(){
 static const bool enabled=[](){const auto* s=std::getenv("RMG_XR_SKY_SURROUND");return !s||s[0]!='0';}();
 return enabled;
}
struct SkySurroundResources{
 GLuint program=0,vao=0,fbo=0,texture=0;
 GLint rays=-1,domain=-1;
 bool failed=false;
};
inline SkySurroundResources gSkySurround{};
inline void DestroySkySurround(){
 auto& r=gSkySurround;
 if(r.program)glDeleteProgram(r.program);
 if(r.vao)glDeleteVertexArrays(1,&r.vao);
 if(r.fbo)glDeleteFramebuffers(1,&r.fbo);
 if(r.texture)glDeleteTextures(1,&r.texture);
 r={};
}
inline const char* SkySurroundFragment(){return R"GLSL(#version 330 core
in vec2 skyNdc;
out vec4 color;
uniform vec4 rays[3];
uniform vec4 domain;
uniform sampler2D skySample;
void main(){
 vec3 d=rays[0].xyz*skyNdc.x+rays[1].xyz*skyNdc.y+rays[2].xyz;
 float side=domain.x;
 // The regular high-resolution callbacks cover this entire region,
 // including the requested copies. Allow a small overlap for rounding.
 if(d.z>0. && abs(d.x)<.998*side*d.z && abs(d.y)<.998*d.z)discard;
 // Maintain the exact tangent coordinate at the outer left/right rail.
 // Turn toward the horizon instead of inverting the plane behind the eye.
 float forward=max(0.,d.z);
 float overhang=max(0.,abs(d.x)-side*forward);
 float h=max(length(vec2(d.z,overhang*domain.y)),.000001);
 // The game's horizon is a plane through the eye. Extend offsets
 // from this plane, not absolute sky heights. Signed Z puts the rear
 // horizon on the opposite side, and h == d.z at the source rails.
 float y=domain.w+(d.y-domain.w*d.z)/h;
 float x=(d.x-clamp(round(.5*d.x/max(forward,.000001)),-domain.z,domain.z)*2.*forward)/max(forward,.000001);
 // Match the outermost copy above/below the aperture, easing any
 // residual horizontal variation to one pole/rear color.
 float rear=smoothstep(0.,.85,-d.z/h);
 x=clamp(x,-1.,1.)*(1.-rear)*(1.-smoothstep(1.,1.6,abs(y)));
 vec2 uv=.5+.5*vec2(x,clamp(y,-1.,1.));
 vec4 c=textureLod(skySample,uv,0.);
 if(c.a<.99)discard;
 color=vec4(c.rgb,1.);
}
)GLSL";}
constexpr int skySampleWidth=128,skySampleHeight=256;
inline bool CreateSkySurround(){
 auto& r=gSkySurround;
 if(r.failed)return false;
 if(r.program)return true;
 const auto fail=[](){DestroySkySurround();gSkySurround.failed=true;LOG(LOG_MINIMAL,"SKY-SURROUND: GPU unavailable, keeping original sky");return false;};
 r.program=glCreateProgram();
 if(!r.program)return fail();
 for(unsigned i=0;i<2;++i){
  GLuint shader=glCreateShader(i?GL_FRAGMENT_SHADER:GL_VERTEX_SHADER);
  if(!shader)return fail();
  const char* s=i?SkySurroundFragment():sky::Vertex();
  glShaderSource(shader,1,&s,nullptr);glCompileShader(shader);
  GLint ok=0;glGetShaderiv(shader,GL_COMPILE_STATUS,&ok);
  if(ok)glAttachShader(r.program,shader);
  glDeleteShader(shader);
  if(!ok)return fail();
 }
 glLinkProgram(r.program);GLint linked=0;glGetProgramiv(r.program,GL_LINK_STATUS,&linked);
 if(!linked)return fail();
 r.rays=glGetUniformLocation(r.program,"rays");r.domain=glGetUniformLocation(r.program,"domain");
 glGenVertexArrays(1,&r.vao);glGenTextures(1,&r.texture);glGenFramebuffers(1,&r.fbo);
 if(!r.vao||!r.texture||!r.fbo||r.rays<0||r.domain<0)return fail();
 glBindTexture(GL_TEXTURE_2D,r.texture);glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,skySampleWidth,skySampleHeight,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
 glBindFramebuffer(GL_DRAW_FRAMEBUFFER,r.fbo);glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,r.texture,0);
 if(glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)return fail();
 // The skySample sampler uses the initial OpenGL sampler binding (unit 0).
 return true;
}

template<class DrawFn>inline void PaintSkySurround(DrawFn&&draw,GLint matrix,const std::array<camera::Matrix,2>& transforms,
 const std::array<float,4>& aperture,const std::array<float,2>& scale,unsigned copies,const camera::Matrix& lens,float horizon){
 const float hx=.5f*(aperture[2]-aperture[0]),hy=.5f*(aperture[3]-aperture[1]);
 const float cx=aperture[0]+hx,cy=aperture[1]+hy;
 if(!(hx>.01f&&hy>.01f&&scale[0]>0&&scale[1]>0&&std::abs(lens[14])>1.e-8f))return;
 const float halfTan=std::abs(lens[0]/lens[14])*hx*scale[0];
 if(!std::isfinite(halfTan)||halfTan<.00001f)return;
 const float side=1.f+2.f*float(copies);
 std::array<sky::RayMatrix,2> rays;
 bool needed=false;
 for(unsigned eye=0;eye<2;++eye){
  // Convert normalized aperture coordinates into the exact homogeneous
  // angular transform used by the original center copy. Fold the constant
  // column into column Z so Unproject returns source rays, not positions.
  auto m=::rmgxr::angular_background::Tile(transforms[eye],scale,aperture,0);
  for(unsigned i=0;i<4;++i){
   m[8+i]=m[12+i]+cx*m[i]+cy*m[4+i];
   m[i]*=hx;m[4+i]*=hy;
  }
  if(!sky::Unproject(m,rays[eye]))return;
  const auto&r=rays[eye];
  for(int y:{-1,1})for(int x:{-1,1}){
   const float z=x*r[2]+y*r[6]+r[10];
   if(z<=0||std::abs(x*r[0]+y*r[4]+r[8])>=z*side||std::abs(x*r[1]+y*r[5]+r[9])>=z)needed=true;
  }
 }
 if(!needed)return;
 SkyGlState saved;
 if(!CreateSkySurround())return;
 const auto& r=gSkySurround;
 glBindTexture(GL_TEXTURE_2D,saved.texture);glActiveTexture(saved.active);
 glBindFramebuffer(GL_DRAW_FRAMEBUFFER,r.fbo);glViewport(0,0,skySampleWidth,skySampleHeight);
 for(auto cap:SkyGlState::caps)glDisable(cap);
 glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glDepthMask(GL_FALSE);
 GLfloat clear[4];glGetFloatv(GL_COLOR_CLEAR_VALUE,clear);
 glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT);glClearColor(clear[0],clear[1],clear[2],clear[3]);
 camera::Matrix capture{};
 capture[0]=1/hx;capture[5]=1/hy;capture[12]=-cx/hx;capture[13]=-cy/hy;capture[15]=1;
 glUniform4fv(matrix,4,capture.data());
 draw();
 glUseProgram(r.program);glBindVertexArray(r.vao);glActiveTexture(GL_TEXTURE0);
 glBindTexture(GL_TEXTURE_2D,r.texture);glViewport(0,0,kEyeWidth,kEyeHeight);
 const float domain[]{side,halfTan,float(copies),horizon};
 glUniform4fv(r.domain,1,domain);
 for(unsigned eye=0;eye<2;++eye){
  glBindFramebuffer(GL_DRAW_FRAMEBUFFER,gEyeFramebuffers[gRenderBank][eye]);
  glUniform4fv(r.rays,3,rays[eye].data());
  glDrawArrays(GL_TRIANGLES,0,3);
 }
 static unsigned logs=0;
 if(logs++<3)LOG(LOG_MINIMAL,"SKY-SURROUND: native angular field, current opaque sky; halfTan=%.4f copies=%u",halfTan,copies);
}
