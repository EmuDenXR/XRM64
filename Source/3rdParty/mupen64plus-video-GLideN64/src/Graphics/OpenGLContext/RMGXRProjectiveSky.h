#pragma once
#include <array>
#include <vector>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>

namespace rmgxr::projective_sky {
using V3=std::array<double,3>;
inline double Dot(const V3&a,const V3&b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}
struct Sample{double x=0,y=0,w=1,s=0,t=0;std::array<float,3>color{};};
struct Field{
 V3 q{},s{},t{};std::array<double,3>slope{},intercept{};
 std::array<float,3>lo{},hi{};
};
struct Pieces{std::array<Field,2>field;V3 seam{};};
struct Plane:Field{std::shared_ptr<const Pieces>pieces;bool depthLayer=false;std::uint64_t layerKey=0;float sourceFx=0,sourceFy=0,alphaPeak=1;double fadeLow=0,fadeHigh=1;};
// Fit three affine homogeneous fields. No texture pixels or draw callbacks are
// retained. Every output coefficient must reproduce every current source ref.
inline bool Recover(const Sample*points,unsigned count,Plane&out){
 if(count<3||count>96)return false;
 double a[3][6]{};
 for(unsigned i=0;i<count;++i){const auto&p=points[i];
  if(!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.w)||p.w<=.001||!std::isfinite(p.s)||!std::isfinite(p.t))return false;
  const V3 n{p.x,p.y,1},v{1/p.w,p.s/p.w,p.t/p.w};
  for(unsigned r=0;r<3;++r){for(unsigned c=0;c<3;++c)a[r][c]+=n[r]*n[c];for(unsigned c=0;c<3;++c)a[r][c+3]+=n[r]*v[c];}
 }
 for(unsigned c=0;c<3;++c){unsigned pivot=c;for(unsigned r=c+1;r<3;++r)if(std::abs(a[r][c])>std::abs(a[pivot][c]))pivot=r;
  if(std::abs(a[pivot][c])<1e-10)return false;
  for(unsigned k=0;k<6;++k)std::swap(a[c][k],a[pivot][k]);
  const double d=a[c][c];for(unsigned k=0;k<6;++k)a[c][k]/=d;
  for(unsigned r=0;r<3;++r)if(r!=c){const double f=a[r][c];for(unsigned k=0;k<6;++k)a[r][k]-=f*a[c][k];}
 }
 Plane fit;for(unsigned c=0;c<3;++c){fit.q[c]=a[c][3];fit.s[c]=a[c][4];fit.t[c]=a[c][5];}
 double mean=0,var=0;std::array<double,3>colorMean{},cov{};
 fit.lo.fill(1);fit.hi.fill(0);
 for(unsigned i=0;i<count;++i){const auto&p=points[i];const V3 n{p.x,p.y,1};const double q=1/p.w;
  // Adjacent raster primitives have independently rounded setup coefficients.
  // Bound the resulting material-space UV error, rather than a scale-dependent
  // numerator residual. Retain a separate 0.05% reciprocal-W consistency gate.
  const double fittedQ=Dot(fit.q,n);
  if(fittedQ<=0||std::abs(fittedQ-q)>std::max(1e-7,q*.0005)||std::abs(Dot(fit.s,n)/fittedQ-p.s)>1./32||std::abs(Dot(fit.t,n)/fittedQ-p.t)>1./32)return false;
  mean+=q;for(unsigned c=0;c<3;++c){if(!std::isfinite(p.color[c])||p.color[c]<0||p.color[c]>1)return false;colorMean[c]+=p.color[c];fit.lo[c]=std::min(fit.lo[c],p.color[c]);fit.hi[c]=std::max(fit.hi[c],p.color[c]);}
 }
 mean/=count;for(auto&v:colorMean)v/=count;
 for(unsigned i=0;i<count;++i){const double d=1/points[i].w-mean;var+=d*d;for(unsigned c=0;c<3;++c)cov[c]+=d*(points[i].color[c]-colorMean[c]);}
 for(unsigned c=0;c<3;++c){fit.slope[c]=var>1e-10?cov[c]/var:0;fit.intercept[c]=colorMean[c]-fit.slope[c]*mean;}
 for(unsigned i=0;i<count;++i)for(unsigned c=0;c<3;++c)if(std::abs(fit.intercept[c]+fit.slope[c]/points[i].w-points[i].color[c])>.02)return false;
 out=fit;return true;
}
// Unclipped perspective sky fans can place their zenith anchor at/behind the
// camera plane. Fit raw homogeneous rows directly; dividing by W would reverse
// or invalidate that anchor even though the original plane is well determined.
inline bool RecoverHomogeneous(const Sample*points,Plane&out){
 double a[3][6]{};
 for(unsigned i=0;i<3;++i){const auto&p=points[i];
  for(double v:{p.x,p.y,p.w,p.s,p.t})if(!std::isfinite(v))return false;
  a[i][0]=p.x;a[i][1]=p.y;a[i][2]=p.w;a[i][3]=1;a[i][4]=p.s;a[i][5]=p.t;
 }
 for(unsigned c=0;c<3;++c){unsigned pivot=c;for(unsigned r=c+1;r<3;++r)if(std::abs(a[r][c])>std::abs(a[pivot][c]))pivot=r;
  if(std::abs(a[pivot][c])<1e-10)return false;
  for(unsigned k=0;k<6;++k)std::swap(a[c][k],a[pivot][k]);
  const double d=a[c][c];for(unsigned k=0;k<6;++k)a[c][k]/=d;
  for(unsigned r=0;r<3;++r)if(r!=c){const double f=a[r][c];for(unsigned k=0;k<6;++k)a[r][k]-=f*a[c][k];}
 }
 Plane fit;fit.lo.fill(1);fit.hi.fill(0);
 for(unsigned c=0;c<3;++c){fit.q[c]=a[c][3];fit.s[c]=a[c][4];fit.t[c]=a[c][5];}
 for(unsigned i=0;i<3;++i){const auto&p=points[i];const V3 raw{p.x,p.y,p.w};
  if(std::abs(Dot(fit.q,raw)-1)>.0005||std::abs(Dot(fit.s,raw)-p.s)>1./32||std::abs(Dot(fit.t,raw)-p.t)>1./32)return false;
  for(unsigned c=0;c<3;++c){if(!std::isfinite(p.color[c])||p.color[c]<0||p.color[c]>1)return false;fit.lo[c]=std::min(fit.lo[c],p.color[c]);fit.hi[c]=std::max(fit.hi[c],p.color[c]);fit.intercept[c]+=p.color[c]/3.;}
 }
 out=fit;return true;
}
inline bool RankTwo(const Field&p){
 const double q=p.q[2];if(q<=.001)return false;
 const double sx=(p.s[0]*q-p.s[2]*p.q[0])/(q*q),sy=(p.s[1]*q-p.s[2]*p.q[1])/(q*q),tx=(p.t[0]*q-p.t[2]*p.q[0])/(q*q),ty=(p.t[1]*q-p.t[2]*p.q[1])/(q*q);
 const double a=std::hypot(sx,sy),b=std::hypot(tx,ty);return a>=.25&&b>=.25&&std::abs(sx*ty-sy*tx)>=a*b*.001;
}
// Preserve two original material maps when a complete quad is genuinely
// piecewise projective. Only owned current-frame fields and a shared seam live
// here; no callback, original geometry pointer or image is retained.
inline bool RecoverPieces(const Sample*v,unsigned count,Plane&out){
 if(count!=6)return false;Plane a,b;if(!Recover(v,3,a)||!Recover(v+3,3,b)||!RankTwo(a)||!RankTwo(b))return false;
 unsigned shared=0;std::array<unsigned,2>ia{},ib{};bool used[3]{};
 for(unsigned i=0;i<3;++i)for(unsigned j=3;j<6;++j)if(std::hypot(v[i].x-v[j].x,v[i].y-v[j].y)<.0005){if(shared==2||used[j-3])return false;ia[shared]=i;ib[shared]=j;used[j-3]=true;++shared;break;}
 if(shared!=2)return false;
 double x0=1e9,x1=-1e9,y0=1e9,y1=-1e9;for(unsigned i=0;i<6;++i){x0=std::min(x0,v[i].x);x1=std::max(x1,v[i].x);y0=std::min(y0,v[i].y);y1=std::max(y1,v[i].y);}
 unsigned corners=0;for(unsigned i=0;i<6;++i){const bool l=std::abs(v[i].x-x0)<(x1-x0)*.02,r=std::abs(v[i].x-x1)<(x1-x0)*.02,d=std::abs(v[i].y-y0)<(y1-y0)*.02,u=std::abs(v[i].y-y1)<(y1-y0)*.02;if(!(l||r)||!(d||u))return false;corners|=1U<<((r?1:0)+(u?2:0));}if(corners!=15)return false;
 const V3 first{(v[ia[0]].x+v[ib[0]].x)*.5,(v[ia[0]].y+v[ib[0]].y)*.5,1},last{(v[ia[1]].x+v[ib[1]].x)*.5,(v[ia[1]].y+v[ib[1]].y)*.5,1};
 V3 seam{first[1]-last[1],last[0]-first[0],first[0]*last[1]-first[1]*last[0]};const double length=std::hypot(seam[0],seam[1]);if(length<.25)return false;for(auto&c:seam)c/=length;
 unsigned outerA=0,outerB=3;while(outerA==ia[0]||outerA==ia[1])++outerA;while(outerB==ib[0]||outerB==ib[1])++outerB;
 if(Dot(seam,{v[outerA].x,v[outerA].y,1})<0)for(auto&c:seam)c=-c;
 if(Dot(seam,{v[outerA].x,v[outerA].y,1})<=.00001||Dot(seam,{v[outerB].x,v[outerB].y,1})>=-.00001)return false;
 // Compare corresponding material maps on the well-conditioned interior of
 // their shared edge. Raster endpoints themselves can differ by subpixels at
 // a near-horizon pole; do not average two different maps into one map.
 for(double f:{.25,.5,.75}){const V3 n{first[0]+(last[0]-first[0])*f,first[1]+(last[1]-first[1])*f,1};const double qa=Dot(a.q,n),qb=Dot(b.q,n);if(qa<=.001||qb<=.001)return false;
  if(std::abs(Dot(a.s,n)/qa-Dot(b.s,n)/qb)>1./32||std::abs(Dot(a.t,n)/qa-Dot(b.t,n)/qb)>1./32)return false;
  for(unsigned c=0;c<3;++c)if(std::abs(std::clamp(a.intercept[c]+a.slope[c]*qa,double(a.lo[c]),double(a.hi[c]))-std::clamp(b.intercept[c]+b.slope[c]*qb,double(b.lo[c]),double(b.hi[c])))>.02)return false;
 }
 auto pieces=std::make_shared<Pieces>();pieces->field={static_cast<const Field&>(a),static_cast<const Field&>(b)};pieces->seam=seam;out=a;out.pieces=pieces;
 for(unsigned c=0;c<3;++c)out.lo[c]=std::min(a.lo[c],b.lo[c]);return true;
}
// Equal current-frame plane/material fields can be submitted as several fan
// sectors. A separate material/zenith-anchor key proves the common fan;
// compare its geometric plane independently of piecewise UV setup rounding.
inline bool SameLayerPlane(const Field&a,const Field&b){
 if(a.q[1]<=0||b.q[1]<=0)return false;
 const double height=1/a.q[1];
 const V3 probes[3]={{0,height,0},{height,(1-a.q[0]*height)/a.q[1],0},{0,(1-a.q[2]*height)/a.q[1],height}};
 for(const auto&v:probes)if(std::abs(Dot(b.q,v)-1)>.0005)return false;
 return true;
}
struct LayerPublications {
 struct Entry {std::uint64_t key=0;Field field{};};
 std::array<Entry,8>entries{};std::uint64_t serial=~std::uint64_t(0);unsigned count=0;
 void Frame(std::uint64_t value){if(serial!=value){serial=value;count=0;}}
 bool Contains(std::uint64_t value,const Plane&p){Frame(value);if(!p.layerKey)return false;for(unsigned i=0;i<count;++i)if(entries[i].key==p.layerKey&&SameLayerPlane(entries[i].field,p))return true;return false;}
 void Publish(std::uint64_t value,const Plane&p){Frame(value);if(p.layerKey&&count<entries.size())entries[count++]={p.layerKey,p};}
};
struct Vertex{float position[4],color[4],st[2],lights,modify[4],bary[2];};
// Eye rays have no translation. Recover the authored plane, rather than wrapping
// its already perspective image around a cylinder. Clip only the plane horizon.
template<class Rays>std::vector<Vertex> Mesh(const Plane&p,const Rays&rays,float px,float py,unsigned width,unsigned height){
 struct Point{double x,y;};std::vector<Vertex>out;out.reserve(4096);
 const auto ray=[&](Point n){return V3{rays[0]*n.x+rays[4]*n.y+rays[8],rays[1]*n.x+rays[5]*n.y+rays[9],rays[2]*n.x+rays[6]*n.y+rays[10]};};
 const auto h=[&](Point n){const auto d=ray(n);return V3{px*d[0],py*d[1],-d[2]};};
 constexpr double horizon=.001;
 const auto appendVertex=[&](Point n,const Field&field){const auto d=ray(n),v=h(n);const double q=std::max(horizon,Dot(field.q,v));Vertex o{};
  o.position[0]=float((n.x*.5+.5)*width);o.position[1]=float((.5-n.y*.5)*height);o.position[2]=.9999f;o.position[3]=float(1/q);
  o.st[0]=float(Dot(field.s,v)/q);o.st[1]=float(Dot(field.t,v)/q);
  // Bounded angular shading extrapolation, not a claim about authored 360 RGB.
  // Unlike division by forward Z it remains finite and continuous at the zenith.
  const double angular=Dot(field.q,v)/std::sqrt(Dot(d,d));
  for(unsigned c=0;c<3;++c)o.color[c]=float(std::clamp(field.intercept[c]+field.slope[c]*angular,double(field.lo[c]),double(field.hi[c])));
  o.color[3]=1;
  if(p.depthLayer){
   const double normal=std::sqrt(std::pow(field.q[0]*px,2)+std::pow(field.q[1]*py,2)+field.q[2]*field.q[2]);
   const double elevation=Dot(field.q,v)/(std::sqrt(Dot(d,d))*normal);
   o.color[3]=p.alphaPeak*float(std::clamp((elevation-p.fadeLow)/(p.fadeHigh-p.fadeLow),0.,1.));
  }
  o.modify[0]=o.modify[1]=o.modify[2]=o.modify[3]=1;out.push_back(o);
 };
 constexpr unsigned grid=16;
 for(unsigned y=0;y<grid;++y)for(unsigned x=0;x<grid;++x){const double l=-1.+2.*x/grid,r=l+2./grid,b=-1.+2.*y/grid,t=b+2./grid;
  const Point triangles[2][3]={{{l,b},{r,b},{l,t}},{{l,t},{r,b},{r,t}}};
  for(const auto&tri:triangles)for(unsigned patch=0;patch<(p.pieces?2U:1U);++patch){
   const Field&field=p.pieces?p.pieces->field[patch]:static_cast<const Field&>(p);
   std::array<Point,6>poly{};unsigned count=3;std::copy(tri,tri+3,poly.begin());
   const auto clip=[&](auto distance){std::array<Point,6>next{};unsigned total=0;for(unsigned i=0;i<count;++i){const auto a=poly[i],z=poly[(i+1)%count];const double qa=distance(a),qz=distance(z);if(qa>=0)next[total++]=a;if((qa>=0)!=(qz>=0)){const double f=qa/(qa-qz);next[total++]={a.x+(z.x-a.x)*f,a.y+(z.y-a.y)*f};}}poly=next;count=total;};
   if(p.pieces)clip([&](Point n){return (patch?-1.:1.)*Dot(p.pieces->seam,h(n));});
   clip([&](Point n){return Dot(field.q,h(n))-horizon;});
   for(unsigned i=1;i+1<count;++i){appendVertex(poly[0],field);appendVertex(poly[i],field);appendVertex(poly[i+1],field);}
  }
 }
 return out;
}
// Same-frame grouping only; the short-lived family stores material identity,
// never old geometry. Two complementary triangles may close a current cover.
struct Tracker{
 enum class Result{Skipped,Pending,NoFamily,Cover,Fit,Accepted};Result result=Result::Skipped;
 std::vector<Sample>pending;std::uint64_t key=0,family=0;unsigned age=99;bool rendered=false;
 void Reset(){*this=Tracker{};}
 void EndFrame(){pending.clear();key=0;rendered=false;if(++age>3)family=0;}
 bool Observe(std::uint64_t material,const Sample*data,unsigned n,bool strong,Plane&out,bool repeatPlane=false){
  result=Result::Skipped;if(rendered||n<3||n>96)return false;
  if(key!=material){pending.clear();key=material;}
  if(pending.size()+n>96){pending.clear();return false;}
  // Adjacent RDP primitives can choose independent homogeneous W scales.
  // Align only when two DISTINCT shared-edge points agree in XY, raw UV and
  // scale ratio. The final all-ref fit remains mandatory; source data is untouched.
  std::array<Sample,96>aligned{};std::copy(data,data+n,aligned.begin());
  unsigned shared=0;double sum=0,lowScale=1e30,highScale=0;V3 first{};bool separated=false;
  for(unsigned i=0;i<n;++i)for(const auto&old:pending){const auto&v=data[i];
   if(std::abs(old.x-v.x)>.0005||std::abs(old.y-v.y)>.0005||std::abs(old.s-v.s)>.05+std::abs(old.s)*.0001||std::abs(old.t-v.t)>.05+std::abs(old.t)*.0001)continue;
   const double scale=old.w/v.w;if(!std::isfinite(scale)||scale<.0625||scale>16)continue;
   if(!shared)first={v.x,v.y,0};else separated|=std::hypot(v.x-first[0],v.y-first[1])>.25;
   ++shared;sum+=scale;lowScale=std::min(lowScale,scale);highScale=std::max(highScale,scale);break;
  }
  if(shared>=2&&separated&&highScale-lowScale<sum/shared*.001)for(unsigned i=0;i<n;++i)aligned[i].w*=sum/shared;
  pending.insert(pending.end(),aligned.begin(),aligned.begin()+n);result=Result::Pending;if(pending.size()<6)return false;
  double x0=1e9,x1=-1e9,y0=1e9,y1=-1e9,area=0;
  for(const auto&p:pending){x0=std::min(x0,p.x);x1=std::max(x1,p.x);y0=std::min(y0,p.y);y1=std::max(y1,p.y);}
  for(unsigned i=0;i+2<pending.size();i+=3){const auto&a=pending[i],&b=pending[i+1],&c=pending[i+2];area+=std::abs((b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x))*.5;}
  const double box=(x1-x0)*(y1-y0);
  bool cold=false;
  if(!strong){
   const bool known=family==material&&age<=3;
   result=Result::NoFamily;if(!known&&!repeatPlane)return false;
   // The authored sky grows continuously as the game camera pitches. Require
   // a fresh broad top cover at EVERY height, not only the final full screen.
   // Four distinct corners exclude repeated copies of one triangle.
   unsigned corners=0;for(const auto&p:pending){const bool left=std::abs(p.x-x0)<(x1-x0)*.02,right=std::abs(p.x-x1)<(x1-x0)*.02,bottom=std::abs(p.y-y0)<(y1-y0)*.02,top=std::abs(p.y-y1)<(y1-y0)*.02;
    if((left||right)&&(bottom||top))corners|=1U<<((right?1:0)+(top?2:0));}
   result=Result::Cover;if(!(x0<=-.99&&x1>=.99&&y1>=.99&&y0>=-1.01&&y1<=1.01&&y1-y0>=.1&&corners==15&&area>=box*.98&&area<=box*1.01))return false;
   if(!known){
    // Independently recognize a broad repeated perspective plane even when the
    // upper-band family expired or the camera started pointing upward.
    result=Result::NoFamily;double q0=1e30,q1=0;
    for(const auto&p:pending){const double q=1/p.w;q0=std::min(q0,q);q1=std::max(q1,q);}
    // Overlap the existing upper-band seed during pitch: a tall cover may
    // stop short of the bottom only with strong perspective (at least 2x W).
    // Full-height near-zenith covers retain their measurable-Q proof.
    const bool fullCover=y0<=-.98,tallPerspective=y1-y0>=1.45&&q1>=q0*2;
    if((!fullCover&&!tallPerspective)||q1-q0<=q1*.001)return false;
    cold=true;
   }
  }
  result=Result::Fit;if(!Recover(pending.data(),unsigned(pending.size()),out)&&!RecoverPieces(pending.data(),unsigned(pending.size()),out))return false;
  if(cold){
   // A two-dimensional UV field, not a solid band or collapsed ray of texels.
   const double q=out.q[2];if(q<=.001)return false;
   const double sx=(out.s[0]*q-out.s[2]*out.q[0])/(q*q),sy=(out.s[1]*q-out.s[2]*out.q[1])/(q*q),tx=(out.t[0]*q-out.t[2]*out.q[0])/(q*q),ty=(out.t[1]*q-out.t[2]*out.q[1])/(q*q);
   const double a=std::hypot(sx,sy),b=std::hypot(tx,ty);
   if(a<.25||b<.25||std::abs(sx*ty-sy*tx)<a*b*.001)return false;
  }
  family=material;age=0;rendered=true;pending.clear();result=Result::Accepted;return true;
 }
};
}
