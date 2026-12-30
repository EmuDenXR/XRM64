#pragma once
#include "RMGXRCameraBackdrop.h"
#include <cstdint>
#include "RMGXRNativeCameraMath.h"
#include "RMGXRCameraProjectionFactor.h"
#include "RMGXRCylindricalSky.h"
namespace rmgxr::environment_mesh {
// A symmetric cinematic crop is only viewport evidence. Its caller must also
// prove rigid camera-origin cancellation before admitting any environment.
inline bool CinematicCrop(unsigned width,unsigned height,const float*scale,const float*centre,const std::array<float,4>&clip){
 if(width<64||height<64||!scale||!centre)return false;
 for(unsigned a=0;a<2;++a){const float half=(a?height:width)*.5f;if(!std::isfinite(scale[a])||!std::isfinite(centre[a])||std::abs(scale[a]-half)>1||std::abs(centre[a]-half)>1)return false;}
 for(float v:clip)if(!std::isfinite(v))return false;
 return clip[0]>=0&&clip[1]>1&&clip[2]<=width&&clip[3]<height-1&&clip[2]-clip[0]+1>=width*.9f&&clip[3]-clip[1]>=height*.5f&&std::abs(clip[0]+clip[2]-width)<=1&&std::abs(clip[1]+clip[3]-height)<=1;
}
// Full-width source viewport with its own matching, symmetric scissor.
// The raster can be shorter than the logical display used for 2D panels.
inline bool CenteredRaster(unsigned width,unsigned height,const float*scale,const float*centre,const std::array<float,4>&clip){
 if(width<64||height<64||!scale||!centre)return false;
 for(float v:clip)if(!std::isfinite(v))return false;
 return std::abs(2*scale[0]-width)<=1&&std::abs(2*centre[0]-width)<=1&&std::abs(2*centre[1]-height)<=1&&
  clip[0]==0&&clip[2]==width&&clip[1]>=0&&clip[3]<=height&&std::abs(clip[1]+clip[3]-height)<=1&&
  clip[3]-clip[1]>=height*.5f&&std::abs(2*scale[1]-(clip[3]-clip[1]))<=1;
}
// Recognize a rigid image-plane roll, not a general world-object transform.
// De-rolling both clip coordinates and viewing rays preserves a tiled sky's
// rectangular source domain and its actual camera-bank orientation.
inline bool PlanarRoll(const float*p,const float*c,std::array<float,2>&roll){
 float peak=1;for(unsigned i=0;i<16;++i){if(!std::isfinite(p[i])||!std::isfinite(c[i]))return false;peak=std::max(peak,std::abs(p[i]));}
 const float eps=peak*.00002f;
 if(p[0]<=eps||p[5]<=eps||std::abs(p[11]+1)>eps||p[14]>=-eps||c[15]<=.001f)return false;
 for(unsigned i:{1U,2U,3U,4U,6U,7U,8U,9U,12U,13U,15U})if(std::abs(p[i])>eps)return false;
 const float cosine=c[0]/p[0],sine=c[1]/p[5],length=std::hypot(cosine,sine);
 if(!std::isfinite(length)||std::abs(length-1)>.00004f)return false;
 camera::Matrix rotation{};rotation[0]=rotation[5]=cosine/length;rotation[1]=sine/length;rotation[4]=-sine/length;rotation[10]=rotation[15]=1;
 camera::Matrix projection;std::copy(p,p+16,projection.begin());const auto expected=camera::Multiply(projection,rotation);
 for(unsigned i=0;i<12;++i)if(std::abs(expected[i]-c[i])>eps)return false;
 roll={rotation[0],rotation[1]};return true;
}
inline std::array<float,2> UnrollPoint(float x,float y,const float*p,const std::array<float,2>&roll){
 if(roll[0]==1&&roll[1]==0)return {x,y};
 return {roll[0]*x+roll[1]*(p[0]/p[5])*y,-roll[1]*(p[5]/p[0])*x+roll[0]*y};
}
// A rigid sky model can cancel a translated game camera in the combined
// matrix. Allow only numerical residue close to the camera origin, bounded
// both by fixed-point cancellation error and a small fraction of near clip.
inline bool CameraCancelled(const camera::Matrix&projection,const camera::Matrix&combined,const camera::Matrix&inverseLens,bool fixedPointTranslation=false){
 for(float v:projection)if(!std::isfinite(v))return false;for(float v:combined)if(!std::isfinite(v))return false;for(float v:inverseLens)if(!std::isfinite(v))return false;
 const auto view=camera::Multiply(inverseLens,combined),sourceView=camera::Multiply(inverseLens,projection);
 float lengths[3]{};for(unsigned c=0;c<3;++c)for(unsigned r=0;r<3;++r)lengths[c]+=view[c*4+r]*view[c*4+r];
 const float scale=std::sqrt((lengths[0]+lengths[1]+lengths[2])/3);if(!std::isfinite(scale)||scale<1e-8f)return false;
 for(unsigned c=0;c<3;++c){if(std::abs(view[c*4+3])>.01f*scale||std::abs(lengths[c]-scale*scale)>.02f*scale*scale)return false;for(unsigned d=0;d<c;++d){float dot=0;for(unsigned r=0;r<3;++r)dot+=view[c*4+r]*view[d*4+r];if(std::abs(dot)>.02f*scale*scale)return false;}}
 if(std::abs(sourceView[15]-1)>.01f)return false;
 float centre2=0,source2=0;for(unsigned i=12;i<15;++i){centre2+=view[i]*view[i];source2+=sourceView[i]*sourceView[i];}
 const float centre=std::sqrt(centre2),source=std::sqrt(source2),nearW=-inverseLens[11]+inverseLens[15];
 if(!std::isfinite(centre)||!std::isfinite(source)||std::abs(nearW)<1e-8f||source<=100*std::max(centre,1e-8f))return false;
 const float nearDistance=std::abs((-inverseLens[10]+inverseLens[14])/nearW);
 // Fixed-point translation cancellation affects both Euclidean position and
 // the reconstructed homogeneous component. Express both residuals in game
 // units using the same camera-distance error bound, capped by near clip.
 // A fixed 1% homogeneous test incorrectly rejects valid distant cameras.
 const float error=source*.00003f+scale*.00001f;
 float tolerance=std::min(error,nearDistance*.125f);
 // Tooie's sky translates by the camera position without changing the basis.
 // A 16.16 error in clip W doubles in view space at lens scale 0.5.
 // Bound the original X/Y/W error as well as the recovered near-plane error.
 if(fixedPointTranslation&&centre>tolerance&&std::equal(projection.begin(),projection.begin()+12,combined.begin())){
  const float x=combined[12],y=combined[13],w=combined[15];
  if(x*x+y*y+w*w<=error*error)
   tolerance=std::min(error*std::min(2.f,std::abs(inverseLens[14])),nearDistance*.125f);
 }
 const float homogeneousTolerance=std::min(.05f,std::max(.01f,tolerance*std::abs(inverseLens[11])));
 return std::isfinite(tolerance)&&tolerance>0&&centre<=tolerance&&std::abs(view[15]-1)<=homogeneousTolerance;
}
// A confirmed angular sky may rotate its detail model around the same origin.
// Both factored views must remain unit-rigid and at the camera origin. This
// proof cannot seed a group; the tracker still requires the same projection/target.
inline bool CenteredRotation(const camera::Matrix&p,const camera::Matrix&c,const camera::Matrix&inverse){
 const auto source=camera::Multiply(inverse,p),detail=camera::Multiply(inverse,c);
 const float nearW=-inverse[11]+inverse[15];if(!std::isfinite(nearW)||std::abs(nearW)<1e-8f)return false;
 const float nearDistance=std::abs((-inverse[10]+inverse[14])/nearW);
 if(!std::isfinite(nearDistance)||nearDistance<=0)return false;
 for(const auto*view:{&source,&detail}){
  for(float v:*view)if(!std::isfinite(v))return false;
  if(std::abs((*view)[15]-1)>.001f)return false;
  float centre2=0;for(unsigned i=12;i<15;++i)centre2+=(*view)[i]*(*view)[i];
  if(std::sqrt(centre2)>nearDistance*.0003f)return false;
  for(unsigned col=0;col<3;++col){
   if(std::abs((*view)[col*4+3])>.001f)return false;
   for(unsigned other=0;other<=col;++other){float dot=0;for(unsigned r=0;r<3;++r)dot+=(*view)[col*4+r]*(*view)[other*4+r];
    if(std::abs(dot-(col==other?1.f:0.f))>.002f)return false;}
  }
 }
 const auto determinant=[](const camera::Matrix&m){return m[0]*(m[5]*m[10]-m[9]*m[6])-m[4]*(m[1]*m[10]-m[9]*m[2])+m[8]*(m[1]*m[6]-m[5]*m[2]);};
 return determinant(source)*determinant(detail)>.99f;
}
// DMA sky banks may contain a uniformly scaled perspective. Its angular
// lens is safe only for a proven origin-centred environment, never world units.
inline bool CenteredDmaLens(const camera::Matrix&combined,camera::Matrix&inverse){
 if(!camera::InverseCameraProjection(combined.data(),inverse,true))return false;
 const auto view=camera::Multiply(inverse,combined);float centre2=0;
 for(float v:view)if(!std::isfinite(v))return false;
 for(unsigned c=0;c<3;++c)if(std::abs(view[c*4+3])>.01f)return false;
 if(std::abs(view[15]-1)>.01f)return false;
 for(unsigned i=12;i<15;++i)centre2+=view[i]*view[i];
 const float nearW=-inverse[11]+inverse[15];if(std::abs(nearW)<1e-8f)return false;
 const float nearDistance=std::abs((-inverse[10]+inverse[14])/nearW);
 return std::isfinite(nearDistance)&&nearDistance>0&&std::sqrt(centre2)<=nearDistance*.0003f;
}
struct Evidence {
 bool admissible=false,beforeWorld=false,opaque=false,cameraCancelled=false,dmaCentered=false,fixedDepth=false,canvas=false,translatedCanvas=false;unsigned references=0,target=0;uint64_t material=0;
 float minW=0,maxW=0,ndcDepth=0;std::array<float,4> bounds{};std::array<float,2>roll{1,0};camera::Matrix projection{};
};
class Tracker {
 bool open=false,closed=false,fixedDepth=false,canvas=false,translatedCanvas=false;std::array<float,4> bounds{};std::array<float,2>roll{1,0};float ndcDepth=0,canvasW=0;unsigned target=0;uint64_t material=0;camera::Matrix projection{};
public:
 void Reset(){open=closed=fixedDepth=canvas=translatedCanvas=false;bounds={};roll={1,0};ndcDepth=canvasW=0;target=0;material=0;projection={};}
 bool Canvas()const{return open&&canvas;}
 bool AngularOpen()const{return open&&!fixedDepth&&!canvas&&!translatedCanvas;}
 const std::array<float,4>&Bounds()const{return bounds;}
 bool Observe(const Evidence&e){
  if(closed)return false;
  if(!e.admissible){if(open){open=false;closed=true;}return false;}
  float peak=1;for(float v:e.projection){if(!std::isfinite(v)){if(open){open=false;closed=true;}return false;}peak=std::max(peak,std::abs(v));}
  const float eps=peak*.00002f;
  if(!e.cameraCancelled&&!e.dmaCentered&&(std::abs(e.projection[12])>eps||std::abs(e.projection[13])>eps||std::abs(e.projection[15])>eps||e.projection[14]>=-eps)){if(open){open=false;closed=true;}return false;}
  if(open){bool same=target==e.target&&(!fixedDepth||(e.fixedDepth&&std::abs(ndcDepth-e.ndcDepth)<=.00002f));for(unsigned i=0;i<16;++i)same&=std::abs(projection[i]-e.projection[i])<=eps;if(canvas)same&=e.maxW-e.minW<=std::max(1.f,e.maxW)*.00002f&&std::abs(e.minW-canvasW)<=std::max(1.f,canvasW)*.00002f;
  if(translatedCanvas){
   for(unsigned i=0;i<2;++i)same&=std::abs(roll[i]-e.roll[i])<.00002f;
   const float period=bounds[1]-bounds[0],shift=(e.bounds[0]-bounds[0])/period;
   same&=e.translatedCanvas&&e.opaque&&material==e.material&&std::abs((e.bounds[1]-e.bounds[0])-period)<.001f&&std::abs(e.bounds[2]-bounds[2])<.001f&&std::abs(e.bounds[3]-bounds[3])<.001f&&std::abs(shift-std::round(shift))<.001f&&std::abs(shift)<=4;
  }else if(canvas)for(unsigned axis=0;axis<2;++axis)same&=e.bounds[axis*2]>=bounds[axis*2]-.001f&&e.bounds[axis*2+1]<=bounds[axis*2+1]+.001f;if(!same){open=false;closed=true;}return same;}
  // Seed from an enclosing camera mesh, proven cancelled camera, or a textured
  // far fixed-depth canvas. The last class retains its depth proof for the group.
  // A scrolling repeat may be the first submitted tile while wholly left or
  // right of the view axis. Keep the seed within one proven tile period of
  // centre; do not require that particular copy to straddle x=0.
  if(e.translatedCanvas){const float period=e.bounds[1]-e.bounds[0],centre=(e.bounds[0]+e.bounds[1])*.5f;
   // Pitch can put a visible tile wholly above/below the centre axis. Require
   // overlap with the original raster, not coverage of that single axis.
   if(!(period>0&&std::abs(centre)<=period*1.00002f&&e.bounds[2]<1&&e.bounds[3]>-1))return false;
  }
  if(!e.beforeWorld||e.references<3||(e.fixedDepth?(e.references<6||e.minW<=.001f):e.dmaCentered?!e.opaque:(!e.cameraCancelled&&(!e.opaque||e.references<12||!std::isfinite(e.minW)||!std::isfinite(e.maxW)||e.minW>=-.001f||e.maxW<=.001f))))return false;
  open=true;canvas=e.canvas;translatedCanvas=e.translatedCanvas;material=e.material;canvasW=e.minW;bounds=e.bounds;roll=e.roll;fixedDepth=e.fixedDepth;ndcDepth=e.ndcDepth;target=e.target;projection=e.projection;return true;
 }
};
// A finite dome must follow the world's placement even at miniature scales.
// Its no-depth triangles carry a quantized Z. Inverting it to recover a
// homogeneous 1 amplifies the error by the world offset. Supply that 1 in
// the unused Z slot and invert X/Y/W only, recentering the model origin.
// Keep the sky behind the terrain regardless of the dome's physical radius.
inline bool FiniteSky(const camera::Matrix&lens,const float*combined,const camera::Matrix&eye,camera::Matrix&out){
 if(!combined||lens[8]!=0||lens[9]!=0||lens[10]!=0)return false;
 auto view=lens;
 for(unsigned r=0;r<3;++r)
  view[8+r]=-(lens[r]*combined[12]+lens[4+r]*combined[13]+lens[12+r]*combined[15]);
 view[3]=view[7]=view[15]=0;view[11]=1;
 out=camera::Multiply(eye,view);
 for(unsigned c=0;c<4;++c)out[c*4+2]=out[c*4+3]*.9999f;
 for(float v:out)if(!std::isfinite(v))return false;
 return true;
}
// Recover camera-space directions while removing homogeneous translation.
// Pin depth inside the far plane; preserve original source color/UV/alpha.
inline bool RotationOnly(const camera::Matrix&inverseLens,const camera::Matrix&eye,camera::Matrix&out){
 for(float v:inverseLens)if(!std::isfinite(v))return false;for(float v:eye)if(!std::isfinite(v))return false;
 auto rays=inverseLens;for(unsigned c=0;c<4;++c)rays[c*4+3]=0;
 out=camera::Multiply(eye,rays);for(unsigned c=0;c<4;++c)out[c*4+2]=out[c*4+3]*.9999f;
 for(float v:out)if(!std::isfinite(v))return false;return true;
}
}
