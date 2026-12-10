#pragma once
#include "RMGXRHudInterleave.h"
#include "RMGXREyeClearSignal.h"
namespace rmgxr::mixed_raster {
inline bool(*sourceLens)(camera::Matrix&)=nullptr;
inline bool opaqueCapture=false,poleFill=false,periodicRaster=false;
inline bool opaqueLive=false; // RGB-copy capture, drawn live without retaining prior frames.
struct LiveVertex {float position[4],color[4],uv[2],lights,modify[4],bary[2];};
inline const std::array<LiveVertex,6>* liveVertices=nullptr;
struct Point {float x,y,z,w,a;unsigned modify;float s=0,t=0;};
inline unsigned Bits(std::uint64_t x,unsigned shift,unsigned width){return unsigned((x>>shift)&((std::uint64_t(1)<<width)-1));}
// Two source textures interpolated by texture0 alpha, then combined passthrough.
// Match combiner semantics, never a ROM/material/address constant.
inline bool LayerMix(std::uint64_t c){
 return Bits(c,52,4)==2&&Bits(c,28,4)==1&&Bits(c,47,5)==9&&Bits(c,15,3)==1&&
  Bits(c,44,3)==2&&Bits(c,12,3)==1&&Bits(c,41,3)==1&&Bits(c,9,3)==1&&
  Bits(c,37,4)==15&&Bits(c,24,4)==15&&Bits(c,32,5)==31&&Bits(c,6,3)==0&&
  Bits(c,21,3)==7&&Bits(c,3,3)==7&&Bits(c,18,3)==7&&Bits(c,0,3)==0;
}
inline bool CopyRgb(std::uint64_t mode){
 if(Bits(mode,52,2)!=1||(mode&0xB0BFU))return false; // 2-cycle, no alpha/depth substitutions/tests.
 for(unsigned cycle=0;cycle<2;++cycle){const unsigned d=cycle?0:2;
  if(Bits(mode,28+d,2)!=0||Bits(mode,24+d,2)!=3||Bits(mode,20+d,2)!=0||Bits(mode,16+d,2)!=2)return false;
 }
 return true;
}
inline bool Cover(const float*p,unsigned width,unsigned height,std::uint64_t mode,std::uint64_t combine,
 bool generatedBase,bool normalTiles,const std::array<Point,6>&v,std::array<float,4>&bounds){
 if(!generatedBase||!normalTiles||!LayerMix(combine)||!CopyRgb(mode)||!hud_interleave::QuarterPixelCamera(p,width,height))return false;
 float x0=1e9f,y0=1e9f,x1=-1e9f,y1=-1e9f;std::array<std::array<float,2>,6>xy{};
 for(unsigned i=0;i<6;++i){const auto&q=v[i];if(q.modify||!std::isfinite(q.x)||!std::isfinite(q.y)||!std::isfinite(q.z)||!std::isfinite(q.w)||!std::isfinite(q.a)||std::abs(q.w-1)>1e-5f||q.a<.999f||q.a>1.001f||std::abs(q.z-v[0].z)>1e-5f||std::abs(q.z)>1)return false;
  xy[i]={q.x,q.y};x0=std::min(x0,q.x);x1=std::max(x1,q.x);y0=std::min(y0,q.y);y1=std::max(y1,q.y);
 }
 if(std::abs(x0+1)>.01f||x1<.98f||x1>1.01f||std::abs(y1-1)>.01f||y0>.95f)return false;
 unsigned corners=0;float area=0;
 for(const auto&q:xy){const bool l=std::abs(q[0]-x0)<1e-5f,r=std::abs(q[0]-x1)<1e-5f,b=std::abs(q[1]-y0)<1e-5f,t=std::abs(q[1]-y1)<1e-5f;if((!l&&!r)||(!b&&!t))return false;corners|=1U<<((r?1:0)+(t?2:0));}
 for(unsigned i=0;i<6;i+=3)area+=std::abs((xy[i+1][0]-xy[i][0])*(xy[i+2][1]-xy[i][1])-(xy[i+1][1]-xy[i][1])*(xy[i+2][0]-xy[i][0]))*.5f;
 const float expected=(x1-x0)*(y1-y0);
 if(corners!=15||!std::isfinite(area)||!std::isfinite(expected)||std::abs(area-expected)>std::max(.001f,expected*1e-5f))return false;
 bounds={x0,x1,y0,y1};return true;
}
// A repeated viewport crop restarts arbitrary ST phase at every join. Select
// whole authored texture periods from the CURRENT live affine field instead. Clamped,
// sheared sources decline. Extension is bounded to four times the live width.
inline bool MaterialPeriodWindow(const std::array<Point,6>&v,unsigned mask,bool clamp,bool mirror,
 float scaleS,float scaleT,unsigned shiftS,unsigned shiftT,bool perspective,std::array<float,4>&bounds,float&phase,bool extend=false){
 if(!mask||mask>15||clamp||shiftS>15||shiftT>15||!std::isfinite(scaleS)||!std::isfinite(scaleT))return false;
 const auto shift=[](unsigned s){return std::ldexp(1.f,s>10?int(16-s):-int(s));};
 const float ss=scaleS*shift(shiftS)*(perspective?1.f:.5f),st=scaleT*shift(shiftT)*(perspective?1.f:.5f);
 if(!std::isfinite(ss)||!std::isfinite(st)||std::abs(ss)<1e-9f)return false;
 const float width=bounds[1]-bounds[0],height=bounds[3]-bounds[2];if(width<=0||height<=0)return false;
 unsigned left=0,right=0,bottom=0;
 for(unsigned i=0;i<6;++i){if(v[i].x< v[left].x||(v[i].x==v[left].x&&v[i].y>v[left].y))left=i;if(v[i].x>v[right].x||(v[i].x==v[right].x&&v[i].y>v[right].y))right=i;if(v[i].y<v[bottom].y)bottom=i;}
 const float slope=(v[right].s-v[left].s)/width,tSlope=(v[left].t-v[bottom].t)/height;
 for(const auto&q:v){if(!std::isfinite(q.s)||!std::isfinite(q.t)||std::abs((q.s-v[left].s-slope*(q.x-v[left].x))*ss)>1.f/64||std::abs((q.t-v[left].t-tSlope*(q.y-v[left].y))*st)>1.f/64)return false;}
 const float density=std::abs(slope*ss),period=std::ldexp(1.f,int(mask))*(mirror?2.f:1.f);
 if(density<1e-9f)return false;const float span=width*density;
 const float rounded=std::round(span/period);
 if(rounded>=1&&std::abs(span-rounded*period)<=1.f/64){phase=-(bounds[0]+bounds[1])/(2*width);return true;}
 const float count=extend?std::ceil(span/period):std::floor(span/period);if(count<1||count>4096||(extend&&period/span>4))return false;
 const float complete=count*period/density;if(!std::isfinite(complete)||complete<=.00001f||(!extend&&complete>width))return false;
 bounds[1]=bounds[0]+complete;phase=-(bounds[0]+bounds[1])/(2*complete);return true;
}

// RDP rect UVs are already affine pixel coordinates (no RSP half-perspective
// scale). Fast coordinates already include tile shift and cache normalization.
inline float RasterPeriodFraction(float span,unsigned mask,unsigned shift,bool mirror,bool accurate,float cacheScale){
 if(!std::isfinite(span)||span<=0||!mask||mask>15||shift>15)return 0;
 const float period=std::ldexp(1.f,int(mask))*(mirror?2.f:1.f);
 const float scale=accurate?std::ldexp(1.f,shift>10?int(16-shift):-int(shift)):1.f;
 const float raw=accurate?period/scale:period*cacheScale;
 return std::isfinite(raw)&&raw>0?raw/span:0;
}
// Crop only within the live source rectangle to complete common texture cycles.
// The center phase compensates the crop. Unknown/incommensurate materials keep
// the finite source window; never stretch a partial cycle to pretend it matches.
inline bool RasterMaterialWindow(const std::array<float,2>&periods,unsigned count,std::array<float,4>&bounds,float&phase){
 if(!count||count>2)return false;float common=0;
 for(unsigned i=0;i<count;++i){if(!std::isfinite(periods[i])||periods[i]<=0||periods[i]>1.00001f)return false;common=std::max(common,periods[i]);}
 for(unsigned i=0;i<count;++i){const float ratio=common/periods[i];if(std::abs(ratio-std::round(ratio))>.0001f)return false;}
 const float cycles=std::floor(1/common+.00001f),fraction=std::min(1.f,cycles*common),width=bounds[1]-bounds[0];
 if(cycles<1||fraction<=0||!std::isfinite(width)||width<=0)return false;
 bounds[1]=bounds[0]+width*fraction;phase=-(bounds[0]+bounds[1])/(2*width*fraction);return true;
}

// N64 cameras can live in projection or in the root model-view stack.
// Only a finite unit-rigid root is a camera anchor; do not fold local scaling
// or projective object transforms into the static environment reference.
inline bool SceneBasis(const camera::Matrix&inverseLens,const camera::Matrix&projection,const camera::Matrix&root,camera::Matrix&out){
 for(float x:root)if(!std::isfinite(x))return false;
 if(std::abs(root[3])+std::abs(root[7])+std::abs(root[11])>.0001f||std::abs(root[15]-1)>.001f)return false;
 for(unsigned a=0;a<3;++a)for(unsigned c=a;c<3;++c){float dot=0;for(unsigned r=0;r<3;++r)dot+=root[a*4+r]*root[c*4+r];if(std::abs(dot-(a==c?1.f:0.f))>.005f)return false;}
 out=camera::Multiply(inverseLens,camera::Multiply(projection,root));
 for(unsigned c=0;c<3;++c){float n=0;for(unsigned r=0;r<3;++r)n+=out[c*4+r]*out[c*4+r];if(!std::isfinite(n)||n<.25f||n>4)return false;n=std::sqrt(n);for(unsigned r=0;r<3;++r)out[c*4+r]/=n;}
 for(unsigned a=0;a<3;++a)for(unsigned c=a+1;c<3;++c){float dot=0;for(unsigned r=0;r<3;++r)dot+=out[a*4+r]*out[c*4+r];if(std::abs(dot)>.01f)return false;}
 out[3]=out[7]=out[11]=out[12]=out[13]=out[14]=0;out[15]=1;return true;
}
// Material-space vertical window: a source raster can reveal a changing
// fraction of the same tile. Normalize the complete authored T interval, not
// its camera-dependent screen crop. Keep original sampler direction.
inline bool VerticalMaterialWindow(const std::array<Point,6>&v,float scale,unsigned shiftT,bool perspective,float origin,float period,std::array<float,4>&bounds){
 if(!std::isfinite(scale)||!std::isfinite(origin)||!std::isfinite(period)||period<=0||period>4096||shiftT>15)return false;
 const float factor=scale*std::ldexp(1.f,shiftT>10?int(16-shiftT):-int(shiftT))*(perspective?1.f:.5f);
 unsigned lo=0,hi=0;for(unsigned i=1;i<6;++i){if(v[i].y<v[lo].y)lo=i;if(v[i].y>v[hi].y)hi=i;}
 const float slope=(v[hi].t-v[lo].t)/(v[hi].y-v[lo].y),density=slope*factor;
 if(!std::isfinite(density)||std::abs(density)<1e-7f)return false;
 const float intercept=(v[lo].t-slope*v[lo].y)*factor;
 const float a=(origin-intercept)/density,b=(origin+period-intercept)/density;
 if(!std::isfinite(a)||!std::isfinite(b)||std::abs(a)>10000||std::abs(b)>10000||std::abs(a-b)<1e-5f)return false;
 bounds[2]=std::min(a,b);bounds[3]=std::max(a,b);return true;
}
// Ephemeral expansion of this draw's affine source field. Not a retained
// display list or prior-frame image; the desktop still uses original vertices.
inline std::array<LiveVertex,6> LiveQuad(const std::array<Point,6>&v,float right,const std::array<float,4>*vertical=nullptr){
 std::array<LiveVertex,6>out{};unsigned left=0,r=0;
 for(unsigned i=0;i<6;++i){if(v[i].x<v[left].x)left=i;if(v[i].x>v[r].x)r=i;}
 const float slope=(v[r].s-v[left].s)/(v[r].x-v[left].x);unsigned bottom=0,top=0;for(unsigned i=1;i<6;++i){if(v[i].y<v[bottom].y)bottom=i;if(v[i].y>v[top].y)top=i;}const float ts=(v[top].t-v[bottom].t)/(v[top].y-v[bottom].y);
 for(unsigned i=0;i<6;++i){auto&o=out[i];const auto&q=v[i];const float x=q.x==v[r].x?right:q.x;
  const float y=vertical?(q.y==v[top].y?(*vertical)[3]:(*vertical)[2]):q.y;
  o.position[0]=x;o.position[1]=y;o.position[2]=q.z;o.position[3]=q.w;
  for(float&c:o.color)c=1;o.uv[0]=q.s+(x-q.x)*slope;o.uv[1]=q.t+(y-q.y)*ts;
 }
 return out;
}

inline std::array<LiveVertex,6> GuardedQuad(const std::array<LiveVertex,6>&v,unsigned size,float sx,float sy){
 auto out=v;float x0=v[0].position[0],x1=x0,y0=v[0].position[1],y1=y0;unsigned l=0,r=0,lo=0,hi=0;
 for(unsigned i=0;i<6;++i){if(v[i].position[0]<x0){x0=v[i].position[0];l=i;}if(v[i].position[0]>x1){x1=v[i].position[0];r=i;}if(v[i].position[1]<y0){y0=v[i].position[1];lo=i;}if(v[i].position[1]>y1){y1=v[i].position[1];hi=i;}}
 const float dx=std::max((x1-x0)*2/std::max(1U,size),.25f/std::max(1.f,std::abs(sx))),dy=std::max((y1-y0)*2/std::max(1U,size),.25f/std::max(1.f,std::abs(sy)));
 const float ds=(v[r].uv[0]-v[l].uv[0])/(x1-x0),dt=(v[hi].uv[1]-v[lo].uv[1])/(y1-y0);
 for(auto&q:out){const float x=q.position[0]==x0?-dx:dx,y=q.position[1]==y0?-dy:dy;q.position[0]+=x;q.position[1]+=y;q.uv[0]+=x*ds;q.uv[1]+=y*dt;}return out;
}

}
