#include <QGuiApplication>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLExtraFunctions>
#include <QOpenGLShaderProgram>
#include "RMGXRViewportDepth.h"
#include "fixtures/road_partition.h"
#include <array>
#include <cassert>
#include <iostream>
QOpenGLExtraFunctions*g;
struct Api{void GetFloatv(GLenum n,GLfloat*p){g->glGetFloatv(n,p);}void DepthRange(float n,float f){g->glDepthRangef(n,f);}}api;
int main(int argc,char**argv){QGuiApplication app(argc,argv);QSurfaceFormat fmt;fmt.setVersion(3,3);fmt.setProfile(QSurfaceFormat::CoreProfile);QOffscreenSurface surface;surface.setFormat(fmt);surface.create();QOpenGLContext ctx;ctx.setFormat(fmt);assert(ctx.create()&&ctx.makeCurrent(&surface));g=ctx.extraFunctions();g->initializeOpenGLFunctions();
 QOpenGLShaderProgram p;assert(p.addShaderFromSourceCode(QOpenGLShader::Vertex,"#version 330 core\nlayout(location=0)in vec4 point;uniform vec2 zmap;uniform float shift;void main(){gl_Position=vec4(point.x+shift*point.w,point.y,zmap.x*point.z+zmap.y*point.w,point.w);}"));assert(p.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nout vec4 color;uniform vec3 rgb;void main(){color=vec4(rgb,1);gl_FragDepth=gl_FragCoord.z;}"));assert(p.link()&&p.bind());
 GLuint f,t,z,vao,vbo;g->glGenFramebuffers(1,&f);g->glBindFramebuffer(GL_FRAMEBUFFER,f);g->glGenTextures(1,&t);g->glBindTexture(GL_TEXTURE_2D,t);g->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,1024,768,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);g->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,t,0);g->glGenRenderbuffers(1,&z);g->glBindRenderbuffer(GL_RENDERBUFFER,z);g->glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,1024,768);g->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,z);assert(g->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);g->glGenVertexArrays(1,&vao);g->glBindVertexArray(vao);g->glGenBuffers(1,&vbo);g->glBindBuffer(GL_ARRAY_BUFFER,vbo);g->glEnableVertexAttribArray(0);g->glVertexAttribPointer(0,4,GL_FLOAT,0,16,nullptr);g->glViewport(0,0,1024,768);g->glEnable(GL_DEPTH_TEST);g->glDepthFunc(GL_LESS);g->glDepthMask(1);g->glDisable(GL_BLEND);
 std::array<float,16>eye{};eye[0]=1.6f;eye[5]=2.1333f;eye[10]=-1.0002f;eye[11]=-1;eye[14]=-.10002f;double as,bs,ae,be;assert(rmgxr::viewport_depth::Coefficients(road_partition::projection,as,bs));assert(rmgxr::viewport_depth::Coefficients(eye.data(),ae,be));
 const float k=be/bs,l=ae-k*as;
 auto draw=[&](const float(*v)[4],float r,float green,float b){p.setUniformValue("rgb",QVector3D(r,green,b));g->glBufferData(GL_ARRAY_BUFFER,48,v,GL_STREAM_DRAW);g->glDrawArrays(GL_TRIANGLES,0,3);};
 auto run=[&](bool source,bool fixed,float shift,float carDepth){g->glDepthRangef(0,1);g->glClearColor(0,0,0,1);g->glClearDepthf(1);g->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);p.setUniformValue("zmap",QVector2D(source?1:k,source?0:l));p.setUniformValue("shift",shift);
  for(unsigned bank=0;bank<2;++bank){if(source)g->glDepthRangef(road_partition::trans[bank]-road_partition::scales[bank],road_partition::trans[bank]+road_partition::scales[bank]);{rmgxr::viewport_depth::Scope<Api>range(&api,fixed,road_partition::scales[bank],road_partition::trans[bank],road_partition::projection,eye.data());draw(bank?road_partition::ground_vertices:road_partition::road_vertices,bank?1:0,bank?0:1,0);}if(!source){float range[2];g->glGetFloatv(GL_DEPTH_RANGE,range);assert(range[0]==0&&range[1]==1);}}
  if(carDepth>0){g->glDepthRangef(0,1);const float x=road_partition::xy[0],y=road_partition::xy[1];const float car[3][4]={{x-.04f,y-.04f,carDepth,1},{x+.04f,y-.04f,carDepth,1},{x,y+.05f,carDepth,1}};draw(car,0,0,1);}
  unsigned char pixel[4];g->glReadPixels(int((road_partition::xy[0]+shift+1)*512),int((road_partition::xy[1]+1)*384),1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);return std::array<unsigned char,3>{pixel[0],pixel[1],pixel[2]};};
 for(float shift:{-.02f,.02f}){const auto source=run(true,false,shift,0),old=run(false,false,shift,0),fixed=run(false,true,shift,0);assert(source[1]==255&&old[0]==255&&fixed==source);assert(run(false,true,shift,.3f)[2]==255);assert(run(false,true,shift,.99f)[1]==255);}
 float n,fv;assert(!rmgxr::viewport_depth::Range(.499023438f,.499023438f,road_partition::projection,eye.data(),n,fv));g->glDepthRangef(.2,.9);{rmgxr::viewport_depth::Scope<Api>restore(&api,true,road_partition::scales[0],road_partition::trans[0],road_partition::projection,eye.data());assert(restore.active);}float saved[2];g->glGetFloatv(GL_DEPTH_RANGE,saved);assert(std::abs(saved[0]-.2)<1e-6&&std::abs(saved[1]-.9)<1e-6);assert(g->glGetError()==GL_NO_ERROR);
 std::cout<<"Viewport depth GPU PASS: captured road440 vs terrain1112 original ordering recovered in both eyes; nearer vehicle occludes road, farther vehicle remains hidden; full range unchanged and depth state restored\n";
}
