#include <QGuiApplication>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLExtraFunctions>
#include <QOpenGLShaderProgram>
#include <cassert>
#include <iostream>
#include <vector>
#include "RMGXREnvironmentMesh.h"
#include "RMGXRWorldLensScale.h"
#include "RMGXRCoordinateBanks.h"
#include "RMGXREncodedUnitBanks.h"
#include "RMGXRDirectProjectionShader.h"
using Matrix=rmgxr::camera::Matrix;
int main(int argc,char**argv){
 QGuiApplication app(argc,argv);QSurfaceFormat fmt;fmt.setVersion(3,3);fmt.setProfile(QSurfaceFormat::CoreProfile);QOffscreenSurface s;s.setFormat(fmt);s.create();QOpenGLContext ctx;ctx.setFormat(fmt);assert(ctx.create()&&ctx.makeCurrent(&s));auto*g=ctx.extraFunctions();g->initializeOpenGLFunctions();_putenv_s("RMG_XR_DIRECT_EYES","1");
 QOpenGLShaderProgram p;const auto vertex=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;void main(){gl_Position=aPosition;}");assert(p.addShaderFromSourceCode(QOpenGLShader::Vertex,vertex.c_str()));assert(p.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nout vec4 c;void main(){c=vec4(.8,.8,.8,.5);}"));assert(p.link()&&p.bind());
 Matrix projection{};projection[0]=projection[5]=1;projection[10]=-1.002f;projection[11]=-1;projection[14]=-.2f;Matrix inverse;assert(rmgxr::camera::InversePerspective(projection.data(),inverse));
 float vertices[24];const float xy[6][2]={{-1.5,-1.5},{1.5,-1.5},{-1.5,1.5},{-1.5,1.5},{1.5,-1.5},{1.5,1.5}};
 for(unsigned i=0;i<6;++i){const float v[4]={xy[i][0],xy[i][1],-2,1};for(unsigned r=0;r<4;++r){vertices[i*4+r]=0;for(unsigned c=0;c<4;++c)vertices[i*4+r]+=projection[c*4+r]*v[c];}}
 GLuint vao,vbo,fbo,color,depth;g->glGenVertexArrays(1,&vao);g->glBindVertexArray(vao);g->glGenBuffers(1,&vbo);g->glBindBuffer(GL_ARRAY_BUFFER,vbo);g->glBufferData(GL_ARRAY_BUFFER,sizeof(vertices),vertices,GL_STATIC_DRAW);g->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,0,nullptr);g->glEnableVertexAttribArray(0);
 g->glGenFramebuffers(1,&fbo);g->glBindFramebuffer(GL_FRAMEBUFFER,fbo);g->glGenTextures(1,&color);g->glBindTexture(GL_TEXTURE_2D,color);g->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,129,97,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);g->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,color,0);g->glGenRenderbuffers(1,&depth);g->glBindRenderbuffer(GL_RENDERBUFFER,depth);g->glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,129,97);g->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth);assert(g->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);

 Matrix lens{};lens[0]=2.5f;lens[5]=3.1f;lens[10]=-1.006f;lens[11]=-1;lens[14]=-100;
 Matrix unit;assert(rmgxr::camera::InversePerspective(lens.data(),unit));auto local=lens;
 for(unsigned c=0;c<3;++c)for(unsigned r=0;r<4;++r)local[c*4+r]*=.0625f;
 Matrix wrong,correct;assert(rmgxr::camera::InversePerspective(local.data(),wrong));assert(rmgxr::camera::WorldLensScale(wrong,unit,correct));
 float actor[24]{};for(unsigned i=0;i<6;++i){float v[4]={xy[i][0]*40,xy[i][1]*40,-600,1};for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)actor[i*4+r]+=lens[c*4+r]*v[c];}
 g->glBufferSubData(GL_ARRAY_BUFFER,0,sizeof(actor),actor);
 Matrix eye{};eye[0]=eye[5]=1;eye[10]=-1.0001f;eye[11]=-1;eye[14]=-2.0001f;
 float terrainDepth=((eye[10]*-1000+eye[14])/1000+1)*.5f;
 auto draw=[&](const Matrix&inv,bool native){
  g->glViewport(0,0,129,97);g->glDisable(GL_SCISSOR_TEST);g->glDisable(GL_CULL_FACE);g->glDisable(GL_BLEND);
  g->glDepthMask(GL_TRUE);g->glClearDepthf(terrainDepth);g->glClearColor(0,0,0,1);g->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
  g->glEnable(GL_DEPTH_TEST);g->glDepthFunc(GL_LESS);g->glDepthMask(GL_FALSE);auto transform=rmgxr::camera::Multiply(eye,inv);
  g->glUniform1i(g->glGetUniformLocation(p.programId(),"uRMGXRDirectProjectionEnabled"),native);g->glUniform1i(g->glGetUniformLocation(p.programId(),"uRMGXRNativeCameraEnabled"),native);
  g->glUniform4fv(g->glGetUniformLocation(p.programId(),"uRMGXRNativeClipFromGameClip"),4,transform.data());g->glDrawArrays(GL_TRIANGLES,0,6);
  std::vector<unsigned char> image(129*97*4);g->glReadPixels(0,0,129,97,GL_RGBA,GL_UNSIGNED_BYTE,image.data());return image;
 };
 const unsigned centre=(48*129+64)*4;auto missing=draw(wrong,true),visible=draw(correct,true);
 assert(missing[centre]==0&&visible[centre]>190);assert(draw(wrong,false)==draw(correct,false));assert(g->glGetError()==GL_NO_ERROR);
 // Independent coordinate banks keep the same angular lens but submit model
 // coordinates sixteen times larger. Normalize recovered XYZ, retaining W.
 for(unsigned i=0;i<6;++i){float v[4]={xy[i][0]*640,xy[i][1]*640,-9600,1};for(unsigned r=0;r<4;++r){actor[i*4+r]=0;for(unsigned c=0;c<4;++c)actor[i*4+r]+=lens[c*4+r]*v[c];}}
 g->glBufferSubData(GL_ARRAY_BUFFER,0,sizeof(actor),actor);auto bankCorrect=unit;rmgxr::coordinate_banks::ScaleView(bankCorrect,1.f/16);
 assert(draw(unit,true)[centre]==0&&draw(bankCorrect,true)[centre]>190);assert(draw(unit,false)==draw(bankCorrect,false));assert(g->glGetError()==GL_NO_ERROR);

 // Actual separately scaled projection banks and first six bike clip vertices.
 {
 Matrix base={-0.433664173f,0.396675617f,0.968423426f,0.964523315f,-1.91393769f,-0.089882955f,-0.219435364f,-0.218551636f,0.0f,2.71715665f,-0.148639381f,-0.148040771f,0.0f,0.0f,99.0939865f,118.654678f},bike={-0.433664173f,0.396675617f,0.97042501f,0.964523315f,-1.91393769f,-0.089882955f,-0.219888911f,-0.218551636f,0.0f,2.71715665f,-0.148946598f,-0.148040771f,2.99450476e-05f,-4.192302e-05f,993.194885f,1186.54688f};
 float captured[]={60.8242912f,-422.608276f,324.650635f,522.06842f,-60.8211937f,-419.181702f,324.40506f,521.824341f,-60.8328552f,-306.740356f,536.762756f,732.890564f,-60.8328552f,-306.740356f,536.762756f,732.890564f,60.8126297f,-310.166931f,537.008301f,733.134644f,60.8242912f,-422.608276f,324.650635f,522.06842f};
 g->glBufferSubData(GL_ARRAY_BUFFER,0,sizeof(captured),captured);
 Matrix nativeInverse;assert(rmgxr::camera::InverseCameraProjection(bike.data(),nativeInverse,true));auto normalized=nativeInverse;
 rmgxr::encoded_units::History bank;assert(!bank.Normalize(123,1,base.data(),normalized));assert(bank.Normalize(123,1,bike.data(),normalized));
 terrainDepth=((eye[10]*-100+eye[14])/100+1)*.5f;
 auto hidden=draw(nativeInverse,true),restored=draw(normalized,true);unsigned hiddenPixels=0,restoredPixels=0;
 for(unsigned i=0;i<129*97;++i){hiddenPixels+=hidden[i*4]>0;restoredPixels+=restored[i*4]>0;}
 assert(hiddenPixels==0&&restoredPixels>0);assert(draw(nativeInverse,false)==draw(normalized,false));
 std::cout<<"Encoded unit GPU PASS: actual bike clip/projection bank restored before terrain, original source pixel-identical\n";
 }

 // Actual captured road triangle that wins depth over the captured bike face.
 {
 Matrix world={-1.63847327f,-0.247471586f,-0.544361889f,-0.542953491f,1.0800879f,-0.37542063f,-0.825790703f,-0.823654175f,0.0f,2.71040702f,-0.164075017f,-0.163650513f,412.635681f,-1154.77356f,-304.938782f,-296.160156f},base={-1.63847327f,-0.247471586f,-0.544361889f,-0.542953491f,1.0800879f,-0.37542063f,-0.825790703f,-0.823654175f,0.0f,2.71040702f,-0.164075017f,-0.163650513f,0.0f,0.0f,98.9349823f,118.653198f},bikeP={-1.63847327f,-0.247471586f,-0.546275675f,-0.542953491f,1.0800879f,-0.37542063f,-0.828693926f,-0.823654175f,0.0f,2.71040702f,-0.164651856f,-0.163650513f,0.0f,0.0f,993.180115f,1186.53223f},liveEye={0.0090862f,6.22479e-05f,0.000254712f,0.000254661f,0.000370107f,0.00856375f,0.00174963f,0.00174928f,-0.00216306f,-0.000439163f,-0.00984449f,-0.00984252f,0.0150972f,-0.0295698f,-0.120646f,-0.020632f},roadClip={0.00463005f,3.17196e-05f,0.000129793f,0.000129767f,0.000134709f,0.00311698f,0.00063682f,0.000636693f,-0.0018847f,0.00369143f,0.0150612f,0.00257565f,0.00405268f,-0.00326191f,-0.00525571f,0.00726024f};
 float roadVertices[]={123.96286f,-7.55432129f,40.7411194f,48.6253967f,-79.6194763f,-25.6027832f,-14.2756958f,-6.24905396f,-81.2294312f,-10.0202637f,41.4416199f,49.3240356f};float bikeVertices[]={60.8629456f,-396.817505f,319.120514f,516.57196f,-60.8031311f,-398.304779f,319.17514f,516.626282f,-60.812706f,-338.16922f,534.364563f,730.506958f};
 Matrix inv;assert(rmgxr::camera::InverseCameraProjection(bikeP.data(),inv,true));auto previous=inv;rmgxr::coordinate_banks::ScaleView(previous,.1f);auto restored=inv;
 rmgxr::encoded_units::History history;assert(!history.Normalize(9,1,world.data(),restored));assert(!history.Normalize(9,1,base.data(),restored));assert(history.Normalize(9,1,bikeP.data(),restored));
 auto oldClip=rmgxr::camera::Multiply(liveEye,previous),newClip=rmgxr::camera::Multiply(liveEye,restored);
 QOpenGLShaderProgram actual;assert(actual.addShaderFromSourceCode(QOpenGLShader::Vertex,vertex.c_str()));assert(actual.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nuniform vec4 paint;out vec4 color;void main(){color=paint;}"));assert(actual.link()&&actual.bind());
 auto render=[&](const Matrix&bikeClip,bool native){
  g->glBindFramebuffer(GL_FRAMEBUFFER,fbo);g->glBindVertexArray(vao);g->glBindBuffer(GL_ARRAY_BUFFER,vbo);g->glViewport(0,0,129,97);g->glDisable(GL_SCISSOR_TEST);g->glDisable(GL_BLEND);g->glDisable(GL_CULL_FACE);g->glDepthRangef(0,1);g->glDepthMask(GL_TRUE);g->glEnable(GL_DEPTH_TEST);g->glDepthFunc(GL_LESS);g->glClearColor(0,0,0,1);g->glClearDepthf(1);g->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
  actual.bind();g->glUniform1i(actual.uniformLocation("uRMGXRDirectProjectionEnabled"),native);g->glUniform1i(actual.uniformLocation("uRMGXRNativeCameraEnabled"),native);
  actual.setUniformValue("paint",QVector4D(1,0,0,1));g->glUniform4fv(actual.uniformLocation("uRMGXRNativeClipFromGameClip"),4,roadClip.data());g->glBufferSubData(GL_ARRAY_BUFFER,0,sizeof(roadVertices),roadVertices);g->glDrawArrays(GL_TRIANGLES,0,3);
  actual.setUniformValue("paint",QVector4D(0,1,0,1));g->glUniform4fv(actual.uniformLocation("uRMGXRNativeClipFromGameClip"),4,bikeClip.data());g->glBufferSubData(GL_ARRAY_BUFFER,0,sizeof(bikeVertices),bikeVertices);g->glDrawArrays(GL_TRIANGLES,0,3);
  std::vector<unsigned char>pixels(129*97*4);g->glReadPixels(0,0,129,97,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());return pixels;
 };
 auto centroid=[&](const Matrix&m){float x=0,y=0;for(unsigned i=0;i<3;++i){float q[4]{};for(unsigned row=0;row<4;++row)for(unsigned c=0;c<4;++c)q[row]+=m[c*4+row]*bikeVertices[i*4+c];x+=q[0]/q[3]/3;y+=q[1]/q[3]/3;}return (unsigned((y+1)*.5f*97)*129+unsigned((x+1)*.5f*129))*4;};
 const auto oldPixels=render(oldClip,true),newPixels=render(newClip,true);const auto oldAt=centroid(oldClip),newAt=centroid(newClip);
 assert(oldAt<oldPixels.size()&&newAt<newPixels.size());assert(oldPixels[oldAt]==255&&oldPixels[oldAt+1]==0);assert(newPixels[newAt]==0&&newPixels[newAt+1]==255);
 assert(render(oldClip,false)==render(newClip,false));
 std::cout<<"Three-bank captured road GPU PASS: exact occluding road+actual bike and live headset matrix reproduce buried bike; common world-unit anchoring restores bike before road; flat pixels unchanged\n";
 }
 std::cout<<"Coordinate-bank GPU PASS: normalized model units restore actor/terrain ordering; desktop source unchanged\n";
 std::cout<<"World scale GPU PASS: reproduced actor hidden behind terrain with local-unit inverse; corrected actor visible before terrain; original desktop unchanged\n";
}
