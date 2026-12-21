#pragma once
#include "RMGXRNativeCameraMath.h"
#include "RMGXRCameraModes.h"
#include "RMGXRTabletopShot.h"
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

// Interactive can use reflected game coordinates. Move the reflection to
// a fixed world axis so it cancels in ref * inverse(live). Never reflect
// the actual geometry or accept a reflected matrix as a rigid transform.
inline bool ProperView(Matrix m,Matrix& out){
 if(Rigid(m.data(),out))return true;
 for(int i=8;i<11;++i)m[i]=-m[i];
 return Rigid(m.data(),out);
}
inline bool BakedView(const float* p,Matrix& out,bool requireUnit=false){
 if(requireUnit&&std::abs(std::hypot(p[3],p[7],p[11])-1.f)>camera::EncodedCameraBasisTolerance)return false;
 Matrix inverse,combined;
 if(camera::InversePerspective(p,inverse)||!camera::InverseCameraProjection(p,inverse,true))return false;
 std::copy_n(p,16,combined.begin());
 return ProperView(camera::Multiply(inverse,combined),out);
}

// Some engines render a continuous floor as consecutive elongated strips.
// Only take its orientation when both depth-tested strips have the same
// axes and their centres are separated along the strip axis. Their origin
// scrolls and is never a fixed camera position.
struct SurfacePair {
 Matrix prior{},pose{};
 bool have=false,valid=false,ambiguous=false;
 void Add(const float* p){
  const float scale=std::hypot(p[8],p[9],p[10]);
  if(!(scale>.02f&&scale<.95f&&p[5]>.8f&&p[10]>.7f*scale&&p[14]<0)){have=false;return;}
  Matrix m,unit;std::copy_n(p,16,m.begin());
  for(int j=8;j<11;++j)m[j]/=scale;
  if(!Rigid(m.data(),unit)){have=false;return;}
  if(have&&std::equal(m.begin(),m.begin()+12,prior.begin())){
   const float x=m[12]-prior[12],y=m[13]-prior[13],z=m[14]-prior[14];
   const float length=std::hypot(x,y,z);
   if(length>1&&(x*m[8]+y*m[9]+z*m[10])>.9998f*length&&
      std::abs(x*m[0]+y*m[1]+z*m[2])<.001f*length&&
      std::abs(x*m[4]+y*m[5]+z*m[6])<.001f*length){
    if(valid&&!std::equal(m.begin(),m.begin()+12,pose.begin()))ambiguous=true;
    pose=m;pose[12]=pose[13]=pose[14]=0;valid=true;
   }
  }
  prior=m;have=true;
 }
};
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
 unsigned tableMode=0;
 tabletop::Shot shot{};
 tabletop::Framing framing{};
 SurfacePair strips{};
 Matrix surfaceView{};
 bool surfaceReady=false,fromSurface=false;
 enum class Source { Ordinary, Lens, Bank, Model, Stack, Scaled, Forced };
 Source source=Source::Ordinary;
 bool localOrigins=false;
 Matrix firstBank{};
 unsigned divergent=0;
 Matrix yawCorrection{};
 MarioFocus focus{};
 enum class Start { Learning, Dialogue, Playing };
 Start start=Start::Learning;
 bool confirmedView=false,fieldPreview=false;
 unsigned matchingBasis=0;
 // A stack under an empty parent may contain several terrain patches
 // with the same axes, each with its own moving origin. None of their
 // translations can anchor the whole stage. Require multiple substantial
 // patches so individual actors and particles cannot trigger this fallback.
 bool TiledStack()const{
  if(source!=Source::Stack||used<3||matchingBasis<18)return false;
  unsigned patches=0;
  for(unsigned i=0;i<used;++i){
   if(votes[i].count<6)continue;
   const auto& p=votes[i].pose;
   if(std::equal(p.begin(),p.begin()+12,current.begin(),[](float a,float b){return std::abs(a-b)<=.001f;})&&
      ++patches>=3)return true;
  }
  return false;
 }
 bool Corroborated()const{
  if(!used||total<12||source==Source::Ordinary)return false;
  // A set of translated model banks can cover most of the frame while
  // none owns half of the draws. Require agreement with the FIRST pose,
  // since that is the one already used to draw the scene.
  if((source==Source::Lens||source==Source::Bank||source==Source::Stack||source==Source::Model)&&
     matchingBasis*2>=total&&matchingBasis>=12&&(used>=3||votes[0].count>=6))return true;
  if(source!=Source::Forced||votes[0].count<6)return false;
  // A symmetric arena can be submitted as four rigid quadrants around
  // one centre. Require the same origin and up vector, and distinct axes.
  unsigned mask=0,support=0;
  for(unsigned i=0;i<used;++i){
   const Matrix& p=votes[i].pose;
   if(votes[i].count<5)continue;
   bool shared=true;
   for(int k=0;k<3;++k)shared&=std::abs(p[12+k]-current[12+k])<.1f&&std::abs(p[4+k]-current[4+k])<.001f;
   if(!shared)continue;
   const float dot=p[0]*current[0]+p[1]*current[1]+p[2]*current[2];
   const float cross=p[0]*current[8]+p[1]*current[9]+p[2]*current[10];
   if(std::max(std::abs(dot),std::abs(cross))<.999f)continue;
   mask|=std::abs(dot)>.999f?(dot>0?1u:2u):(cross>0?4u:8u);
   support+=votes[i].count;
  }
  return mask==15&&support*4>=total;
 }
 bool DominantRoot()const{
  if(Corroborated())return true;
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
 void SetBattleScene(bool battle,const Matrix& stage){
  if(battle==battleScene)return;
  if(battle){
   explorationReference=reference;explorationReferenceValid=referenceValid;
   reference=stage;referenceValid=true;
  }
  else {reference=explorationReference;referenceValid=explorationReferenceValid;}
  battleScene=battle;fieldPreview=false;
  used=total=matchingBasis=0;confirmedView=false;trusted=referenceValid;currentValid=publishedInput=presentedViewValid=false;
 }
 void Policy(unsigned next,std::uint64_t rom=0,bool dialogue=false,MarioFocus nextFocus={}){
  // Both Tabletop policies use full pose correction once settled. Keep
  // the policy distinct so switching to or from ordinary lock reacquires.
  const unsigned table=tabletop::IsTabletop(next)?next:0;
  if(table)next=tabletop::FixedCamera;
  if(next>2&&next!=FollowYaw)next=0;
  const bool mario=next&&(rom==Sm64Us||rom==Sm64Eu);
  // An opening dialogue can start with the camera pointing up at the boss.
  // Reacquire once when control returns. Later dialogue must not move the lock.
  const bool leavingIntro=start==Start::Dialogue&&!dialogue;
  if(next!=mode||mario!=marioCameraLock||leavingIntro||table!=tableMode){
   *this={};mode=next;marioCameraLock=mario;tableMode=table;
  }
  if(mode==FollowYaw&&!total)focus=rom==Sm64Us?nextFocus:MarioFocus{};
  if((mode==1||mode==FollowYaw)&&rom==Sm64Us&&dialogue&&start==Start::Learning)start=Start::Dialogue;
 }
 void Reset(){*this={};}
 void ResetInput(){publishedInput=false;publishedYaw=0;inputRecoveryPending=true;}
 bool Enabled()const{return mode!=0;}
 bool Interactive()const{return tableMode==tabletop::Hybrid&&!marioCameraLock;}
 template<class Triangles>
 void ObserveDepth(const Triangles& p,const Matrix& inverse){framing.Observe(p,inverse);}
 void ObserveSurface(const float* model){strips.Add(model);}
 void ObserveLens(const Matrix& pose,bool forced=false,bool scaledBank=false){
  auto m=pose;
  if(!total){
   source=forced?Source::Forced:scaledBank?Source::Bank:Source::Lens;
   firstBank=pose;
  }
  // Different projection banks use unrelated world origins. Only their
  // basis is comparable, never translate the scene by a local tile offset.
  if(source==Source::Bank){
   if(std::equal(m.begin(),m.begin()+12,firstBank.begin(),[](float a,float b){return std::abs(a-b)<.002f;})&&
      std::hypot(m[12]-firstBank[12],m[13]-firstBank[13],m[14]-firstBank[14])>1.f)++divergent;
   if(localOrigins)m[12]=m[13]=m[14]=0;
  }
  Observe(m.data());
 }
 void ObserveModel(const float* root,const float* draw,bool pushed,bool reverseZ,bool depth){
  Matrix m;std::copy_n(root,16,m.begin());
  Source kind=Source::Model;
  if(pushed){
   if(!depth)return;
   // Prefer the enclosing rigid view over individual pushed objects.
   // An identity or axis-flip parent alone supplies no camera motion.
   if(m[12]==0&&m[13]==0&&m[14]==0&&m[0]==1&&m[5]==1&&std::abs(m[10])==1){
    std::copy_n(draw,16,m.begin());
    if(m[12]==0&&m[13]==0&&m[14]==0)return;
    kind=Source::Stack;
   }
  }
  if(reverseZ)for(int i=2;i<16;i+=4)m[i]=-m[i];
  Matrix pose;
  if(!ProperView(m,pose)){
   // Uniformly scaled scenery roots. Require a level right axis, an
   // upright (possibly inverted) stage and translation; ignore props.
   const float s=std::hypot(m[0],m[1],m[2]);
   if(!depth||pushed||!(s>.01f&&s<64.f)||std::abs(m[4])>.001f*s||
      std::abs(m[5])<.85f*s||(m[12]==0&&m[13]==0&&m[14]==0))return;
   for(int j=0;j<3;++j)for(int k=0;k<3;++k)m[4*j+k]/=s;
   if(!ProperView(m,pose))return;
   kind=Source::Scaled;
  }
  if(!total)source=kind;
  if(kind==Source::Stack&&localOrigins)pose[12]=pose[13]=pose[14]=0;
  if(source==kind)Observe(pose.data());
 }
 unsigned TableMode()const{return tableMode;}
 bool Locked()const{return referenceValid;}
 bool WantsDisplayListView()const{return marioCameraLock&&!total;}
 void ObserveDisplayListView(const float*p){
  if(!WantsDisplayListView())return;
  Observe(p);
  confirmedView=total!=0;
 }
 void Observe(const float*p){if(!mode||confirmedView)return;Matrix m;if(!Rigid(p,m))return;
  if(Interactive()&&surfaceReady){
   if(total)return;
   m=surfaceView;
   fromSurface=true;
  }
  if(!total){
   current=m;currentValid=trusted;
   // Never project a possible new room through the previous room's camera.
   if(tableMode==tabletop::Hybrid&&referenceValid&&shot.Cut(m))currentValid=false;
   if(mode==FollowYaw&&Active())yawCorrection=YawCorrection(reference,current,focus.Distance(current));
  }
  // Count before bucketing so translated instances beyond the 32 slots
  // still contribute to rotation confidence.
  if((marioCameraLock||Interactive())&&std::equal(current.begin(),current.begin()+12,m.begin(),
     [](float a,float b){return std::abs(a-b)<=.001f;}))++matchingBasis;
  ++total;for(unsigned i=0;i<used;++i){bool same=true;for(unsigned j=0;j<16;++j)if(std::abs(votes[i].pose[j]-m[j])>(j>=12?.1f:.001f)){same=false;break;}if(same){++votes[i].count;return;}}
  if(used<votes.size())votes[used++]={m,1};
 }
 Matrix Correction()const{
  if(!mode||!currentValid||(!referenceValid&&!fieldPreview))return Identity();
  if(mode==FollowYaw)return yawCorrection;
  auto a=reference,b=current;if(mode==1)a[12]=a[13]=a[14]=b[12]=b[13]=b[14]=0;
  return camera::Multiply(a,InverseRigid(b));
 }
 bool Active()const{return mode&&currentValid&&referenceValid;}
 bool HoldLastView(Matrix& held){
  if(mode!=2||battleScene||total||!trusted||!presentedViewValid||referenceValid)return false;
  reference=held=presentedView;
  referenceValid=true;
  return true;
 }
 // An arrival can render before input becomes available. Preview the latest
 // complete stage without accepting the reference or publishing controls.
 void PreviewField(const Matrix& placed){
  if(mode==2&&!battleScene&&!referenceValid&&trusted){
   reference=placed;
   fieldPreview=true;
  }
 }
 // A settled tabletop shot may pin its ground centre. Leave the view
 // already presented (and its speech/HUD anchor) untouched for this frame.
 void PlaceLockedField(const Matrix& placed){
  if(mode==2&&referenceValid&&!battleScene)
   std::copy(placed.begin()+12,placed.begin()+15,reference.begin()+12);
 }
 bool FixedPositionView(Matrix& view)const{
  if(mode!=2||!presentedViewValid)return false;
  view=presentedView;
  return true;
 }
 bool DialogueView(Matrix& view)const{
  if(mode!=FollowYaw)return FixedPositionView(view);
  if(!presentedViewValid)return false;
  view=presentedView;
  return true;
 }
 bool InputYaw(float&out)const{out=publishedYaw;return mode&&publishedInput;}
 bool InputFrame(float*c,float*r)const{if(!mode||!publishedInput||!c||!r)return false;std::copy(publishedCurrent.begin(),publishedCurrent.end(),c);std::copy(publishedReference.begin(),publishedReference.end(),r);return true;}
 void EndFrame(){EndFrame([](const Matrix&){return true;});}
 template<class AcceptReference>
 void EndFrame(AcceptReference accept,bool sourceDraws=false){
  const bool pair=strips.valid&&!strips.ambiguous;
  if(pair)surfaceView=strips.pose;
  strips={};
  if(!total){
   if(sourceDraws){framing.Clear();surfaceReady=false;}
   if(tableMode&&sourceDraws){
    publishedInput=presentedViewValid=false;
    if(tableMode==tabletop::Hybrid)shot.Missing();
   }
   return;
  }
  trusted=confirmedView||(fromSurface?pair:DominantRoot());
  if(!localOrigins&&((source==Source::Bank&&divergent>=12&&divergent*4>total)||TiledStack())){
   localOrigins=true;
   trusted=referenceValid=currentValid=false;
   shot={};
  }else if(source!=Source::Bank&&source!=Source::Stack)localOrigins=false;
  divergent=0;
  // A late floor pair can only drive the following complete frame.
  // Drop a stale proxy immediately and reacquire across source changes.
  if(Interactive()&&(fromSurface||!trusted)&&pair!=surfaceReady){
   surfaceReady=pair;
   trusted=referenceValid=currentValid=false;
   shot={};
  }
  fromSurface=false;
  source=Source::Ordinary;
  bool settled=true;
  if(tableMode==tabletop::Hybrid){
   if(trusted)settled=shot.Sample(current,referenceValid);
   else shot.Ambiguous();
  }
  publishedInput=trusted&&Active()&&!inputRecoveryPending;inputRecoveryPending=false;
  // Match the actual view used to render a speaking character. During
  // learning this is the uncorrected root. Yaw follow retains translation
  // and heading, so the initial fixed reference would detach the bubble.
  presentedViewValid=Active()||trusted;
  if(presentedViewValid){
   presentedView=(Active()||(fieldPreview&&currentValid))?reference:votes[0].pose;
   if(Active()&&mode==FollowYaw)presentedView=camera::Multiply(yawCorrection,current);
  }
  if(publishedInput&&start==Start::Learning)start=Start::Playing;
  if(publishedInput){
   publishedCurrent=current;
   // Stick mapping must follow the displayed heading, not the initial yaw.
   publishedReference=presentedView;
   publishedYaw=std::remainder(std::atan2(current[8],current[0])-std::atan2(publishedReference[8],publishedReference[0]),6.28318530718f);
   publishedInput=std::isfinite(publishedYaw);
  }
  // Publish the pose that was actually drawn. A sustained escape starts
  // a new shot on the next source frame, not partway through this pair.
  if(Interactive()&&trusted&&Active()){
   framing.Adjust(Correction(),current,reference);
  }else framing.Clear();
  if(trusted&&settled&&!referenceValid&&accept(votes[0].pose)){reference=votes[0].pose;referenceValid=true;}
  used=total=matchingBasis=0;currentValid=confirmedView=false;
 }
};
}
