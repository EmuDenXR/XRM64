#pragma once
#include <GL/glcorearb.h>
#include <cmath>
namespace rmgxr::viewport_depth {
// z/w = A + B/distance in a factored perspective, including translated views
// and the native world's uniform units/scale. Translation cancels in B.
inline bool Coefficients(const float*p,double&a,double&b){
 if(!p)return false;for(unsigned i=0;i<16;++i)if(!std::isfinite(p[i]))return false;
 double n=0,dot=0;for(unsigned c=0;c<3;++c){n+=double(p[c*4+3])*p[c*4+3];dot+=double(p[c*4+2])*p[c*4+3];}if(n<1e-16)return false;
 a=dot/n;b=(p[14]-a*p[15])/std::sqrt(n);return a>1&&a<4&&b<0&&std::isfinite(b);
}
inline bool Range(float scale,float trans,const float*source,const float*eye,float&nearValue,float&farValue){
 if(!std::isfinite(scale)||!std::isfinite(trans)||scale<=0||trans<=scale||scale+trans>1.00001f)return false;
 double as,bs,ae,be;if(!Coefficients(source,as,bs)||!Coefficients(eye,ae,be))return false;
 const double base=(double(scale)+trans)*.5,ratio=scale/base;
 // Convert the authored partition back to the common source depth metric,
 // then into THIS native eye's depth metric. A naive range copy loses the
 // source lens intercept and changes which bank wins near intersections.
 const double offset=(1-ratio)*(ae+1)*.5+(be*.5/bs)*(ratio*as+trans/base-as-1);
 const double end=offset+ratio;if(!std::isfinite(offset)||offset<0||end>1.000001||end<=offset)return false;
 nearValue=float(offset);farValue=float(end>1?1:end);return true;
}
template<class Api>struct Scope{
 Api*api;GLfloat previous[2]{};bool active=false;
 Scope(Api*g,bool eligible,float scale,float trans,const float*source,const float*eye):api(g){float n,f;if(!eligible||!Range(scale,trans,source,eye,n,f))return;api->GetFloatv(GL_DEPTH_RANGE,previous);api->DepthRange(n,f);active=true;}
 ~Scope(){if(active)api->DepthRange(previous[0],previous[1]);}
};
}
