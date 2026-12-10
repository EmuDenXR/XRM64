#pragma once
#include "RMGXRNativeCameraMath.h"
namespace rmgxr::orthographic_scene {
// Source-frame/target scoped: a tilted rigid depth camera proves a genuine
// orthographic world. Translation-only sprite/UI matrices cannot seed it.
struct Camera {
 bool valid=false,observed=false;unsigned color=0;camera::Matrix projection{},inverse{},pose{};
 struct Ground {float a=0,b=0,c=0,x0=0,y0=0,x1=0,y1=0;};
 std::array<Ground,48>grounds{};unsigned groundCount=0;bool shadow=false;
 std::array<Ground,48>walls{};unsigned wallCount=0;bool decal=false;
 camera::Matrix shadowDepth{};
 void Reset(){*this={};}
 bool Matches(const float*p,unsigned target)const{if(!valid||color!=target||!p)return false;for(unsigned k=0;k<16;++k)if(!std::isfinite(p[k])||std::abs(p[k]-projection[k])>1e-7f*std::max(1.f,std::abs(projection[k])))return false;return true;}
 bool Seed(const float*p,const float*model,unsigned target){
  if(!p||!model||!target)return false;for(unsigned k=0;k<16;++k)if(!std::isfinite(p[k])||!std::isfinite(model[k]))return false;
  for(unsigned k:{1U,2U,3U,4U,6U,7U,8U,9U,11U})if(std::abs(p[k])>1e-7f)return false;
  if(p[0]<=1e-6f||p[5]<=1e-6f||p[10]>=-1e-6f||std::abs(p[15]-1)>.01f||std::abs(model[15]-1)>.001f)return false;
  for(unsigned c=0;c<3;++c){if(std::abs(model[c*4+3])>.001f)return false;for(unsigned d=0;d<=c;++d){float dot=0;for(unsigned r=0;r<3;++r)dot+=model[c*4+r]*model[d*4+r];if(std::abs(dot-(c==d?1.f:0.f))>.005f)return false;}}
  if(std::max({std::abs(model[2]),std::abs(model[6]),std::abs(model[8]),std::abs(model[9])})<.05f)return false;
  const float width=2*p[15]/p[0],height=2*p[15]/p[5],span=-2*p[15]/p[10],extent=std::max(width,height);
  if(!std::isfinite(span)||span<extent*.25f||span>extent*64||extent>1000000)return false;
  // Put the virtual eye beyond the original near face, preserving source
  // geometry units and depth ordering without clipping half the ortho volume.
  const float nearZ=(-p[15]-p[14])/p[10],eyeZ=nearZ+extent*.5f;
  camera::Matrix inv{};inv[0]=1/p[0];inv[5]=1/p[5];inv[10]=1/p[10];inv[15]=1/p[15];inv[12]=-p[12]/(p[0]*p[15]);inv[13]=-p[13]/(p[5]*p[15]);inv[14]=-p[14]/(p[10]*p[15]);
  camera::Matrix shift{};shift[0]=shift[5]=shift[10]=shift[15]=1;shift[14]=-eyeZ;
  inverse=camera::Multiply(shift,inv);std::copy_n(p,16,projection.begin());camera::Matrix modelMatrix;std::copy_n(model,16,modelMatrix.begin());pose=camera::Multiply(shift,modelMatrix);color=target;valid=true;observed=false;groundCount=wallCount=0;shadow=decal=false;return true;
 }
 template<class Params>void ObserveGround(const Params&v){
  // Store bounded plane equations, never geometry, from this source frame.
  const unsigned n=v.elements?v.elementsCount:v.verticesCount;
  if(!valid||!v.vertices||n<3||n>4096||n%3||(v.elements&&unsigned(v.elementsType)!=0x1401U&&unsigned(v.elementsType)!=0x1403U))return;
  for(unsigned i=0;i<n;i+=3){float q[3][3];bool ok=true;
   for(unsigned j=0;j<3;++j){const unsigned k=!v.elements?i+j:unsigned(v.elementsType)==0x1401U?static_cast<const unsigned char*>(v.elements)[i+j]:static_cast<const unsigned short*>(v.elements)[i+j];if(k>=v.verticesCount){ok=false;break;}const auto&p=v.vertices[k];if(p.modify||!std::isfinite(p.w)||std::abs(p.w-projection[15])>1e-5f){ok=false;break;}q[j][0]=p.x/p.w;q[j][1]=p.y/p.w;q[j][2]=p.z/p.w;for(float f:q[j])ok&=std::isfinite(f);}
   if(!ok)continue;
   const float dx=q[1][0]-q[0][0],dy=q[1][1]-q[0][1],dz=q[1][2]-q[0][2],ex=q[2][0]-q[0][0],ey=q[2][1]-q[0][1],ez=q[2][2]-q[0][2],det=dx*ey-dy*ex;
   if(std::abs(det)<1e-8f)continue;
   Ground g;g.a=(dz*ey-dy*ez)/det;g.b=(dx*ez-dz*ex)/det;g.c=q[0][2]-g.a*q[0][0]-g.b*q[0][1];
   const float nx=-g.a*projection[0],ny=-g.b*projection[5],nz=projection[10],length=std::sqrt(nx*nx+ny*ny+nz*nz);
   if(!std::isfinite(length)||length<1e-8f)continue;
   const float vertical=std::abs(nx*pose[4]+ny*pose[5]+nz*pose[6])/length;
   if(vertical<.995f&&vertical>.005f)continue;
   auto&planes=vertical>=.995f?grounds:walls;auto&count=vertical>=.995f?groundCount:wallCount;
   g.x0=g.x1=q[0][0];g.y0=g.y1=q[0][1];for(unsigned j=1;j<3;++j){g.x0=std::min(g.x0,q[j][0]);g.x1=std::max(g.x1,q[j][0]);g.y0=std::min(g.y0,q[j][1]);g.y1=std::max(g.y1,q[j][1]);}
   unsigned k=0;for(;k<count;++k)if(std::abs(g.a-planes[k].a)<1e-5f&&std::abs(g.b-planes[k].b)<1e-5f&&std::abs(g.c-planes[k].c)<1e-5f)break;
   if(k<count){auto&b=planes[k];b.x0=std::min(b.x0,g.x0);b.y0=std::min(b.y0,g.y0);b.x1=std::max(b.x1,g.x1);b.y1=std::max(b.y1,g.y1);}else if(count<planes.size())planes[count++]=g;
  }
 }
 template<class Params>bool ProjectShadow(const Params&v,const float*model,bool opaque=false){
  shadow=decal=false;if(!valid||!model||!v.vertices)return false;
  for(unsigned k=0;k<12;++k)if(!std::isfinite(model[k])||std::abs(model[k]-(k%5==0?1.f:0.f))>1e-5f)return false;
  const unsigned n=v.elements?v.elementsCount:v.verticesCount;if(n!=6||(v.elements&&unsigned(v.elementsType)!=0x1401U&&unsigned(v.elementsType)!=0x1403U))return false;
  float x0=1e9f,y0=1e9f,x1=-1e9f,y1=-1e9f,z=0,alpha=0,xs[6],ys[6];
  for(unsigned i=0;i<n;++i){const unsigned k=!v.elements?i:unsigned(v.elementsType)==0x1401U?static_cast<const unsigned char*>(v.elements)[i]:static_cast<const unsigned short*>(v.elements)[i];if(k>=v.verticesCount)return false;const auto&p=v.vertices[k];if(p.modify||!std::isfinite(p.w)||std::abs(p.w-projection[15])>1e-5f||!std::isfinite(p.a)||p.a<=0||(opaque?std::abs(p.a-1)>1e-5f:p.a>=.9f)||(i&&std::abs(p.a-alpha)>1e-5f))return false;alpha=p.a;float x=p.x/p.w,y=p.y/p.w,d=p.z/p.w;if(!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(d)||(i&&std::abs(d-z)>1e-5f))return false;xs[i]=x;ys[i]=y;z=d;x0=std::min(x0,x);y0=std::min(y0,y);x1=std::max(x1,x);y1=std::max(y1,y);}
  if(x1-x0<=0||y1-y0<=0||x1-x0>.5f||y1-y0>.5f)return false;
  unsigned corners[2]{};for(unsigned i=0;i<6;++i){if((std::abs(xs[i]-x0)>1e-5f&&std::abs(xs[i]-x1)>1e-5f)||(std::abs(ys[i]-y0)>1e-5f&&std::abs(ys[i]-y1)>1e-5f))return false;corners[i/3]|=1U<<((std::abs(xs[i]-x1)<1e-5f?1:0)+(std::abs(ys[i]-y1)<1e-5f?2:0));}const unsigned diagonal=corners[0]&corners[1];if((corners[0]|corners[1])!=15||(diagonal!=6&&diagonal!=9))return false;
  // A square source tile may be a surface decoration when current geometry
  // supports it. Tall actor billboards and reserved near UI remain native.
  if(opaque&&(z<-.9f||std::abs((x1-x0)/projection[0]-(y1-y0)/projection[5])>std::max((x1-x0)/projection[0],(y1-y0)/projection[5])*.01f))return false;
  const Ground*best=nullptr;float distance=.1f;
  const float cx=(x0+x1)*.5f,cy=(y0+y1)*.5f;
  auto choose=[&](const auto&planes,unsigned count){for(unsigned k=0;k<count;++k){const auto&g=planes[k];if(opaque?(cx<g.x0-1e-5f||cy<g.y0-1e-5f||cx>g.x1+1e-5f||cy>g.y1+1e-5f):(x0<g.x0||y0<g.y0||x1>g.x1||y1>g.y1))continue;float d=g.a*cx+g.b*cy+g.c-z;if(d<-.005f||d>distance)continue;bool bounded=true;if(opaque)for(unsigned i=0;i<6;++i){const float delta=g.a*xs[i]+g.b*ys[i]+g.c-z;bounded&=delta>=-.025f&&delta<=.25f;}if(!bounded)continue;distance=d;best=&g;}};
  choose(grounds,groundCount);
  if(!best)return false;
  shadowDepth={};shadowDepth[0]=shadowDepth[5]=shadowDepth[15]=1;shadowDepth[2]=best->a;shadowDepth[6]=best->b;shadowDepth[14]=best->c;shadow=!opaque;decal=opaque;return true;
 }
 template<class Params>bool ProjectParallelOverlay(const Params&v){
  shadow=decal=false;if(!valid||!v.vertices)return false;
  const unsigned n=v.elements?v.elementsCount:v.verticesCount;if(n!=6||(v.elements&&unsigned(v.elementsType)!=0x1401U&&unsigned(v.elementsType)!=0x1403U))return false;
  float q[6][3],cx=0,cy=0;
  for(unsigned i=0;i<6;++i){const unsigned k=!v.elements?i:unsigned(v.elementsType)==0x1401U?static_cast<const unsigned char*>(v.elements)[i]:static_cast<const unsigned short*>(v.elements)[i];if(k>=v.verticesCount)return false;const auto&p=v.vertices[k];if(p.modify||!std::isfinite(p.w)||std::abs(p.w-projection[15])>1e-5f||!std::isfinite(p.a)||std::abs(p.a-1)>1e-5f)return false;q[i][0]=p.x/p.w;q[i][1]=p.y/p.w;q[i][2]=p.z/p.w;for(float x:q[i])if(!std::isfinite(x))return false;if(q[i][2]<-.9f)return false;cx+=q[i][0]/6;cy+=q[i][1]/6;}
  const float dx=q[1][0]-q[0][0],dy=q[1][1]-q[0][1],dz=q[1][2]-q[0][2],ex=q[2][0]-q[0][0],ey=q[2][1]-q[0][1],ez=q[2][2]-q[0][2],det=dx*ey-dy*ex;if(std::abs(det)<1e-8f||std::abs(det)>.25f)return false;
  const float a=(dz*ey-dy*ez)/det,b=(dx*ez-dz*ex)/det,c=q[0][2]-a*q[0][0]-b*q[0][1];
  for(auto&p:q)if(std::abs(a*p[0]+b*p[1]+c-p[2])>1e-5f)return false;
  const Ground*best=nullptr;float gap=.125f;
  auto choose=[&](const auto&planes,unsigned count){for(unsigned k=0;k<count;++k){const auto&g=planes[k];if(std::abs(a-g.a)>1e-4f||std::abs(b-g.b)>1e-4f||cx<g.x0||cx>g.x1||cy<g.y0||cy>g.y1)continue;const float d=g.c-c;if(d<.00001f||d>gap)continue;gap=d;best=&g;}};
  choose(grounds,groundCount);choose(walls,wallCount);if(!best)return false;
  shadowDepth={};shadowDepth[0]=shadowDepth[5]=shadowDepth[15]=1;shadowDepth[2]=best->a;shadowDepth[6]=best->b;shadowDepth[14]=best->c;decal=true;return true;
 }
 template<class Params>bool NearPanel(const Params&v,const float*model)const{
  // Reserved near screen plane under the same camera: dialogue panels use
  // source Z writes too. Tilted terrain and ordinary actor/shadow Z stay world.
  if(!valid||!model||!v.vertices)return false;for(unsigned k=0;k<12;++k)if(!std::isfinite(model[k])||std::abs(model[k]-(k%5==0?1.f:0.f))>1e-5f)return false;
  const unsigned n=v.elements?v.elementsCount:v.verticesCount;if(n<3||n>4096||n%3||(v.elements&&unsigned(v.elementsType)!=0x1401U&&unsigned(v.elementsType)!=0x1403U))return false;
  float depth=0;
  for(unsigned i=0;i<n;++i){const unsigned j=!v.elements?i:unsigned(v.elementsType)==0x1401U?static_cast<const unsigned char*>(v.elements)[i]:static_cast<const unsigned short*>(v.elements)[i];if(j>=v.verticesCount)return false;const auto&q=v.vertices[j];if(q.modify||!std::isfinite(q.w)||q.w<=0||std::abs(q.w-projection[15])>.00001f||!std::isfinite(q.z)||!std::isfinite(q.x)||!std::isfinite(q.y))return false;const float z=q.z/q.w;if(z< -1.001f||z>-.9f||std::abs(q.x/q.w)>1.1f||std::abs(q.y/q.w)>1.1f)return false;if(i&&std::abs(z-depth)>.00002f)return false;depth=z;}return true;
 }
};
}
