#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace rmgxr::screen_object {
inline bool CompatibleLens(const float*a,const float*b,bool allowDolly){
 if(!a||!b)return false;bool exact=true,dolly=allowDolly;
 for(unsigned i=0;i<16;++i){if(!std::isfinite(a[i])||!std::isfinite(b[i]))return false;
  const bool equal=std::abs(a[i]-b[i])<=.000001f;exact&=equal;if(i!=14&&i!=15)dolly&=equal;}
 if(exact)return true;if(!dolly||std::abs(a[11])<1e-6f||std::abs(b[11])<1e-6f)return false;
 const float oldB=a[14]-a[10]/a[11]*a[15],newB=b[14]-b[10]/b[11]*b[15];
 return std::abs(oldB-newB)<=std::max(1.f,std::abs(oldB))*.00001f;
}
struct UiPiece {
 std::uint64_t style=0;float width=0,height=0,left=0,top=0;
 bool SameShape(const std::array<float,4>&r,std::uint64_t key)const{
  return style&&key==style&&std::abs((r[2]-r[0])-width)<=.5f&&std::abs((r[3]-r[1])-height)<=.5f;
 }
 bool Matches(const std::array<float,4>&r,std::uint64_t key)const{
  // Animated scene items can share both the material and size of a HUD icon.
  return SameShape(r,key)&&std::abs(r[0]-left)<=1.5f&&std::abs(r[1]-top)<=1.5f;
 }
};
struct Plane {
 bool hiddenBackdrop=false;
 bool active=false,drained=false,closed=false,ambiguous=false,configured=false,stablePass=false,planarWitness=false,planarInvalid=false;unsigned pending=0,samples=0;
 unsigned witnessStart=0;
 std::array<std::array<float,4>,192>objects{};std::array<std::uint64_t,192>styles{};std::uint64_t hudStyle=0;std::array<float,4>hudAnchor{};
 std::array<UiPiece,32>hudPieces{};unsigned hudPieceCount=0,viewportWidth=0,viewportHeight=0;
 std::uint64_t scope=0;std::array<float,16>projection{};float depth=0,top=0,bottom=0,prefixTop=1e9f,prefixBottom=-1e9f;
 std::array<std::array<float,2>,8>bands{};
 void Reset(){*this={};}
 void Witness(){
  if(!planarWitness)witnessStart=samples;
  planarWitness=true;
 }
 bool Matches(std::uint64_t key,const float*p)const{
  if(!scope||scope!=key||!p)return false;
  return CompatibleLens(projection.data(),p,stablePass&&hudStyle!=0);
 }
 bool Touch(float t,float b,float otherTop,float otherBottom,float gap)const{return t<=otherBottom+gap&&b>=otherTop-gap;}
 void Pending(std::uint64_t key,const float*p,float t,float b){
  if(active||ambiguous||closed)return;
  if(scope&&!Matches(key,p)){ambiguous=true;return;}
  if(!scope){scope=key;std::copy(p,p+16,projection.begin());}
  // The compact bands serve only the untrained spatial fallback. A learned
  // source pass keeps a scalar prefix extent/count, bounded by the same
  // capacity as recorded source objects, not the small fallback array.
  if(pending==objects.size()){ambiguous=true;return;}
  if(pending<bands.size())bands[pending]={t,b};
  prefixTop=std::min(prefixTop,t);prefixBottom=std::max(prefixBottom,b);++pending;
 }
 bool Native(std::uint64_t key,const float*p,float z,float t,float b,float gap){
  if(ambiguous||closed||planarInvalid||(!pending&&!active)||!Matches(key,p)||!std::isfinite(z)||std::abs(z)>1)return false;
  Witness();
  if(active){if(std::abs(z-depth)>.0001f){closed=true;return false;}top=std::min(top,t);bottom=std::max(bottom,b);return true;}
  if(!stablePass){
   // Still permit a dense untrained frame to witness/learn the final UI row.
   // Do not invent a spatial proof or index beyond the compact fallback.
   if(pending>bands.size())return false;
   for(unsigned i=0;i<pending;++i)if(!Touch(bands[i][0],bands[i][1],t,b,gap))return false;
  }
  std::copy(p,p+16,projection.begin()); // Native geometry supplies this frame's live lens, not preceding raster state.
  active=true;depth=z;top=std::min(t,prefixTop);bottom=std::max(b,prefixBottom);return true;
 }
 void Record(const std::array<float,4>&rect,std::uint64_t style=0){
  if(samples<objects.size()){objects[samples]=rect;styles[samples++]=style;}else planarInvalid=true;
  // A learned HUD style can also occur in the stage prefix. Interpret it as
  // a pass boundary only after this frame supplies native scene geometry.
  if(stablePass&&planarWitness){bool anchor=true;
   if(hudStyle){
    // The row can slide beyond the edge during a zoom. A matching sprite
    // in the middle of the scene is not evidence of this row.
    const bool sameEdge=hudAnchor[3]<=viewportHeight*.25f ? rect[3]<=viewportHeight*.25f : rect[1]>=viewportHeight*.75f;
    anchor=sameEdge&&style==hudStyle&&std::abs((rect[2]-rect[0])-(hudAnchor[2]-hudAnchor[0]))<=.5f&&
    std::abs((rect[3]-rect[1])-(hudAnchor[3]-hudAnchor[1]))<=.5f;}
   else for(unsigned i=0;i<4;++i)anchor&=std::abs(rect[i]-hudAnchor[i])<=.5f;
   // A row can start with alternate artwork scrolled fully off either side.
   // Relax X only for an icon learned at the row origin, on the same line.
   const bool clippedRow=(rect[2]<=0||rect[0]>=viewportWidth)&&std::abs(rect[1]-hudAnchor[1])<=1.5f;
   for(unsigned i=0;i<hudPieceCount&&!anchor;++i){
    const auto&piece=hudPieces[i];
    anchor=piece.Matches(rect,style)||(clippedRow&&piece.Matches(hudAnchor,style)&&piece.SameShape(rect,style));
   }
   if(anchor)closed=true;}
 }
 bool Object(std::uint64_t key,const float*p,float t,float b,float gap){
  if(!active||!drained||closed)return false;
  if(!Matches(key,p)||(!stablePass&&!Touch(t,b,top,bottom,gap))){closed=true;return false;}
  top=std::min(top,t);bottom=std::max(bottom,b);return true;
 }
};
struct RowHistory {
 bool known=false;std::uint64_t game=0,style=0;unsigned width=0,height=0;std::array<float,16>projection{};std::array<float,4>anchor{};
 std::array<UiPiece,32>pieces{};unsigned pieceCount=0;
 void Configure(Plane&plane,std::uint64_t key,unsigned w,unsigned h,const float*p){
  const bool same=game==key&&width==w&&height==h&&CompatibleLens(projection.data(),p,known&&style!=0);
  if(!same){*this={};game=key;width=w;height=h;std::copy(p,p+16,projection.begin());}
  plane.configured=true;plane.stablePass=known;plane.viewportWidth=w;plane.viewportHeight=h;
  plane.hudAnchor=anchor;plane.hudStyle=style;plane.hudPieces=pieces;plane.hudPieceCount=pieceCount;
 }
 void LearnPiece(const std::array<float,4>&rect,std::uint64_t key){
  if(!key)return;for(unsigned i=0;i<pieceCount;++i)if(pieces[i].Matches(rect,key))return;
  if(pieceCount<pieces.size())pieces[pieceCount++]={key,rect[2]-rect[0],rect[3]-rect[1],rect[0],rect[1]};
 }
 bool Observe(const Plane&plane){
  if(!plane.planarWitness||plane.planarInvalid||plane.ambiguous||!plane.pending||plane.samples<4)return false;
  // Four consecutive equally spaced, equal-size cells in an edge band prove
  // a final UI row. Keep the first full rectangle as next-frame pass boundary.
  // Never retain the native depth or old eye camera to stabilize classification.
  // Even a perfectly spaced edge row before native geometry can be stage art.
  for(unsigned n=plane.witnessStart;n+3<plane.samples;++n){const auto&a=plane.objects[n];const float w=a[2]-a[0],h=a[3]-a[1];
   if(w<=0||h<=0||w>width/8.f||h>height/6.f||a[0]<0||a[1]<0||a[2]>width||a[3]>height||
      !(a[3]<=height*.25f||a[1]>=height*.75f))continue;
   const float step=(plane.objects[n+3][0]-a[0])/3.f;
   if(step<=w||step>width/4.f||step*3<width*.2f)continue;
   bool row=true;
   for(unsigned i=1;i<4;++i){const auto&b=plane.objects[n+i];row&=std::abs(b[0]-(a[0]+step*i))<=1.5f&&
    std::abs(b[1]-a[1])<=.5f&&std::abs(b[3]-a[3])<=.5f&&std::abs((b[2]-b[0])-w)<=.5f&&plane.styles[n+i]==plane.styles[n];}
   if(row){anchor=a;style=plane.styles[n];known=true;
    // Replace stale artwork only on a newly proved row. Keep one row cell
    // so repeated meter slots leave capacity for health/dialog anchors.
    pieceCount=0;LearnPiece(a,style);
    for(unsigned i=n+1;i<plane.samples;++i){
     if(style&&pieces[0].SameShape(plane.objects[i],plane.styles[i]))continue;
     LearnPiece(plane.objects[i],plane.styles[i]);
    }
    return true;}
  }
  return false;
 }
};

}
