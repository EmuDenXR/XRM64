#pragma once
#include "RMGXRSceneCameraLock.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
namespace rmgxr::dk64_camera_loop {
// Only exact known DK64 cartridge CRC and explicitly selected native normal/yaw.
inline constexpr uint64_t Us=0xec58eabfad7c7169ULL, Eu=0x11936d8c6f2c4b43ULL;
using camera::Matrix;
struct Sample{Matrix projection{},view{};};
class Detector {
 static constexpr unsigned Capacity=144;
 std::array<Sample,Capacity> history{},cycle{};
 unsigned count=0,length=0,next=0,misses=0,frames=0,rejected=0,activations=0;
 bool enabled=false,observed=false,matched=false;
 uint64_t rom=0; unsigned mode=0;
 Matrix raw{},stable{},correction{};
 // Two specific DK64 guest reset paths measured at distinct positions/headings.
 enum class ResetKind{None,Translation,Rotation};
 ResetKind signature=ResetKind::None;
 Matrix previousView{},previousKey{},previousBase{},signatureAnchor{},signatureTarget{},signatureCorrection{};
 std::array<float,3> previousDelta{};
 bool previousValid=false,previousDeltaValid=false,signatureMatched=false;
 unsigned signatureAge=0,signatureActivations=0;
 static float Angle(const Matrix&a,const Matrix&b){
  float dot=0;for(unsigned c=0;c<3;++c)for(unsigned r=0;r<3;++r)dot+=a[c*4+r]*b[c*4+r];
  return std::acos(std::clamp((dot-1.f)*.5f,-1.f,1.f));
 }
 static float Distance(const Matrix&a,const Matrix&b){
  auto x=camera_lock::InverseRigid(a),y=camera_lock::InverseRigid(b);
  return std::hypot(x[12]-y[12],x[13]-y[13],x[14]-y[14]);
 }
 // Relative displacement expressed in the previous source camera basis.
 static std::array<float,3> Step(const Matrix&a,const Matrix&b){
  const auto transform=camera::Multiply(a,camera_lock::InverseRigid(b));
  return {transform[12],transform[13],transform[14]};
 }
 static bool Around(float v,float center,float tolerance){return std::abs(v-center)<=tolerance;}
 ResetKind Snap(const Matrix&a,const Matrix&b,const std::array<float,3>&d)const{
  const float angle=Angle(a,b);
  // At two independently captured world headings the source camera moves
  // backwards 13.74-13.75 units in one guest update, following a -0.74 to
  // -0.80 unit drift. Pitch changes 0.1775 degrees, yaw almost zero.
  if(previousDeltaValid&&Around(previousDelta[0],0,.25f)&&Around(previousDelta[1],-.03f,.25f)&&
     Around(previousDelta[2],-.75f,.25f)&&Around(d[0],0,.30f)&&Around(d[1],.414f,.30f)&&
     Around(d[2],13.75f,.65f)&&angle<.012f)return ResetKind::Translation;
  // Other captured DK64 reset rotates 4.175 yaw / 4.438 pitch and jumps
  // in all three camera axes. The joint displacement+rotation fingerprint
  // is much narrower than a generic "large camera movement" heuristic.
  if(Around(d[0],5.45f,.75f)&&Around(d[1],-5.84f,.75f)&&Around(d[2],-6.34f,.75f)&&
     angle>.075f&&angle<.14f)return ResetKind::Rotation;
  return ResetKind::None;
 }
 bool FollowSignature(const Matrix&view,const std::array<float,3>&step)const{
  const auto fromAnchor=Step(signatureAnchor,view);
  const auto angle=Angle(signatureAnchor,view);
  const auto frameAngle=Angle(previousView,view);
  if(signatureAge>=23)return false; // observed source periods: 21 or 42 (two cycles)
  if(signature==ResetKind::Translation)
   return Around(fromAnchor[0],0,.6f)&&Around(fromAnchor[1],.2f,.9f)&&fromAnchor[2]>-2.f&&fromAnchor[2]<15.f&&
          angle<.018f&&Around(step[0],0,.25f)&&Around(step[1],0,.25f)&&step[2]>-1.35f&&step[2]<.25f&&frameAngle<.012f;
  return Distance(signatureAnchor,view)<13.f&&angle<.14f&&Distance(previousView,view)<1.6f&&frameAngle<.025f;
 }
 void ClearSignature(){signature=ResetKind::None;signatureMatched=false;previousValid=previousDeltaValid=false;signatureAge=0;}
 void ObserveSignature(const Matrix& key,const Matrix&view,const Matrix&base){
  signatureMatched=false;
  if(!previousValid){previousKey=key;previousView=view;previousBase=base;previousValid=true;return;}
  if(key==previousKey){
   if(signature!=ResetKind::None){signatureCorrection=camera::Multiply(signatureTarget,camera_lock::InverseRigid(view));signatureMatched=true;}
   return;
  }
  const auto step=Step(previousView,view);
  const auto reset=Snap(previousView,view,step);
  if(signature!=ResetKind::None){
   if(reset==signature&&Distance(signatureAnchor,previousView)<2.5f&&Angle(signatureAnchor,previousView)<.028f)signatureAge=0;
   else if(FollowSignature(view,step))++signatureAge;
   else{Report("signature-departure");signature=ResetKind::None;}
  }
  if(signature==ResetKind::None&&reset!=ResetKind::None){
   signature=reset;signatureAnchor=previousView;signatureTarget=length?stable:camera::Multiply(previousBase,previousView);signatureAge=0;
   ++signatureActivations;Report(reset==ResetKind::Translation?"signature-translation":"signature-rotation");
  }
  if(signature!=ResetKind::None){
   signatureCorrection=camera::Multiply(signatureTarget,camera_lock::InverseRigid(view));signatureMatched=true;
  }
  previousKey=key;previousView=view;previousBase=base;previousDelta=step;previousDeltaValid=true;
 }
 bool SmallLoop(unsigned start,unsigned size)const{
  bool snap=false;
  for(unsigned j=0;j<size;++j){
   const auto& a=history[start+j].view;
   const auto& b=history[start+(j+1)%size].view;
   if(Angle(a,history[start].view)>.22f||Distance(a,history[start].view)>35.f)return false;
   // Captured candidate R1 failed at a repeat with 0.18 degree rotation but 13.8 units translation.
   if(Angle(a,b)>.035f||Distance(a,b)>5.f)snap=true;
  }
  return snap;
 }
 void ClearHistory(){count=length=next=0;matched=false;}
 void Report(const char*event)const{
  const char*path=std::getenv("XRM64_DK64_CAMERA_LOOP_LOG");
  if(!path||!path[0])return;
  if(auto*f=std::fopen(path,"a")){
   std::fprintf(f,"%s rom=%016llx mode=%u enabled=%u frames=%u history=%u cycle=%u rejected=%u activations=%u misses=%u signature=%u signatureActivations=%u\n",event,(unsigned long long)rom,mode,unsigned(enabled),frames,count,length,rejected,activations,misses,unsigned(signature),signatureActivations);std::fclose(f);
  }
 }
public:
 void Reset(){ClearHistory();ClearSignature();signatureActivations=0;observed=false;enabled=false;rom=0;mode=0;misses=frames=rejected=activations=0;}
 void Policy(uint64_t r,unsigned m,bool requested){
  const bool active=requested&&(r==Us||r==Eu)&&(m==0||m==camera_lock::FollowYaw);
  if(active!=enabled||r!=rom||m!=mode){Reset();enabled=active;rom=r;mode=m;if(requested)Report("policy");}
 }
 bool Enabled()const{return enabled;}
 bool Locked()const{return enabled&&(length!=0||signature!=ResetKind::None);}
 bool Observe(const float*p,const Matrix&base){
  if(!enabled)return false;
  Matrix key;std::copy_n(p,16,key.begin());
  // At most one accepted primary source camera per rendered frame.
  if(observed)return key==raw&&(matched||signatureMatched);
  observed=true;raw=key;matched=false;misses=0;++frames;if(frames==1||frames%120==0)Report("primary");
  Matrix view;
  if(!camera_lock::ProjectionView(p,view)){if(rejected++<5)Report("decode-reject");ClearHistory();ClearSignature();return false;}
  ObserveSignature(key,view,base);
  if(length){
   if(key==cycle[(next+length-1)%length].projection||key==cycle[next].projection){
    if(key==cycle[next].projection)next=(next+1)%length;
    correction=camera::Multiply(stable,camera_lock::InverseRigid(view));
    return matched=true;
   }
   // A real new pose or scene cuts the exact replay immediately.
   Report("departure");ClearHistory();
  }
  if(count&&key==history[count-1].projection)return signatureMatched;
  if(count==Capacity){std::move(history.begin()+1,history.end(),history.begin());--count;}
  history[count++]={key,view};
  // At least three distinct exact consecutive recurring matrices.
  if(count<9)return signatureMatched;
  const unsigned end=count-3;
  for(unsigned start=0;start+5<=end;++start){
   if(history[start].projection!=history[end].projection||
      history[start+1].projection!=history[end+1].projection||
      history[start+2].projection!=history[end+2].projection)continue;
   const unsigned size=end-start;
   if(size>120||!SmallLoop(start,size)){if(rejected++<5)Report("recurrence-rejected");continue;}
   std::copy_n(history.begin()+start,size,cycle.begin());
   length=size;next=3%length;++activations;Report("activated");
   stable=signatureMatched?signatureTarget:camera::Multiply(base,view);
   correction=camera::Multiply(stable,camera_lock::InverseRigid(view));
   return matched=true;
  }
  return signatureMatched;
 }
 Matrix CorrectionFor(const float*p,const Matrix&base)const{
  if(!enabled||!std::equal(raw.begin(),raw.end(),p))return base;
  if(signatureMatched)return signatureCorrection;
  if(!matched)return base;
  return correction;
 }
 void EndFrame(bool sourceDraws){
  if(enabled&&sourceDraws&&!observed&&++misses>=3){if(length||signature!=ResetKind::None)Report("no-primary-release");ClearHistory();ClearSignature();}
  observed=matched=signatureMatched=false;
 }
};
}
