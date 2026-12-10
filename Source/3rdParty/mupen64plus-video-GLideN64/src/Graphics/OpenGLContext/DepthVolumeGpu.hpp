#pragma once
#include <array>
namespace rmgxr::depth_volume {
template<class Api> class StencilVolume {
 GLuint program=0,quadVao=0;GLint transform=-1,screen=-1,opacity=-1;
 struct State {
  Api*g;GLint program,vao,fbo,viewport[4],front,cull,func,srcRgb,dstRgb,srcA,dstA,eqRgb,eqA,clearStencil;
  GLboolean mask[4],depthMask;std::array<GLint,14> stencil{};
  static constexpr std::array<GLenum,14> stencilNames{GL_STENCIL_FUNC,GL_STENCIL_REF,GL_STENCIL_VALUE_MASK,GL_STENCIL_WRITEMASK,GL_STENCIL_FAIL,GL_STENCIL_PASS_DEPTH_FAIL,GL_STENCIL_PASS_DEPTH_PASS,GL_STENCIL_BACK_FUNC,GL_STENCIL_BACK_REF,GL_STENCIL_BACK_VALUE_MASK,GL_STENCIL_BACK_WRITEMASK,GL_STENCIL_BACK_FAIL,GL_STENCIL_BACK_PASS_DEPTH_FAIL,GL_STENCIL_BACK_PASS_DEPTH_PASS};
  static constexpr std::array<GLenum,13> caps{GL_DEPTH_TEST,GL_CULL_FACE,GL_BLEND,GL_SCISSOR_TEST,GL_STENCIL_TEST,GL_CLIP_DISTANCE0,GL_CLIP_DISTANCE1,GL_CLIP_DISTANCE2,GL_CLIP_DISTANCE3,GL_CLIP_DISTANCE4,GL_CLIP_DISTANCE5,GL_CLIP_DISTANCE6,GL_CLIP_DISTANCE7};std::array<bool,13> enabled{};
  explicit State(Api*f):g(f){
   g->GetIntegerv(GL_CURRENT_PROGRAM,&program);g->GetIntegerv(GL_VERTEX_ARRAY_BINDING,&vao);g->GetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&fbo);g->GetIntegerv(GL_VIEWPORT,viewport);g->GetIntegerv(GL_FRONT_FACE,&front);g->GetIntegerv(GL_CULL_FACE_MODE,&cull);g->GetIntegerv(GL_DEPTH_FUNC,&func);g->GetBooleanv(GL_COLOR_WRITEMASK,mask);g->GetBooleanv(GL_DEPTH_WRITEMASK,&depthMask);g->GetIntegerv(GL_STENCIL_CLEAR_VALUE,&clearStencil);
   g->GetIntegerv(GL_BLEND_SRC_RGB,&srcRgb);g->GetIntegerv(GL_BLEND_DST_RGB,&dstRgb);g->GetIntegerv(GL_BLEND_SRC_ALPHA,&srcA);g->GetIntegerv(GL_BLEND_DST_ALPHA,&dstA);g->GetIntegerv(GL_BLEND_EQUATION_RGB,&eqRgb);g->GetIntegerv(GL_BLEND_EQUATION_ALPHA,&eqA);
   for(unsigned i=0;i<stencilNames.size();++i)g->GetIntegerv(stencilNames[i],&stencil[i]);for(unsigned i=0;i<caps.size();++i){enabled[i]=g->IsEnabled(caps[i]);g->Disable(caps[i]);}
  }
  ~State(){
   g->UseProgram(program);g->BindVertexArray(vao);g->BindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo);g->Viewport(viewport[0],viewport[1],viewport[2],viewport[3]);g->FrontFace(front);g->CullFace(cull);g->DepthFunc(func);g->ColorMask(mask[0],mask[1],mask[2],mask[3]);g->DepthMask(depthMask);g->ClearStencil(clearStencil);
   bool symmetric=true;for(unsigned i=0;i<7;++i)symmetric=symmetric&&stencil[i]==stencil[i+7];if(symmetric){g->StencilFunc(stencil[0],stencil[1],stencil[2]);g->StencilMask(stencil[3]);g->StencilOp(stencil[4],stencil[5],stencil[6]);}
   g->BlendFuncSeparate(srcRgb,dstRgb,srcA,dstA);g->BlendEquationSeparate(eqRgb,eqA);for(unsigned i=0;i<caps.size();++i)if(enabled[i])g->Enable(caps[i]);else g->Disable(caps[i]);
  }
 };
 bool Create(Api*g){
  if(program)return true;
  const char*vs="#version 330 core\nlayout(location=0)in vec4 position;uniform vec4 transform[4];uniform int screen;void main(){if(screen!=0){vec2 p=vec2(gl_VertexID&1,(gl_VertexID>>1)&1);gl_Position=vec4(p*2.-1.,0,1);}else gl_Position=mat4(transform[0],transform[1],transform[2],transform[3])*position;}";
  const char*fs="#version 330 core\nuniform float opacity;out vec4 color;void main(){color=vec4(0,0,0,opacity);}";
  GLuint shaders[2]{};bool ok=true;for(unsigned i=0;i<2;++i){shaders[i]=g->CreateShader(i?GL_FRAGMENT_SHADER:GL_VERTEX_SHADER);const char*s=i?fs:vs;g->ShaderSource(shaders[i],1,&s,nullptr);g->CompileShader(shaders[i]);GLint success=0;g->GetShaderiv(shaders[i],GL_COMPILE_STATUS,&success);ok=ok&&success;}
  if(ok){program=g->CreateProgram();for(auto s:shaders)g->AttachShader(program,s);g->LinkProgram(program);GLint success=0;g->GetProgramiv(program,GL_LINK_STATUS,&success);ok=success;}
  for(auto s:shaders)g->DeleteShader(s);if(!ok){if(program)g->DeleteProgram(program);program=0;return false;}
  transform=g->GetUniformLocation(program,"transform");screen=g->GetUniformLocation(program,"screen");opacity=g->GetUniformLocation(program,"opacity");g->GenVertexArrays(1,&quadVao);return quadVao!=0;
 }
