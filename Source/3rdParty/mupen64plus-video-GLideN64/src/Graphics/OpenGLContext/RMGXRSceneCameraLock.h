#pragma once
#include "RMGXRNativeCameraMath.h"
#include "RMGXRCameraProjectionFactor.h"
#include <array>
namespace rmgxr::camera_lock {
using camera::Matrix;
inline Matrix Identity(){Matrix m{};m[0]=m[5]=m[10]=m[15]=1;return m;}
inline Matrix InverseRigid(const Matrix&m){auto v=Identity();for(int c=0;c<3;++c)for(int r=0;r<3;++r)v[c*4+r]=m[r*4+c];for(int r=0;r<3;++r)v[12+r]=-(v[r]*m[12]+v[4+r]*m[13]+v[8+r]*m[14]);return v;}
inline bool Rigid(const float*p,Matrix&out){
 for(unsigned i=0;i<16;++i)if(!std::isfinite(p[i]))return false;
 if(std::abs(p[3])+std::abs(p[7])+std::abs(p[11])+std::abs(p[15]-1)>.001f)return false;
 for(int c=0;c<3;++c){float n=0;for(int r=0;r<3;++r)n+=p[c*4+r]*p[c*4+r];if(std::abs(n-1)>.02f)return false;}
 for(int a=0;a<3;++a)for(int b=a+1;b<3;++b){float dot=0;for(int r=0;r<3;++r)dot+=p[a*4+r]*p[b*4+r];if(std::abs(dot)>.01f)return false;}
 const float det=p[0]*(p[5]*p[10]-p[9]*p[6])-p[4]*(p[1]*p[10]-p[9]*p[2])+p[8]*(p[1]*p[6]-p[5]*p[2]);if(det<.98f||det>1.02f)return false;
 std::copy(p,p+16,out.begin());return true;
}
inline bool ProjectionView(const float*projection,Matrix&view){
 Matrix inverse;if(camera::InversePerspective(projection,inverse))return false; // ordinary lens: use root model-view
 if(!camera::InverseCameraProjection(projection,inverse,true))return false;
 Matrix p;std::copy(projection,projection+16,p.begin());const auto decoded=camera::Multiply(inverse,p);
 return Rigid(decoded.data(),view);
}

// Forced matrix commands can place P*V in the combined slot while the
// projection slot is empty and the modelview is identity. The lens solver
// also accepts uniformly scaled products, so require a unit W row first.
inline bool ForcedView(const float*combined,Matrix&view){
 const float w2=combined[3]*combined[3]+combined[7]*combined[7]+combined[11]*combined[11];
 if(!std::isfinite(w2)||std::abs(w2-1.f)>.001f)return false;
 return ProjectionView(combined,view);
}
// Opt-in root-camera experiment. Learn that the first unit rigid root matrix
// dominates the main 3D pass; never subtract each object's own model transform.
class Tracker {
 struct Vote{Matrix pose{};unsigned count=0;};std::array<Vote,32>votes{};
 unsigned used=0,total=0,mode=0;bool trusted=false,referenceValid=false,currentValid=false,publishedInput=false,inputRecoveryPending=false;float publishedYaw=0;Matrix reference{},current{},publishedReference{},publishedCurrent{},presentedView{};bool presentedViewValid=false;
 Matrix explorationReference{};bool explorationReferenceValid=false,battleScene=false;
public:
 void SetBattleScene(bool battle){
  if(battle==battleScene)return;
  if(battle){explorationReference=reference;explorationReferenceValid=referenceValid;referenceValid=false;}
  else {reference=explorationReference;referenceValid=explorationReferenceValid;}
  battleScene=battle;
  used=total=0;trusted=!battle&&referenceValid;currentValid=publishedInput=presentedViewValid=false;
 }
 void Policy(unsigned next){if(next!=mode){*this={};mode=next<=2?next:0;}}
 void Reset(){*this={};}
 void ResetInput(){publishedInput=false;publishedYaw=0;inputRecoveryPending=true;}
 bool Enabled()const{return mode!=0;}
 void Observe(const float*p){if(!mode)return;Matrix m;if(!Rigid(p,m))return;
  if(!total){current=m;currentValid=trusted;}
  ++total;for(unsigned i=0;i<used;++i){bool same=true;for(unsigned j=0;j<16;++j)if(std::abs(votes[i].pose[j]-m[j])>(j>=12?.1f:.001f)){same=false;break;}if(same){++votes[i].count;return;}}
  if(used<votes.size())votes[used++]={m,1};
 }
 Matrix Correction()const{
  if(!mode||!currentValid||!referenceValid)return Identity();
  auto a=reference,b=current;if(mode==1)a[12]=a[13]=a[14]=b[12]=b[13]=b[14]=0;
  return camera::Multiply(a,InverseRigid(b));
 }
 bool Active()const{return mode&&currentValid&&referenceValid;}
 bool FixedPositionView(Matrix& view)const{
  if(mode!=2||!presentedViewValid)return false;
  view=presentedView;
  return true;
 }
 bool InputYaw(float&out)const{out=publishedYaw;return mode&&publishedInput;}
 bool InputFrame(float*c,float*r)const{if(!mode||!publishedInput||!c||!r)return false;std::copy(publishedCurrent.begin(),publishedCurrent.end(),c);std::copy(publishedReference.begin(),publishedReference.end(),r);return true;}
 void EndFrame(){
  if(!total)return;
  unsigned other=0;for(unsigned i=1;i<used;++i)other=std::max(other,votes[i].count);
  trusted=used&&votes[0].count>=6&&votes[0].count>other*2&&votes[0].count*2>=total;
  publishedInput=trusted&&Active()&&!inputRecoveryPending;inputRecoveryPending=false;
  if(publishedInput){publishedCurrent=current;publishedReference=reference;publishedYaw=std::remainder(std::atan2(current[8],current[0])-std::atan2(reference[8],reference[0]),6.28318530718f);publishedInput=std::isfinite(publishedYaw);}
  // If the lock was still learning during this frame, the renderer used
  // the uncorrected camera. Publish that basis for matching dialogue.
  presentedViewValid=Active()||trusted;
  if(presentedViewValid)presentedView=Active()?reference:votes[0].pose;
  if(trusted&&!referenceValid){reference=votes[0].pose;referenceValid=true;}
  used=total=0;currentValid=false;
 }
};
}
