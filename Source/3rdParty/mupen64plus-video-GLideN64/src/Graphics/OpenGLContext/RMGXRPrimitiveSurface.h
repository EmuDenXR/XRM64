#pragma once
#include "RMGXRScreenDepthGeometry.h"
#include "CachedStereoPolicy.h"
#include <GL/glcorearb.h>
namespace rmgxr::primitive_surface {
// Unmodified, reconstructed geometry only. Test a small planar ground patch
// in game coordinates; vertical sprites, volumes and modified raster UI fail.
inline bool GroundQuad(const screen_depth::Point*p,const camera::Matrix&inverse,const std::array<float,3>&depth){
 if(!p||!depth[2])return false;
 std::array<std::array<double,3>,6>v{};
 double span2=0;
 for(unsigned i=0;i<6;++i){if(p[i].modified||p[i].w<=0)return false;
  const double clip[]={p[i].x,p[i].y,double(depth[0])*p[i].w+depth[1],p[i].w};double q[4]{};
  for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)q[r]+=inverse[c*4+r]*clip[c];
  if(!std::isfinite(q[3])||q[3]<=1e-8)return false;
  for(unsigned r=0;r<3;++r){v[i][r]=q[r]/q[3];if(!std::isfinite(v[i][r]))return false;}
  double d=0;for(unsigned r=0;r<3;++r)d+=(v[i][r]-v[0][r])*(v[i][r]-v[0][r]);span2=std::max(span2,d);
 }
 if(span2<1e-6||span2>1e6)return false;
 double a[3],b[3],n[3];for(unsigned r=0;r<3;++r){a[r]=v[1][r]-v[0][r];b[r]=v[2][r]-v[0][r];}
 n[0]=a[1]*b[2]-a[2]*b[1];n[1]=a[2]*b[0]-a[0]*b[2];n[2]=a[0]*b[1]-a[1]*b[0];
 const double length=std::sqrt(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]);
 if(length<span2*1e-5||std::abs(n[1])<length*.8)return false;
 for(const auto&q:v){double distance=0;for(unsigned r=0;r<3;++r)distance+=n[r]*(q[r]-v[0][r]);if(std::abs(distance)>length*std::max(.01,std::sqrt(span2)*.02))return false;}
 return true;
}
// Tiny raster separation, not GL_ALWAYS and not a geometric displacement.
// Only a proved ground decal uses this; exact source state is restored.
template<class Api>class DepthBias {
 Api*g;bool active;GLboolean enabled=false;GLint mask=0,func=0;GLfloat factor=0,units=0;
public:
 DepthBias(Api*a,bool eligible):g(a),active(eligible){if(!active)return;
  enabled=g->IsEnabled(GL_POLYGON_OFFSET_FILL);g->GetFloatv(GL_POLYGON_OFFSET_FACTOR,&factor);g->GetFloatv(GL_POLYGON_OFFSET_UNITS,&units);g->GetIntegerv(GL_DEPTH_WRITEMASK,&mask);g->GetIntegerv(GL_DEPTH_FUNC,&func);
  g->Enable(GL_POLYGON_OFFSET_FILL);g->PolygonOffset(-2,-32);g->DepthMask(GL_FALSE);g->DepthFunc(GL_LEQUAL);
 }
 ~DepthBias(){if(!active)return;g->PolygonOffset(factor,units);if(!enabled)g->Disable(GL_POLYGON_OFFSET_FILL);g->DepthMask(mask?GL_TRUE:GL_FALSE);g->DepthFunc(func);}
 DepthBias(const DepthBias&)=delete;DepthBias&operator=(const DepthBias&)=delete;
};
}