public:
 unsigned failure=0;
 template<class Draw>bool DrawPass(Api*g,const std::array<GLuint,2>&eyes,int w,int h,const std::array<std::array<float,16>,2>&matrices,bool begin,bool flip,float alpha,Draw&&draw){
  failure=1;State state(g);for(unsigned i=0;i<7;++i)if(state.stencil[i]!=state.stencil[i+7]){failure=2;return false;}if(!Create(g)){failure=3;return false;}
  for(auto fbo:eyes){g->BindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo);GLint bits=0;g->GetFramebufferAttachmentParameteriv(GL_DRAW_FRAMEBUFFER,GL_STENCIL_ATTACHMENT,GL_FRAMEBUFFER_ATTACHMENT_STENCIL_SIZE,&bits);if(bits<8){failure=4;return false;}}
  for(unsigned e=0;e<2;++e){
   g->BindFramebuffer(GL_DRAW_FRAMEBUFFER,eyes[e]);g->Viewport(0,0,w,h);g->UseProgram(program);g->BindVertexArray(state.vao);g->Uniform1i(screen,0);g->Uniform4fv(transform,4,matrices[e].data());
   g->ColorMask(0,0,0,0);g->DepthMask(GL_FALSE);g->Enable(GL_DEPTH_TEST);g->DepthFunc(GL_LEQUAL);g->Enable(GL_CULL_FACE);g->CullFace(state.cull);g->FrontFace(flip?(state.front==GL_CW?GL_CCW:GL_CW):state.front);g->Enable(GL_STENCIL_TEST);g->StencilMask(255);
   if(begin){g->ClearStencil(0);g->Clear(GL_STENCIL_BUFFER_BIT);}
   g->StencilFunc(GL_ALWAYS,0,255);g->StencilOp(GL_KEEP,GL_KEEP,begin?GL_INCR_WRAP:GL_DECR_WRAP);draw();
   if(!begin){
    g->Disable(GL_DEPTH_TEST);g->Disable(GL_CULL_FACE);g->StencilFunc(GL_NOTEQUAL,0,255);g->StencilMask(0);g->StencilOp(GL_KEEP,GL_KEEP,GL_KEEP);g->ColorMask(1,1,1,1);g->Enable(GL_BLEND);g->BlendEquation(GL_FUNC_ADD);g->BlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ZERO,GL_ONE);
    g->BindVertexArray(quadVao);g->Uniform1i(screen,1);g->Uniform1f(opacity,alpha);g->DrawArrays(GL_TRIANGLE_STRIP,0,4);g->Disable(GL_BLEND);
   }
  }failure=0;return true;
 }
 void Destroy(Api*g){if(program)g->DeleteProgram(program);if(quadVao)g->DeleteVertexArrays(1,&quadVao);program=quadVao=0;}
};
}
