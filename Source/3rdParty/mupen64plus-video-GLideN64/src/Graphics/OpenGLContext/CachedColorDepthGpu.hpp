#pragma once
#include <array>
#include <cmath>
namespace rmgxr::cached_color_depth {
// GLideN64's source FBO stores N64 screen Y downward (the ordinary shader
// applies -viewportScaleY; the final desktop presentation handles its orientation).
// Recover raw game clip coordinates here, not conventional bottom-up GL UVs.
inline std::array<float,4> SourceViewportMapping(float width,float height,const float*scale,const float*translate){
 return {width/scale[0],-height/scale[1],-translate[0]/scale[0],translate[1]/scale[1]};
}
// Samples live, provenance-matched source images. No saved draws or eye handles.
template<class Api>class Gpu {
 GLuint program=0,vao=0;
public:
 static constexpr const char* Vertex=R"GLSL(#version 330 core
 uniform sampler2D sourceDepth;
 uniform vec4 transform[4],window,uvToClip,depthInfo;
 uniform ivec2 grid;
 uniform int hideSky,boundedEdges;
 out vec3 sourceUv;
 const ivec2 corners[6]=ivec2[6](ivec2(0,0),ivec2(1,0),ivec2(1,1),ivec2(0,0),ivec2(1,1),ivec2(0,1));
 vec2 point(int id){int cell=id/6;return mix(window.xy,window.zw,(vec2(cell%grid.x,cell/grid.x)+vec2(corners[id%6]))/vec2(grid));}
 float readDepth(vec2 p){ivec2 size=textureSize(sourceDepth,0);return texelFetch(sourceDepth,clamp(ivec2(p*vec2(size)),ivec2(0),size-1),0).r;}
 float clipW(float d){return d>=.999999?1e7:depthInfo.w/((d-depthInfo.y)/depthInfo.x-depthInfo.z);}
 float clipZ(float d,float w){return d>=.999999?depthInfo.z+depthInfo.w/w:(d-depthInfo.y)/depthInfo.x;}
 void main(){
  vec2 uv=point(gl_VertexID);int first=(gl_VertexID/3)*3;float lo=1e30,hi=0;int sky=0;vec2 screenLo=vec2(1e30),screenHi=vec2(-1e30);bool forward=true;mat4 clipTransform=mat4(transform[0],transform[1],transform[2],transform[3]);
  for(int i=0;i<3;++i){vec2 p=point(first+i);float d=readDepth(p);sky+=int(d>=.999999);float w=clipW(d);lo=min(lo,w);hi=max(hi,w);
   if(boundedEdges!=0){vec4 q=clipTransform*vec4(p*uvToClip.xy+uvToClip.zw,clipZ(d,w),1)*w;forward=forward&&q.w>0;if(q.w>0){screenLo=min(screenLo,q.xy/q.w);screenHi=max(screenHi,q.xy/q.w);}}
  }
  bool smallEdge=boundedEdges!=0&&hideSky==0&&forward&&lo>0&&max(screenHi.x-screenLo.x,screenHi.y-screenLo.y)<.08;
  if((((sky>0&&sky<3)||(sky==0&&(lo<=0||hi>lo*8)))&&!smallEdge)||(sky==3&&hideSky!=0)){gl_Position=vec4(2,2,2,1);return;}
  float d=readDepth(uv),w=sky==3?1e7:clipW(d);
  float z=clipZ(d,w);
  sourceUv=vec3(uv*w,w);
  vec4 source=vec4(uv*uvToClip.xy+uvToClip.zw,z,1)*w;
  gl_Position=mat4(transform[0],transform[1],transform[2],transform[3])*source;
  if(d>=.999999)gl_Position.z=gl_Position.w*.999999;
 }
 )GLSL";
 static constexpr const char* Fragment=R"GLSL(#version 330 core
 uniform sampler2D sourceColor;in vec3 sourceUv;out vec4 color;
 void main(){color=vec4(texture(sourceColor,sourceUv.xy/sourceUv.z).rgb,1);}
 )GLSL";
 void Destroy(Api*g){if(program)g->DeleteProgram(program);if(vao)g->DeleteVertexArrays(1,&vao);program=vao=0;}
 bool Create(Api*g){
  if(program&&vao)return true;if(program)Destroy(g);GLuint shaders[2]{};bool ok=true;
  for(unsigned i=0;i<2;++i){shaders[i]=g->CreateShader(i?GL_FRAGMENT_SHADER:GL_VERTEX_SHADER);const char*s=i?Fragment:Vertex;g->ShaderSource(shaders[i],1,&s,nullptr);g->CompileShader(shaders[i]);GLint status=0;g->GetShaderiv(shaders[i],GL_COMPILE_STATUS,&status);ok&=status!=0;}
  if(ok){program=g->CreateProgram();for(auto s:shaders)g->AttachShader(program,s);g->LinkProgram(program);GLint status=0;g->GetProgramiv(program,GL_LINK_STATUS,&status);ok=status!=0;}
  for(auto s:shaders)if(s)g->DeleteShader(s);if(!ok){Destroy(g);return false;}g->GenVertexArrays(1,&vao);return vao!=0;
 }
 struct State{
  Api*g;GLint program,vao,fbo,viewport[4],active,textures[2],func;GLfloat range[2];GLboolean mask;
  static constexpr std::array<GLenum,15>caps{GL_DEPTH_TEST,GL_BLEND,GL_CULL_FACE,GL_SCISSOR_TEST,GL_STENCIL_TEST,GL_POLYGON_OFFSET_FILL,GL_CLIP_DISTANCE0,GL_CLIP_DISTANCE1,GL_CLIP_DISTANCE2,GL_CLIP_DISTANCE3,GL_CLIP_DISTANCE4,GL_CLIP_DISTANCE5,GL_CLIP_DISTANCE6,GL_CLIP_DISTANCE7,GL_FRAMEBUFFER_SRGB};std::array<GLboolean,15>enabled{};
  State(Api*a):g(a){g->GetIntegerv(GL_CURRENT_PROGRAM,&program);g->GetIntegerv(GL_VERTEX_ARRAY_BINDING,&vao);g->GetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&fbo);g->GetIntegerv(GL_VIEWPORT,viewport);g->GetIntegerv(GL_ACTIVE_TEXTURE,&active);for(unsigned i=0;i<2;++i){g->ActiveTexture(GL_TEXTURE0+i);g->GetIntegerv(GL_TEXTURE_BINDING_2D,&textures[i]);}g->GetIntegerv(GL_DEPTH_FUNC,&func);g->GetBooleanv(GL_DEPTH_WRITEMASK,&mask);g->GetFloatv(GL_DEPTH_RANGE,range);for(unsigned i=0;i<caps.size();++i){enabled[i]=g->IsEnabled(caps[i]);g->Disable(caps[i]);}}
  ~State(){g->UseProgram(program);g->BindVertexArray(vao);g->BindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo);g->Viewport(viewport[0],viewport[1],viewport[2],viewport[3]);g->DepthFunc(func);g->DepthMask(mask);g->DepthRangef(range[0],range[1]);for(unsigned i=0;i<2;++i){g->ActiveTexture(GL_TEXTURE0+i);g->BindTexture(GL_TEXTURE_2D,textures[i]);}g->ActiveTexture(active);for(unsigned i=0;i<caps.size();++i)if(enabled[i])g->Enable(caps[i]);else g->Disable(caps[i]);}
 };
 bool Draw(Api*g,GLuint color,GLuint depth,const std::array<GLuint,2>&fbos,unsigned width,unsigned height,const std::array<std::array<float,16>,2>&matrices,const std::array<float,4>&window,const std::array<float,4>&uvToClip,const std::array<float,4>&depthInfo,bool hideSky){
  return DrawStereo(g,{color,color},{depth,depth},fbos,width,height,matrices,window,uvToClip,{depthInfo,depthInfo},hideSky);
 }
 bool DrawStereo(Api*g,const std::array<GLuint,2>&colors,const std::array<GLuint,2>&depths,const std::array<GLuint,2>&fbos,unsigned width,unsigned height,const std::array<std::array<float,16>,2>&matrices,const std::array<float,4>&window,const std::array<float,4>&uvToClip,const std::array<std::array<float,4>,2>&depthInfos,bool hideSky,bool outputEncoded=false){
  if(!colors[0]||!colors[1]||!depths[0]||!depths[1]||!fbos[0]||!fbos[1]||!width||!height||depthInfos[0][0]<=0||depthInfos[1][0]<=0)return false;
  for(const auto&d:depthInfos)for(float v:d)if(!std::isfinite(v))return false;
  for(const auto&m:matrices)for(float v:m)if(!std::isfinite(v))return false;
  for(const auto&a:{window,uvToClip})for(float v:a)if(!std::isfinite(v))return false;
  if(window[0]<0||window[1]<0||window[2]>1||window[3]>1||window[2]<=window[0]||window[3]<=window[1])return false;
  GLboolean mask[4]{};g->GetBooleanv(GL_COLOR_WRITEMASK,mask);for(auto m:mask)if(!m)return false;
  State state(g);if(!Create(g))return false;
  if(!outputEncoded&&state.enabled.back())g->Enable(GL_FRAMEBUFFER_SRGB);
  g->UseProgram(program);g->BindVertexArray(vao);
  g->Uniform1i(g->GetUniformLocation(program,"sourceColor"),0);g->Uniform1i(g->GetUniformLocation(program,"sourceDepth"),1);
  g->Uniform4fv(g->GetUniformLocation(program,"window"),1,window.data());g->Uniform4fv(g->GetUniformLocation(program,"uvToClip"),1,uvToClip.data());g->Uniform2i(g->GetUniformLocation(program,"grid"),160,120);g->Uniform1i(g->GetUniformLocation(program,"hideSky"),hideSky);g->Uniform1i(g->GetUniformLocation(program,"boundedEdges"),outputEncoded?1:0);
  g->Enable(GL_DEPTH_TEST);g->DepthFunc(GL_LEQUAL);g->DepthMask(GL_TRUE);g->DepthRangef(0,1);
  for(unsigned eye=0;eye<2;++eye){g->ActiveTexture(GL_TEXTURE0);g->BindTexture(GL_TEXTURE_2D,colors[eye]);g->ActiveTexture(GL_TEXTURE1);g->BindTexture(GL_TEXTURE_2D,depths[eye]);g->Uniform4fv(g->GetUniformLocation(program,"depthInfo"),1,depthInfos[eye].data());g->BindFramebuffer(GL_DRAW_FRAMEBUFFER,fbos[eye]);g->Viewport(0,0,width,height);g->Uniform4fv(g->GetUniformLocation(program,"transform"),4,matrices[eye].data());g->DrawArrays(GL_TRIANGLES,0,160*120*6);}
  return true;
 }
};
}
