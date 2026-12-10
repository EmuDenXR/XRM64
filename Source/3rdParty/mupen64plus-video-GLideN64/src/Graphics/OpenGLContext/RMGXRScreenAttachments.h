#pragma once
#include "CachedStereoPolicy.h"
#include "RMGXRScreenGeometryMath.h"
#include <GL/glcorearb.h>
#include <algorithm>
#include <array>
#include <cstdint>
#include <cmath>
namespace rmgxr::screen_attachment {
enum class Glow {None,Whole,Partial,Cursor,TargetOutline,AimDiamond,AimReticle};
inline bool CursorShape(const unsigned char*p,unsigned w,unsigned h){
 if(!p||w<8||h<8||w>128||h>128)return false;
 unsigned l=w,t=h,r=0,b=0,white=0,coloured=0;
 const auto mark=[&](unsigned i){const auto*q=p+i*4;return q[3]>64&&std::min({q[0],q[1],q[2]})>180&&std::max({q[0],q[1],q[2]})-std::min({q[0],q[1],q[2]})<40;};
 for(unsigned y=0;y<h;++y)for(unsigned x=0;x<w;++x){unsigned i=y*w+x;if(mark(i)){l=std::min(l,x);t=std::min(t,y);r=std::max(r,x);b=std::max(b,y);++white;}else if(p[i*4+3]>64&&std::max({p[i*4],p[i*4+1],p[i*4+2]})-std::min({p[i*4],p[i*4+1],p[i*4+2]})>40)++coloured;}
 if(white<12||coloured>white/20||r-l<8||b-t<8)return false;
 // Markers may enclose one item or a pair of adjacent items. Test each
 // open four-corner cell; a shared centre border is not a filled glyph.
 for(unsigned cells:{1U,2U}){
  unsigned corners[8]{};bool valid=true;
  for(unsigned y=t;y<=b&&valid;++y)for(unsigned x=l;x<=r;++x)if(mark(y*w+x)){
   const float across=(float(x-l)+.5f)/(r-l+1)*cells;const unsigned cell=std::min(cells-1,unsigned(across));
   const float u=across-cell,v=float(y-t)/(b-t);
   if((u>.35f&&u<.65f)||(v>.45f&&v<.55f)){valid=false;break;}
   ++corners[cell*4+unsigned(u>.5f)+2*unsigned(v>.5f)];
  }
  if(valid&&std::all_of(corners,corners+cells*4,[](unsigned n){return n>=3;}))return true;
 }
 return false;
}
// Closed target boxes may contain a centre line or small exterior ticks.
// Prove two separated horizontal and vertical strokes forming a hollow box;
// round reticles, filled icons and ordinary glyphs lack that four-edge topology.
inline bool TargetOutlineShape(const unsigned char*p,unsigned w,unsigned h){
 if(!p||w<8||h<8||w>128||h>128||w>h*1.25f||h>w*1.25f)return false;
 unsigned peak=0;for(unsigned i=0;i<w*h;++i)if(p[i*4+3]>64){const auto*q=p+i*4;const unsigned lo=std::min({q[0],q[1],q[2]}),hi=std::max({q[0],q[1],q[2]});if(hi-lo>40)return false;peak=std::max(peak,hi);}
 if(peak<80)return false;
 const auto mark=[&](unsigned x,unsigned y){const auto*q=p+(y*w+x)*4;return q[3]>64&&std::max({q[0],q[1],q[2]})>=peak*.65f;};
 struct Run{unsigned line,lo,hi;};std::array<Run,128>horizontal{},vertical{};unsigned hn=0,vn=0,white=0;
 for(unsigned y=0;y<h;++y){unsigned best=0,start=0,run=0,lo=0;for(unsigned x=0;x<w;++x){if(mark(x,y)){++white;if(!run)lo=x;++run;if(run>best){best=run;start=lo;}}else run=0;}if(best>=w*.4f)horizontal[hn++]={y,start,start+best-1};}
 for(unsigned x=0;x<w;++x){unsigned best=0,start=0,run=0,lo=0;for(unsigned y=0;y<h;++y){if(mark(x,y)){if(!run)lo=y;++run;if(run>best){best=run;start=lo;}}else run=0;}if(best>=h*.4f)vertical[vn++]={x,start,start+best-1};}
 if(white<12||white>w*h*.45f)return false;
 for(unsigned a=0;a<hn;++a)for(unsigned b=a+1;b<hn;++b){const auto&top=horizontal[a];const auto&bottom=horizontal[b];if(bottom.line-top.line<h*.4f)continue;
  for(unsigned c=0;c<vn;++c)for(unsigned d=c+1;d<vn;++d){const auto&left=vertical[c];const auto&right=vertical[d];if(right.line-left.line<w*.4f)continue;
   if(std::abs(int(top.lo)-int(left.line))>2||std::abs(int(bottom.lo)-int(left.line))>2||std::abs(int(top.hi)-int(right.line))>2||std::abs(int(bottom.hi)-int(right.line))>2||
      std::abs(int(left.lo)-int(top.line))>2||std::abs(int(right.lo)-int(top.line))>2||std::abs(int(left.hi)-int(bottom.line))>2||std::abs(int(right.hi)-int(bottom.line))>2)continue;
   unsigned inside=0,total=0;for(unsigned y=top.line+2;y+1<bottom.line;++y)for(unsigned x=left.line+2;x+1<right.line;++x){++total;inside+=mark(x,y);}
   if(total&&inside<total*.25f)return true;
  }
 }
 return false;
}
// Aim silhouettes are separate from legacy optical/glow classification.
// Neutral hollow diamond/ring masks may be tinted by the original shader.
inline Glow AimContourShape(const unsigned char*p,unsigned w,unsigned h){
 if(!p||w<8||h<8||w>128||h>128||w>h*1.25f||h>w*1.25f)return Glow::None;
 unsigned peak=0;for(unsigned i=0;i<w*h;++i)if(p[i*4+3]>64){const auto*q=p+i*4;unsigned lo=std::min({q[0],q[1],q[2]}),hi=std::max({q[0],q[1],q[2]});if(hi-lo>40)return Glow::None;peak=std::max(peak,hi);}if(peak<80)return Glow::None;
 const auto mark=[&](unsigned x,unsigned y){const auto*q=p+(y*w+x)*4;return q[3]>64&&std::max({q[0],q[1],q[2]})>=peak*.65f;};
 unsigned l=w,t=h,r=0,b=0,n=0;for(unsigned y=0;y<h;++y)for(unsigned x=0;x<w;++x)if(mark(x,y)){l=std::min(l,x);t=std::min(t,y);r=std::max(r,x);b=std::max(b,y);++n;}
 if(n<12||r-l<7||b-t<7||n>w*h*.45f)return Glow::None;
 unsigned diamond=0,ring=0,inside=0,quadrant[4]{};for(unsigned y=t;y<=b;++y)for(unsigned x=l;x<=r;++x)if(mark(x,y)){
  const float dx=(x-l+.5f)/(r-l+1)-.5f,dy=(y-t+.5f)/(b-t+1)-.5f,radius=std::hypot(dx,dy);
  diamond+=std::abs(std::abs(dx)+std::abs(dy)-.5f)<.09f;ring+=radius>.32f&&radius<.55f;inside+=radius<.22f;++quadrant[unsigned(dx>0)+2*unsigned(dy>0)];
 }
 if(inside>2||std::any_of(quadrant,quadrant+4,[](unsigned n){return n<3;}))return Glow::None;
 if(diamond>=n*.85f)return Glow::AimDiamond;if(ring>=n*.7f)return Glow::AimReticle;return Glow::None;
}
// Shape evidence, not an asset identifier. Neutral luminous pixels and a smooth
// radial alpha field distinguish these sprites from portraits and glyph atlases.
inline Glow GlowShape(const unsigned char*p,unsigned w,unsigned h){
 if(!p||w<8||h<8||w>128||h>128||w!=h)return Glow::None;
 double visible=0,luma=0,colour=0,mean=0,mean2=0;
 for(unsigned i=0;i<w*h;++i){double a=p[i*4+3]/255.;mean+=a;mean2+=a*a;if(a>.15){double lo=std::min({p[i*4],p[i*4+1],p[i*4+2]})/255.,hi=std::max({p[i*4],p[i*4+1],p[i*4+2]})/255.;visible+=a;luma+=(lo+hi)*.5*a;colour+=(hi-lo)*a;}}
 if(visible<4||luma/visible<.6||colour/visible>.13)return Glow::None;
 mean/=w*h;const double variance=mean2/(w*h)-mean*mean;if(variance<.004)return Glow::None;
 const double centers[][2]={{.5,.5},{0,0},{1,0},{0,1},{1,1}};
 for(unsigned c=0;c<5;++c){std::array<double,20>sum{},sum2{};std::array<unsigned,20>n{};double innerAlpha=0,outerAlpha=0;unsigned nearCount=0,farCount=0;
  for(unsigned y=0;y<h;++y)for(unsigned x=0;x<w;++x){const double dx=(x+.5)/w-centers[c][0],dy=(y+.5)/h-centers[c][1],r=std::hypot(dx,dy),a=p[(y*w+x)*4+3]/255.;unsigned bin=std::min(19U,unsigned(r*14));sum[bin]+=a;sum2[bin]+=a*a;++n[bin];if(r<.16){innerAlpha+=a;++nearCount;}if(r>(c?1.1:.62)){outerAlpha+=a;++farCount;}}
  double error=0;for(unsigned i=0;i<20;++i)if(n[i])error+=sum2[i]-sum[i]*sum[i]/n[i];error/=w*h;
  if(error/variance>.11||!nearCount||!farCount||outerAlpha/farCount>.15)continue;
  if(c==0&&innerAlpha/nearCount>.3)return Glow::Whole;
  return Glow::Partial;
 }
 return Glow::None;
}
// One small texture read, with caller read-FBO/PBO/pack state restored. All
// calls go through the renderer adapter so worker-thread ordering is preserved.
template<class Api>Glow ReadGlow(Api*g,unsigned object,unsigned w,unsigned h,Glow*aim=nullptr){
 if(!object||w<8||h<8||w>128||h>128)return Glow::None;
 GLint read=0,pbo=0,alignment=0,row=0,skipRows=0,skipPixels=0,swap=0;
 g->GetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read);g->GetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING,&pbo);g->GetIntegerv(GL_PACK_ALIGNMENT,&alignment);g->GetIntegerv(GL_PACK_ROW_LENGTH,&row);g->GetIntegerv(GL_PACK_SKIP_ROWS,&skipRows);g->GetIntegerv(GL_PACK_SKIP_PIXELS,&skipPixels);g->GetIntegerv(GL_PACK_SWAP_BYTES,&swap);
 GLuint fbo=0;g->GenFramebuffers(1,&fbo);g->BindFramebuffer(GL_READ_FRAMEBUFFER,fbo);g->FramebufferTexture2D(GL_READ_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,object,0);
 Glow result=Glow::None;
 if(g->CheckFramebufferStatus(GL_READ_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE){
  std::array<unsigned char,128*128*4>pixels{};g->BindBuffer(GL_PIXEL_PACK_BUFFER,0);g->PixelStorei(GL_PACK_ALIGNMENT,1);g->PixelStorei(GL_PACK_ROW_LENGTH,0);g->PixelStorei(GL_PACK_SKIP_ROWS,0);g->PixelStorei(GL_PACK_SKIP_PIXELS,0);g->PixelStorei(GL_PACK_SWAP_BYTES,0);
  g->ReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());result=CursorShape(pixels.data(),w,h)?Glow::Cursor:TargetOutlineShape(pixels.data(),w,h)?Glow::TargetOutline:GlowShape(pixels.data(),w,h);if(aim)*aim=(result==Glow::Cursor||result==Glow::TargetOutline)?result:AimContourShape(pixels.data(),w,h);
 }
 g->BindBuffer(GL_PIXEL_PACK_BUFFER,pbo);g->PixelStorei(GL_PACK_ALIGNMENT,alignment);g->PixelStorei(GL_PACK_ROW_LENGTH,row);g->PixelStorei(GL_PACK_SKIP_ROWS,skipRows);g->PixelStorei(GL_PACK_SKIP_PIXELS,skipPixels);g->PixelStorei(GL_PACK_SWAP_BYTES,swap);g->BindFramebuffer(GL_READ_FRAMEBUFFER,read);g->DeleteFramebuffers(1,&fbo);return result;
}
// Neutral intensity-alpha optical mask. The source UV origin is the emitter,
// even when the game clips a large halo to the viewport. Ordinary image rows,
// tinted icons, depth sprites and incomplete/non-affine coordinates decline.
template<class Params,class Combine,class Mode>bool IntensityEmitter(const Params&p,const Combine&c,const Mode&m,const float*environment,float&x,float&y){
 if(!p.vertices||p.verticesCount!=4||m.cycleType!=0||m.depthCompare||m.depthUpdate||m.depthSource||m.alphaCompare||
    m.c1_m1a!=0||m.c1_m1b!=0||m.c1_m2a!=1||m.c1_m2b!=0||
    c.mRGB1!=31||c.aRGB1!=5||c.saA1!=1||c.sbA1!=7||c.mA1!=5||c.aA1!=7)return false;
 for(unsigned i=0;i<4;++i)if(!std::isfinite(environment[i])||environment[i]<0||environment[i]>1.001f)return false;
 if(std::min({environment[0],environment[1],environment[2]})<.95f||environment[3]<=.01f)return false;
 const auto*v=p.vertices;
 for(unsigned i=0;i<4;++i){for(float f:{v[i].x,v[i].y,v[i].z,v[i].w,v[i].s0,v[i].t0})if(!std::isfinite(f))return false;if(v[i].w!=1||v[i].z!=0)return false;}
 if(v[0].x!=v[2].x||v[1].x!=v[3].x||v[0].y!=v[1].y||v[2].y!=v[3].y||v[0].s0!=v[2].s0||v[1].s0!=v[3].s0||v[0].t0!=v[1].t0||v[2].t0!=v[3].t0)return false;
 const float w=v[1].x-v[0].x,h=v[2].y-v[0].y,ds=v[1].s0-v[0].s0,dt=v[2].t0-v[0].t0;
 if(w<8||h<8||ds<=0||dt<=0||ds>256||dt>256||(v[0].s0>=0&&v[0].t0>=0)||std::abs(ds/w-dt/h)>std::max(ds/w,dt/h)*.02f)return false;
 x=v[0].x-v[0].s0*w/ds;y=v[0].y-v[0].t0*h/dt;return std::isfinite(x)&&std::isfinite(y);
}
// A directional intensity mask can use TEXEL1 alpha and a constant ENV tint
// after a two-cycle alpha multiply. Its UV origin is the optical centre, often
// clipped by the source raster and reversed vertically. No texture ID required.
template<class Params,class Combine,class Mode>bool DirectionalIntensityMask(const Params&p,const Combine&c,const Mode&m,unsigned width,unsigned height){
 if(!width||!height||!p.vertices||p.verticesCount!=4||m.cycleType!=1||m.depthCompare||m.depthUpdate||m.depthSource||m.alphaCompare||
    c.mRGB1!=31||c.aRGB1!=5||c.saA0!=3||c.sbA0!=7||c.mA0!=2||c.aA0!=7||c.mA1!=7||c.aA1!=0)return false;
 const auto*v=p.vertices;for(unsigned i=0;i<4;++i){for(float f:{v[i].x,v[i].y,v[i].z,v[i].w,v[i].s0,v[i].t0})if(!std::isfinite(f))return false;if(v[i].w!=1||v[i].z!=0)return false;}
 if(v[0].x!=v[2].x||v[1].x!=v[3].x||v[0].y!=v[1].y||v[2].y!=v[3].y||v[0].s0!=v[2].s0||v[1].s0!=v[3].s0||v[0].t0!=v[1].t0||v[2].t0!=v[3].t0)return false;
 const float w=v[1].x-v[0].x,h=v[2].y-v[0].y,ds=v[1].s0-v[0].s0,dt=v[2].t0-v[0].t0;
 if(w<width*.75f||h<height*.75f||w>width*8.f||h>height*8.f||ds<=0||dt==0||std::abs(ds/w-std::abs(dt/h))>ds/w*.02f||
    v[0].s0>=0||v[1].s0<=0||v[0].t0*v[2].t0>=0)return false;
 return true;
}
struct LightVertex{float position[4],uv[2],bary[2];};
using LightQuad=std::array<LightVertex,6>;
template<class Params>bool CompleteLightMask(const Params&p,LightQuad&out){
 if(!p.vertices||p.verticesCount!=4)return false;const auto*v=p.vertices;
 const float ds=v[1].s0-v[0].s0,dt=v[2].t0-v[0].t0;if(ds<=0||dt==0)return false;
 const float peak=std::max({std::abs(v[0].s0),std::abs(v[1].s0),std::abs(v[0].t0),std::abs(v[2].t0)});
 float radius=8;while(radius<peak*.98f&&radius<128)radius*=2;
 if(peak<radius*.5f||peak>radius+1||2*radius/ds>16||2*radius/std::abs(dt)>16)return false;
 const float dx=(v[1].x-v[0].x)/ds,dy=(v[2].y-v[0].y)/dt;
 const float cx=v[0].x-v[0].s0*dx,cy=v[0].y-v[0].t0*dy;
 const unsigned order[]{0,1,2,2,1,3};for(unsigned i=0;i<6;++i){const unsigned q=order[i];const float s=q%2?radius:-radius,t=q/2?radius:-radius;
  out[i]={{cx+s*dx,cy+t*dy,0,1},{s,t},{float(i%3==0),float(i%3==1)}};
  if(!std::isfinite(out[i].position[0])||!std::isfinite(out[i].position[1]))return false;
 }return true;
}
struct View {
 std::uint64_t frame=0;unsigned colour=0,depth=0;camera::Matrix projection{};std::array<float,6>viewport{};
 bool SameScope(const View&o)const{return frame==o.frame&&colour==o.colour&&depth==o.depth&&viewport==o.viewport;}
 bool Same(const View&o)const{return SameScope(o)&&cached_color_depth::SameProjection(projection,o.projection.data());}
};
struct OpticalRun {
 struct Emitter {std::array<float,4>rect{};unsigned quadrants=0;};
 View view{};std::uint64_t style=0;unsigned count=0,emitterCount=0;
 std::array<Emitter,4>emitters{};
 void Reset(){*this={};}
 // A tiled halo need not have a radial or neutral texture. Its four source
 // rectangles meet at an already proved opaque emitter's centre. Bind that
 // geometric relationship to this optical run, rather than admitting every
 // translucent RGBA sprite or changing a global texture classifier.
 bool Halo(const std::array<float,4>&r,float alpha){
  if(!std::isfinite(alpha)||alpha<=.01f||alpha>=.5f)return false;
  const float w=r[2]-r[0],h=r[3]-r[1];
  for(unsigned i=0;i<emitterCount;++i){auto&e=emitters[i];const auto&a=e.rect;
   const float ew=a[2]-a[0],eh=a[3]-a[1],cx=(a[0]+a[2])*.5f,cy=(a[1]+a[3])*.5f;
   if(w<ew*.35f||w>ew*1.2f||h<eh*.35f||h>eh*1.2f)continue;
   for(unsigned y=0;y<2;++y)for(unsigned x=0;x<2;++x){
    const unsigned bit=1U<<(y*2+x);
    if(!(e.quadrants&bit)&&std::abs(r[x?2:0]-cx)<=.75f&&std::abs(r[y?3:1]-cy)<=.75f){e.quadrants|=bit;return true;}
   }
  }
  return false;
 }
 bool Accept(const View&v,std::uint64_t s,Glow shape,const std::array<float,4>*rect=nullptr,float alpha=1,bool haloEligible=false){
  const bool same=count&&style==s&&view.Same(v);
  if(shape==Glow::Whole){
   if(!same){Reset();view=v;style=s;}
   if(count>=32){Reset();return false;}
   ++count;
   if(rect&&alpha>=.75f&&emitterCount<emitters.size())emitters[emitterCount++]={*rect,0};
   return true;
  }
  if(same&&count<32&&(shape==Glow::Partial||(haloEligible&&rect&&Halo(*rect,alpha)))){++count;return true;}
  Reset();return false;
 }
};
struct Actor {float x=0,y=0,w=0,z=0;std::array<camera::Matrix,2>clip{};};
struct Actors {
 View view{};std::array<Actor,128>items{};unsigned count=0;
 void Reset(){*this={};}
 void Observe(const View&v,const float*origin,const std::array<camera::Matrix,2>&clip){
  if(!view.Same(v)){view=v;count=0;}
  if(!origin)return;for(unsigned i=0;i<4;++i)if(!std::isfinite(origin[i]))return;
  if(origin[3]<=.001f)return;const float nx=origin[0]/origin[3],ny=origin[1]/origin[3],z=origin[2]/origin[3];if(std::abs(nx)>1||std::abs(ny)>1||std::abs(z)>=1)return;
  Actor a{nx*v.viewport[0]+v.viewport[3],v.viewport[4]-ny*v.viewport[1],origin[3],z,clip};
  for(unsigned i=0;i<count;++i)if(std::hypot(items[i].x-a.x,items[i].y-a.y)<1.5f&&std::abs(items[i].w-a.w)<a.w*.025f)return;
  if(count<items.size())items[count++]=a;
 }
 bool Near(const View&v,const std::array<float,4>&r,Actor&out)const{
  if(!view.SameScope(v))return false;const float x=(r[0]+r[2])*.5f,y=(r[1]+r[3])*.5f;float best=1e30f,second=1e30f;unsigned found=0;
  for(unsigned i=0;i<count;++i){float dx=items[i].x-x,dy=items[i].y-y;if(std::abs(dx)>16||dy<0||dy>30)continue;float d=dx*dx+.5f*dy*dy;if(d<best){second=best;best=d;found=i;}else second=std::min(second,d);}
  if(best==1e30f||second<best+4)return false;out=items[found];return true;
 }
};
struct ShadowPair {
 bool valid=false;View view{};std::array<float,4>rect{};std::uint64_t texture=0;float alpha=0;Actor actor{};
 void Reset(){valid=false;}
 bool Route(const View&v,const std::array<float,4>&r,std::uint64_t tex,const std::array<float,4>&rgba,const Actors&actors,Actor&out){
  // Raster coordinates may use doubled vertical resolution. A fixed36px
  // budget incorrectly admits large narrative HUD outlines at240 lines.
  // Infer actor attachment only for glyphs <=1/24 of this source viewport.
  const float w=r[2]-r[0],h=r[3]-r[1],heightBudget=std::min(36.f,std::abs(v.viewport[1])/12.f);if(w<2||w>16||h<4||h>heightBudget||rgba[3]<.05f){Reset();return false;}
  const float hi=std::max({rgba[0],rgba[1],rgba[2]}),lo=std::min({rgba[0],rgba[1],rgba[2]});
  if(hi<.05f){valid=actors.Near(v,r,actor);if(valid){view=v;rect=r;texture=tex;alpha=rgba[3];out=actor;}return valid;}
  const bool pair=valid&&view.Same(v)&&texture==tex&&std::abs(rgba[3]-alpha)<.01f&&lo>.4f&&hi-lo<.2f&&std::abs(w-(rect[2]-rect[0]))<.1f&&std::abs(h-(rect[3]-rect[1]))<.1f&&std::abs(r[0]-rect[0]+1)<.1f&&rect[1]-r[1]>=.9f&&rect[1]-r[1]<=3.1f;
  valid=false;if(pair)out=actor;return pair;
 }
};
inline bool LabelClip(const Actor&a,const View&v,std::array<camera::Matrix,2>&out){
 camera::Matrix plane;if(!screen_geometry::RasterPlaneAtDepth(v.viewport.data(),v.viewport.data()+3,a.z,plane))return false;
 for(unsigned i=0;i<2;++i)out[i]=camera::Multiply(a.clip[i],plane);return true;
}
}
