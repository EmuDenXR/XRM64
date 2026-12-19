#pragma once
#include "RMGXRNativeCameraMath.h"
#include "RMGXRCameraModes.h"
#include "RMGXRCameraProjectionFactor.h"
#include <array>
#include <cstdint>
#include <cstring>
namespace rmgxr::camera_lock {
using camera::Matrix;
inline constexpr std::uint64_t Sm64Us=0x635a2bff8b022326ULL,Sm64Eu=0xa03cf036bcc1c5d2ULL;
// Same US action and layout checks as the SM64 stage worker. Read only
// native words from this known revision, never follow guest pointers.
inline std::uint32_t MarioAction(std::uint64_t rom,const std::uint8_t* ram,std::uint32_t bytes){
 if(rom!=Sm64Us||!ram||bytes<0x33b180)return 0;
 auto word=[ram](unsigned offset){
  std::uint32_t value;
  std::memcpy(&value,ram+offset,sizeof value);
  return value;
 };
 return word(0x32d93c)==0x8033b170&&word(0x32d5e4)==0x8033af90?word(0x33b17c):0;
}
inline bool MarioDialogue(std::uint64_t rom,const std::uint8_t* ram,std::uint32_t bytes){
 return MarioAction(rom,ram,bytes)==0x20001306;
}
// In steep views rotating about the eye can send Mario off screen. Pivot
// about Lakitu's live focus if both points match this exact render pass.
struct MarioFocus {
 std::array<float,3> target{},eye{};
 bool available=false;
 float Distance(const Matrix& view)const{
  if(!available)return 0;
  auto axis=[&](unsigned i,const auto& p){
   return view[i]*p[0]+view[4+i]*p[1]+view[8+i]*p[2]+view[12+i];
  };
  for(unsigned i=0;i<3;++i)if(std::abs(axis(i,eye))>2.f)return 0;
  if(std::abs(axis(0,target))>2.f||std::abs(axis(1,target))>2.f)return 0;
  const float distance=-axis(2,target);
  return distance>1.f&&distance<32768.f?distance:0.f;
 }
};
inline MarioFocus ReadMarioFocus(std::uint64_t rom,const std::uint8_t* ram,std::uint32_t bytes){
 if(bytes<0x33c730||!MarioAction(rom,ram,bytes))return {};
 MarioFocus focus;
 std::memcpy(focus.target.data(),ram+0x33c718,3*sizeof(float));
 std::memcpy(focus.eye.data(),ram+0x33c724,3*sizeof(float));
 for(unsigned i=0;i<3;++i){
  if(!std::isfinite(focus.eye[i])||!std::isfinite(focus.target[i]))return {};
 }
 focus.available=true;
 return focus;
}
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
// The view matrix stores the camera's right, up and back axes in rows.
// Keep the starting pitch for framing, remove roll, and follow the live
// heading about world Y. No Euler differences or wrap at +/- pi.
inline Matrix YawCorrection(const Matrix& initial,const Matrix& live,float distance){
 float x=live[2],z=live[10];
 float horizontal=std::hypot(x,z);
 if(horizontal<.01f){
  // Looking straight up or down, only the right axis gives a heading.
  x=-live[8];z=live[0];horizontal=std::hypot(x,z);
 }
 if(horizontal<1.e-6f)return Identity();
 x/=horizontal;z/=horizontal;
 const float pitch=std::atan2(initial[6],std::hypot(initial[2],initial[10]));
 const float s=std::sin(pitch),c=std::cos(pitch);
 Matrix target=Identity();
 target[0]=z;    target[4]=0;target[8]=-x;
 target[1]=-s*x; target[5]=c;target[9]=-s*z;
 target[2]=c*x;  target[6]=s;target[10]=c*z;
 // Cancel the rigid rotation about (0,0,-distance) in game view space.
 // Unknown game layouts and unrelated passes keep their live eye point.
 auto rotation=live;
 rotation[12]=rotation[13]=rotation[14]=0;
 auto delta=camera::Multiply(target,InverseRigid(rotation));
 delta[12]=distance*delta[8];
 delta[13]=distance*delta[9];
 delta[14]=distance*(delta[10]-1.f);
 return delta;
}

// Opt-in root-camera experiment. Learn that the first unit rigid root matrix
// dominates the main 3D pass; never subtract each object's own model transform.
class Tracker {
 struct Vote{Matrix pose{};unsigned count=0;};std::array<Vote,32>votes{};
 unsigned used=0,total=0,mode=0;bool trusted=false,referenceValid=false,currentValid=false,publishedInput=false,inputRecoveryPending=false;float publishedYaw=0;Matrix reference{},current{},publishedReference{},publishedCurrent{},presentedView{};bool presentedViewValid=false;
 Matrix explorationReference{};bool explorationReferenceValid=false,battleScene=false;
 bool marioCameraLock=false;
 Matrix yawCorrection{};
 MarioFocus focus{};
 enum class Start { Learning, Dialogue, Playing };
 Start start=Start::Learning;
 bool confirmedView=false;
 unsigned matchingBasis=0;
 bool DominantRoot()const{
  if(!used||votes[0].count<6)return false;
  const unsigned root=votes[0].count;
  unsigned other=0,accounted=root;
  for(unsigned i=1;i<used;++i){
   other=std::max(other,votes[i].count);
   accounted+=votes[i].count;
  }
  if(root<=other*2)return false;
  if(root*2>=total)return true;
  // SM64 draws large parts of Whomp's Fortress with the same view axes
  // but different local origins. Use that agreement only as corroboration.
  // Keep the first full pose, and treat untracked votes as a possible rival.
  return marioCameraLock&&root*3>=total&&matchingBasis*10>=total*9&&root>2*(total-accounted);
 }
public:
 void SetBattleScene(bool battle){
  if(battle==battleScene)return;
  if(battle){explorationReference=reference;explorationReferenceValid=referenceValid;referenceValid=false;}
  else {reference=explorationReference;referenceValid=explorationReferenceValid;}
  battleScene=battle;
  used=total=matchingBasis=0;confirmedView=false;trusted=!battle&&referenceValid;currentValid=publishedInput=presentedViewValid=false;
 }
 void Policy(unsigned next,std::uint64_t rom=0,bool dialogue=false,MarioFocus nextFocus={}){
  // All three modes use the same camera root.
  if(next>2&&next!=FollowYaw)next=0;
  const bool mario=next&&(rom==Sm64Us||rom==Sm64Eu);
  // An opening dialogue can start with the camera pointing up at the boss.
  // Reacquire once when control returns. Later dialogue must not move the lock.
  const bool leavingIntro=start==Start::Dialogue&&!dialogue;
  if(next!=mode||mario!=marioCameraLock||leavingIntro){*this={};mode=next;marioCameraLock=mario;}
  if(mode==FollowYaw&&!total)focus=rom==Sm64Us?nextFocus:MarioFocus{};
  if((mode==1||mode==FollowYaw)&&rom==Sm64Us&&dialogue&&start==Start::Learning)start=Start::Dialogue;
 }
 void Reset(){*this={};}
 void ResetInput(){publishedInput=false;publishedYaw=0;inputRecoveryPending=true;}
 bool Enabled()const{return mode!=0;}
 bool WantsDisplayListView()const{return marioCameraLock&&!total;}
 void ObserveDisplayListView(const float*p){
  if(!WantsDisplayListView())return;
  Observe(p);
  confirmedView=total!=0;
 }
 void Observe(const float*p){if(!mode||confirmedView)return;Matrix m;if(!Rigid(p,m))return;
  if(!total){
   current=m;currentValid=trusted;
   if(mode==FollowYaw&&Active())yawCorrection=YawCorrection(reference,current,focus.Distance(current));
  }
  // Count before bucketing so translated instances beyond the 32 slots
  // still contribute to rotation confidence.
  if(marioCameraLock&&std::equal(current.begin(),current.begin()+12,m.begin(),
     [](float a,float b){return std::abs(a-b)<=.001f;}))++matchingBasis;
  ++total;for(unsigned i=0;i<used;++i){bool same=true;for(unsigned j=0;j<16;++j)if(std::abs(votes[i].pose[j]-m[j])>(j>=12?.1f:.001f)){same=false;break;}if(same){++votes[i].count;return;}}
  if(used<votes.size())votes[used++]={m,1};
 }
 Matrix Correction()const{
  if(!mode||!currentValid||!referenceValid)return Identity();
  if(mode==FollowYaw)return yawCorrection;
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
  trusted=confirmedView||DominantRoot();
  publishedInput=trusted&&Active()&&!inputRecoveryPending;inputRecoveryPending=false;
  if(publishedInput&&start==Start::Learning)start=Start::Playing;
  if(publishedInput){
   publishedCurrent=current;
   // Stick mapping must follow the displayed heading, not the initial yaw.
   publishedReference=mode==FollowYaw?camera::Multiply(yawCorrection,current):reference;
   publishedYaw=std::remainder(std::atan2(current[8],current[0])-std::atan2(publishedReference[8],publishedReference[0]),6.28318530718f);
   publishedInput=std::isfinite(publishedYaw);
  }
  // If the lock was still learning during this frame, the renderer used
  // the uncorrected camera. Publish that basis for matching dialogue.
  presentedViewValid=Active()||trusted;
  if(presentedViewValid)presentedView=Active()?reference:votes[0].pose;
  if(trusted&&!referenceValid){reference=votes[0].pose;referenceValid=true;}
  used=total=matchingBasis=0;currentValid=confirmedView=false;
 }
};
}
