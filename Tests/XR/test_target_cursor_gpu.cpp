#include <QGuiApplication>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLExtraFunctions>
#include <QOpenGLShaderProgram>
#include "RMGXRWorldAimSurface.h"
#include "RMGXRDirectProjectionShader.h"
#include "fixtures/target_cursor.h"
#include "fixtures/directional_cursor.h"
#include <memory>
#include <cassert>
#include <iostream>
#include <vector>
using namespace rmgxr;
int main(int argc,char**argv){QGuiApplication app(argc,argv);QSurfaceFormat fmt;fmt.setVersion(3,3);fmt.setProfile(QSurfaceFormat::CoreProfile);QOffscreenSurface s;s.setFormat(fmt);s.create();QOpenGLContext ctx;ctx.setFormat(fmt);assert(ctx.create()&&ctx.makeCurrent(&s));auto*g=ctx.extraFunctions();g->initializeOpenGLFunctions();_putenv_s("RMG_XR_DIRECT_EYES","1");
 QOpenGLShaderProgram shader;auto vertex=DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;out vec2 uv;void main(){const vec2 q[6]=vec2[6](vec2(0,0),vec2(1,0),vec2(1,1),vec2(0,0),vec2(1,1),vec2(0,1));uv=q[gl_VertexID];gl_Position=aPosition;}");assert(shader.addShaderFromSourceCode(QOpenGLShader::Vertex,vertex.c_str()));assert(shader.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nin vec2 uv;out vec4 c;uniform int aimKind;void main(){vec2 edge=min(uv,1.-uv);float a=aimKind==1?float(abs(abs(uv.x-.5)+abs(uv.y-.5)-.4)<.045):aimKind==2?float(abs(length(uv-.5)-.38)<.045):float(min(edge.x,edge.y)<.045||abs(uv.x-.5)<.025||abs(uv.y-.5)<.025);c=vec4(1,0,0,a*.501960814);}"));assert(shader.link()&&shader.bind());
 GLuint vao,vbo,fbo,tex;g->glGenVertexArrays(1,&vao);g->glBindVertexArray(vao);g->glGenBuffers(1,&vbo);g->glBindBuffer(GL_ARRAY_BUFFER,vbo);g->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,0,nullptr);g->glEnableVertexAttribArray(0);g->glGenFramebuffers(1,&fbo);g->glBindFramebuffer(GL_FRAMEBUFFER,fbo);g->glGenTextures(1,&tex);g->glBindTexture(GL_TEXTURE_2D,tex);g->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,512,384,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);g->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex,0);assert(g->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);g->glViewport(0,0,512,384);g->glDisable(GL_DEPTH_TEST);g->glDisable(GL_SCISSOR_TEST);g->glDisable(GL_CULL_FACE);g->glEnable(GL_BLEND);g->glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
 screen_attachment::WorldSurfaceBank bank;screen_attachment::View source;source.frame=14797;source.colour=894976;source.depth=4040704;source.viewport={145,105,.499023438f,160,120,.499023438f};
 struct V{float x,y,z,w;unsigned modify=0;};struct P{V*vertices;unsigned verticesCount;void*elements=nullptr;unsigned elementsCount=0,elementsType=0;};
 for(const auto&b:target_cursor_fixture::opaque){std::copy_n(b.p,16,source.projection.begin());V v[6]{};for(unsigned i=0;i<b.count;++i){v[i].x=b.clip[i][0];v[i].y=b.clip[i][1];v[i].z=b.clip[i][2];v[i].w=b.clip[i][3];}std::array<camera::Matrix,2>native;for(unsigned e=0;e<2;++e)std::copy_n(b.native[e],16,native[e].begin());bank.Observe(source,P{v,b.count},native);}
 camera::Matrix pixel{},hud{};pixel[0]=145;pixel[5]=-105;pixel[12]=160;pixel[13]=120;pixel[15]=1;hud[0]=290.f/320;hud[5]=210.f/240;hud[10]=hud[15]=1;
 auto render=[&](const camera::Matrix&m,bool enabled){g->glClearColor(0,0,0,0);g->glClear(GL_COLOR_BUFFER_BIT);g->glUniform1i(shader.uniformLocation("uRMGXRDirectProjectionEnabled"),enabled);g->glUniform1i(shader.uniformLocation("uRMGXRNativeCameraEnabled"),enabled);g->glUniform4fv(shader.uniformLocation("uRMGXRNativeClipFromGameClip"),4,m.data());g->glDrawArrays(GL_TRIANGLES,0,6);std::vector<unsigned char>image(512*384*4);g->glReadPixels(0,0,512,384,GL_RGBA,GL_UNSIGNED_BYTE,image.data());return image;};
 unsigned visible=0;for(const auto&clips:target_cursor_fixture::cursors){g->glBufferData(GL_ARRAY_BUFFER,sizeof(clips),clips,GL_STATIC_DRAW);auto before=render(hud,false);std::array<float,4>r{1e9f,1e9f,-1e9f,-1e9f};for(const auto&v:clips){float x=v[0]*145+160,y=-v[1]*105+120;r[0]=std::min(r[0],x);r[1]=std::min(r[1],y);r[2]=std::max(r[2],x);r[3]=std::max(r[3],y);}std::array<camera::Matrix,2>out;assert(bank.CursorSurface(source,r,out));
  for(unsigned e=0;e<2;++e){auto m=camera::Multiply(out[e],pixel);auto image=render(m,true);unsigned pixels=0;double sumX=0,sumY=0;for(unsigned i=0;i<512*384;++i)if(image[i*4]>10){++pixels;sumX+=i%512+.5;sumY+=i/512+.5;}if(!pixels)continue;
   const float x=(r[0]+r[2])*.5f,y=(r[1]+r[3])*.5f;const auto&b=out[e];const float w=b[3]*x+b[7]*y+b[15],nx=(b[0]*x+b[4]*y+b[12])/w,ny=(b[1]*x+b[5]*y+b[13])/w;assert(std::abs(sumX/pixels-(nx*.5+.5)*512)<2);assert(std::abs(sumY/pixels-(ny*.5+.5)*384)<2);assert(image!=render(hud,true));++visible;
  }
  assert(render(hud,false)==before);
 }

 unsigned aimed=0,rayCues=0;for(const auto&frame:directional_cursor_fixture::frames){auto surfaces=std::make_unique<screen_attachment::WorldSurfaceBank>();screen_attachment::View v;v.frame=21378;v.colour=frame.colour;v.depth=frame.depth;v.viewport=source.viewport;
  for(unsigned j=0;j<frame.count;++j){const auto&b=frame.batches[j];std::copy_n(b.p,16,v.projection.begin());V points[6]{};for(unsigned k=0;k<b.count;++k){points[k].x=b.clip[k][0];points[k].y=b.clip[k][1];points[k].z=b.clip[k][2];points[k].w=b.clip[k][3];}std::array<camera::Matrix,2>native;for(unsigned e=0;e<2;++e)std::copy_n(b.native[e],16,native[e].begin());surfaces->Observe(v,P{points,b.count},native);}
  for(unsigned j=0;j<frame.cursorCount;++j){const auto&cue=frame.cursors[j];shader.setUniformValue("aimKind",cue.central?2:1);g->glBufferData(GL_ARRAY_BUFFER,sizeof(cue.clip),cue.clip,GL_STATIC_DRAW);auto original=render(hud,false);std::array<float,4>r{1e9f,1e9f,-1e9f,-1e9f};for(const auto&q:cue.clip){const float x=q[0]*145+160,y=-q[1]*105+120;r[0]=std::min(r[0],x);r[1]=std::min(r[1],y);r[2]=std::max(r[2],x);r[3]=std::max(r[3],y);}std::array<camera::Matrix,2>out;const bool ray=!surfaces->CursorSurface(v,r,out);if(ray){assert(surfaces->CursorDirection(v,out));++rayCues;}
   for(unsigned e=0;e<2;++e){auto image=render(camera::Multiply(out[e],pixel),true);unsigned lit=0;for(unsigned k=0;k<image.size();k+=4)lit+=image[k]>10;assert(lit>0);assert(image!=render(hud,true));++aimed;
    if(ray){auto moved=std::make_unique<screen_attachment::WorldSurfaceBank>(*surfaces);for(unsigned b=0;b<moved->count;++b){camera::Matrix inverse;assert(camera::InverseCameraProjection(moved->banks[b].view.projection.data(),inverse,true));for(unsigned eye=0;eye<2;++eye)for(unsigned col=0;col<4;++col)moved->banks[b].clip[eye][col*4]+=.2f*inverse[col*4+3];}std::array<camera::Matrix,2>translated;assert(moved->CursorDirection(v,translated));assert(render(camera::Multiply(translated[e],pixel),true)==image);}
   }
   assert(render(hud,false)==original);
  }
 }
 assert(aimed==6&&rayCues>0);std::cout<<"Directional aim GPU PASS: actual blue diamond and2 central ring captures in both eyes, surface/infinity routing, infinity translation-invariant and original source unchanged\n";
 assert(visible==8);assert(g->glGetError()==GL_NO_ERROR);std::cout<<"Target cursor GPU PASS:4 captured target clips, sampled opaque surfaces and both live native eye matrices; all8 markers centred at picked geometry depth, old HUD location differs, source render unchanged\n";
}
