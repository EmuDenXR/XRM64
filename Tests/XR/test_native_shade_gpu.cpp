#include <QGuiApplication>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLExtraFunctions>
#include <QOpenGLShaderProgram>
#include <cassert>
#include <iostream>
#include <vector>
#include <cmath>
#include "RMGXRDirectProjectionShader.h"
int main(int argc,char**argv){QGuiApplication app(argc,argv);QSurfaceFormat fmt;fmt.setVersion(3,3);fmt.setProfile(QSurfaceFormat::CoreProfile);QOffscreenSurface surface;surface.setFormat(fmt);surface.create();QOpenGLContext context;context.setFormat(fmt);assert(context.create()&&context.makeCurrent(&surface));auto*g=context.extraFunctions();g->initializeOpenGLFunctions();_putenv_s("RMG_XR_DIRECT_EYES","1");
 // Exact preclip water surface and its shade alpha, capture9902/draw1040.
 const float pos[][4]={{-1220.89893f,-6459.39795f,-5077.09668f,-4953.0752f},{-3237.4021f,-5964.10303f,-4597.20117f,-4479.26709f},{6088.68262f,9457.97949f,10344.7773f,10273.1738f},{-1220.89893f,-6459.39795f,-5077.09668f,-4953.0752f},{6088.68262f,9457.97949f,10344.7773f,10273.1738f},{8105.18555f,8962.68457f,9864.88184f,9799.36621f}};
 const float alpha[]={.105882362f,.105882362f,.611764729f,.105882362f,.611764729f,.611764729f};
 const float eyes[][16]={{.00620724f,.00109445f,.00361979f,.00361907f,-.00028989f,.00428493f,-.000275938f,-.000275883f,.00133473f,.000235792f,.00294652f,.00129006f,-.00401417f,.00157638f,.00553391f,.00720994f},{.0044519f,.00109445f,.00361979f,.00361907f,-.00015608f,.00428493f,-.000275938f,-.000275883f,.00164471f,.000235792f,.00294652f,.00129006f,-.00845889f,.00157638f,.00553391f,.00720994f}};
 auto vs=rmgxr::DirectProjectionVertex("#version 330 core\n#define lowp\n#define highp\nlayout(location=0)in vec4 aPosition;layout(location=1)in float aShade;out vec4 vShadeColor;noperspective out vec4 vShadeColorNoperspective;void main(){vShadeColor=vec4(aShade);vShadeColorNoperspective=vShadeColor;gl_Position=aPosition;}");
 // Match production ordering: globals, writeDepth prototype, main, definition.
 const std::string original="#version 330 core\n#define lowp\n#define highp\nin vec4 vShadeColor;\nnoperspective in vec4 vShadeColorNoperspective;\nout vec4 color;\nfloat writeDepth();\nvoid main(){lowp vec4 shadeColor = vShadeColorNoperspective;color=vec4(shadeColor.a,vShadeColor.a,0,1);gl_FragDepth=writeDepth();}\nfloat writeDepth(){return gl_FragCoord.z;}\n";
 // Reproduce F's production compile failure, not just its interpolation bug.
 auto bad=rmgxr::DirectProjectionFragment(original,false,false);const auto shadeEnd=bad.find(';',bad.find("lowp vec4 shadeColor ="));bad.insert(shadeEnd+1,"if(uRMGXRNativeCameraEnabled != 0)shadeColor=clamp(vShadeColor,0.,1.);");GLuint broken=g->glCreateShader(GL_FRAGMENT_SHADER);const char*brokenSource=bad.c_str();g->glShaderSource(broken,1,&brokenSource,nullptr);g->glCompileShader(broken);GLint status=1;g->glGetShaderiv(broken,GL_COMPILE_STATUS,&status);assert(status==GL_FALSE);g->glDeleteShader(broken);
 auto repaired=rmgxr::DirectProjectionFragment(original);assert(repaired.find("uniform highp int uRMGXRNativeCameraEnabled;")<repaired.find("void main("));
 // The production fallback must also compile/link with the same native vertex
 // stage after a bad optional fragment, retaining its prior depth wrapper.
 QOpenGLShaderProgram fallback;auto baseline=rmgxr::DirectProjectionFragment(original,false,false);assert(fallback.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));assert(fallback.addShaderFromSourceCode(QOpenGLShader::Fragment,baseline.c_str()));assert(fallback.link());assert(baseline.find("shadeColor=clamp(vShadeColor")==std::string::npos);
 auto beforeMain=original;const std::string definition="float writeDepth(){return gl_FragCoord.z;}\n";beforeMain.erase(beforeMain.find(definition),definition.size());beforeMain.insert(beforeMain.find("void main("),definition);QOpenGLShaderProgram earlyDefinition;assert(earlyDefinition.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));auto early=rmgxr::DirectProjectionFragment(beforeMain);assert(earlyDefinition.addShaderFromSourceCode(QOpenGLShader::Fragment,early.c_str()));assert(earlyDefinition.link());
 auto fs=rmgxr::DirectProjectionFragment(original);QOpenGLShaderProgram shader,legacy;assert(shader.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));assert(shader.addShaderFromSourceCode(QOpenGLShader::Fragment,fs.c_str()));assert(shader.link()&&shader.bind());assert(legacy.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));assert(legacy.addShaderFromSourceCode(QOpenGLShader::Fragment,original.c_str()));assert(legacy.link());
 GLuint vao,buffers[2],fbo,tex;g->glGenVertexArrays(1,&vao);g->glBindVertexArray(vao);g->glGenBuffers(2,buffers);g->glBindBuffer(GL_ARRAY_BUFFER,buffers[0]);g->glBufferData(GL_ARRAY_BUFFER,sizeof(pos),pos,GL_STATIC_DRAW);g->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,0,nullptr);g->glEnableVertexAttribArray(0);g->glBindBuffer(GL_ARRAY_BUFFER,buffers[1]);g->glBufferData(GL_ARRAY_BUFFER,sizeof(alpha),alpha,GL_STATIC_DRAW);g->glVertexAttribPointer(1,1,GL_FLOAT,GL_FALSE,0,nullptr);g->glEnableVertexAttribArray(1);
 g->glGenFramebuffers(1,&fbo);g->glGenTextures(1,&tex);g->glBindTexture(GL_TEXTURE_2D,tex);g->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,128,128,0,GL_RGBA,GL_FLOAT,nullptr);g->glBindFramebuffer(GL_FRAMEBUFFER,fbo);g->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex,0);assert(g->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);g->glViewport(0,0,128,128);g->glDisable(GL_DEPTH_TEST);g->glDisable(GL_BLEND);g->glDisable(GL_CULL_FACE);
 float oldMax=0,maxDiff=0;unsigned covered=0,orange=0;std::vector<float> pixels(128*128*4),old(pixels.size());
 auto render=[&](QOpenGLShaderProgram&s,const float*m,int native,std::vector<float>&out){assert(s.bind());s.setUniformValue("uRMGXRDirectProjectionEnabled",native?1:0);s.setUniformValue("uRMGXRNativeCameraEnabled",native);g->glUniform4fv(s.uniformLocation("uRMGXRNativeClipFromGameClip"),4,m);float pair[32];std::copy_n(m,16,pair);std::copy_n(m,16,pair+16);const auto location=s.uniformLocation("uRMGXRNativeClipPair");if(location>=0)g->glUniform4fv(location,8,pair);g->glClearColor(0,0,0,0);g->glClear(GL_COLOR_BUFFER_BIT);g->glDrawArrays(GL_TRIANGLES,0,6);g->glReadPixels(0,0,128,128,GL_RGBA,GL_FLOAT,out.data());};
 for(const auto&eye:eyes)for(float turn:{-.12f,0.f,.12f}){float m[16];std::copy_n(eye,16,m);for(unsigned c=0;c<4;++c){m[c*4]=std::cos(turn)*eye[c*4]+std::sin(turn)*eye[c*4+3];m[c*4+3]=std::cos(turn)*eye[c*4+3]-std::sin(turn)*eye[c*4];m[c*4+2]+=.99f*(m[c*4+3]-eye[c*4+3]);}
  render(legacy,m,1,old);for(unsigned i=0;i<old.size();i+=4)if(old[i+3]>.5){oldMax=std::max(oldMax,old[i]);const float red=.10588236f+(.31764707f-.10588236f)*old[i],blue=.5529412f+(.305882365f-.5529412f)*old[i];orange+=red>.8f&&blue<.1f;}
  for(int native:{1,4,5}){render(shader,m,native,pixels);for(unsigned i=0;i<pixels.size();i+=4)if(pixels[i+3]>.5){assert(pixels[i]>=0&&pixels[i]<=1);maxDiff=std::max(maxDiff,std::abs(pixels[i]-pixels[i+1]));++covered;}}
 }
 assert(oldMax>2&&covered>100&&maxDiff<.00001f&&orange>100);
 // Desktop keeps the original affine result, including perspective W.
 float panel[6][4]={{-.6f,-.6f,0,1},{1.2f,-1.2f,0,2},{1.8f,1.8f,0,3},{-.6f,-.6f,0,1},{1.8f,1.8f,0,3},{-1.2f,1.2f,0,2}};g->glBindBuffer(GL_ARRAY_BUFFER,buffers[0]);g->glBufferData(GL_ARRAY_BUFFER,sizeof(panel),panel,GL_STATIC_DRAW);render(legacy,eyes[0],0,old);render(shader,eyes[0],0,pixels);assert(old==pixels);float affineDifference=0;for(unsigned i=0;i<old.size();i+=4)if(old[i+3]>.5)affineDifference=std::max(affineDifference,std::abs(old[i]-old[i+1]));assert(affineDifference>.01f);
 // A preview tint must preserve the draw's coverage and output alpha.
 QOpenGLShaderProgram hunter;
 const auto tinted=rmgxr::HunterTintFragment(rmgxr::DirectProjectionFragment(
     "#version 330 core\nout vec4 fragColor;\nvoid main(){fragColor=vec4(.2,.4,.6,.5);}\n"));
 assert(hunter.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));
 assert(hunter.addShaderFromSourceCode(QOpenGLShader::Fragment,tinted.c_str()));
 assert(hunter.link()&&hunter.bind());
 render(hunter,eyes[0],0,old);
 hunter.setUniformValue("uRMGXRHunterTint",QVector4D(1.f,0.f,0.f,.5f));
 render(hunter,eyes[0],0,pixels);
 unsigned tintedSamples=0;
 for(unsigned i=0;i<pixels.size();i+=4){
  assert(old[i+3]==pixels[i+3]);
  if(pixels[i+3]==0)continue;
  assert(std::abs(pixels[i]-.6f)<1e-5f&&std::abs(pixels[i+1]-.2f)<1e-5f&&std::abs(pixels[i+2]-.3f)<1e-5f);
  ++tintedSamples;
 }
 assert(tintedSamples>100);
 hunter.setUniformValue("uRMGXRHunterTint",QVector4D());
 render(hunter,eyes[0],0,pixels);
 assert(old==pixels);
 std::cout<<"Hunter tint GPU PASS: chosen color, unchanged coverage/alpha, exact original pixels on reset\n";
 std::cout<<"Native shade GPU PASS: F production-order compile failure reproduced; corrected declaration compiles/links; old water affine max="<<oldMax<<"; "<<covered<<" native samples bounded in both eyes/3 turns/native1/4/5; desktop byte-identical and still affine\n";assert(g->glGetError()==GL_NO_ERROR);
}
