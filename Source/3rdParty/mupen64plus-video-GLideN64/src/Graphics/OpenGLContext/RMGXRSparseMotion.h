#pragma once
#include <vector>
#include <unordered_map>
#include <cmath>
#include <algorithm>
#include <cstdint>
namespace rmgxr::sparse_motion {
struct Point{float x=0,y=0;std::uint32_t colour=0;};
struct Pose{float c=1,s=0,x=0,y=0;};
inline Pose Compose(const Pose&b,const Pose&a){Pose p{b.c*a.c-b.s*a.s,b.s*a.c+b.c*a.s,b.c*a.x-b.s*a.y+b.x,b.s*a.x+b.c*a.y+b.y};const float length=std::hypot(p.c,p.s);if(length>0){p.c/=length;p.s/=length;}return p;}
inline Pose Inverse(const Pose&p){return {p.c,-p.s,-p.c*p.x-p.s*p.y,p.s*p.x-p.c*p.y};}
struct Match{unsigned a,b;float error;};
struct Fit{Pose pose{};unsigned count=0;float rms=0;bool valid=false;};
// Spatial registration of the actual solid marks. No game address or camera
// profile. Quantized coordinates, clipping and unrelated points are outliers.
class Registration {
 const std::vector<Point>&a;const std::vector<Point>&b;
 std::unordered_map<std::uint64_t,std::vector<unsigned>>cells;
 static std::uint64_t Key(int x,int y){return (std::uint64_t(std::uint32_t(x))<<32)|std::uint32_t(y);}
 std::vector<Match> Score(const Pose&p)const{
  std::vector<Match>matches;std::vector<bool>used(b.size());
  for(unsigned i=0;i<a.size();++i){const float x=p.c*a[i].x-p.s*a[i].y+p.x,y=p.s*a[i].x+p.c*a[i].y+p.y;const int cx=int(std::floor(x/3)),cy=int(std::floor(y/3));float best=2.25f;unsigned found=unsigned(b.size());
   for(int dx=-1;dx<=1;++dx)for(int dy=-1;dy<=1;++dy){const auto cell=cells.find(Key(cx+dx,cy+dy));if(cell==cells.end())continue;for(unsigned j:cell->second){if(used[j]||(a[i].colour&&b[j].colour&&a[i].colour!=b[j].colour))continue;const float ex=x-b[j].x,ey=y-b[j].y,d=ex*ex+ey*ey;if(d<best){best=d;found=j;}}}
   if(found<b.size()){used[found]=true;matches.push_back({i,found,best});}
  }return matches;
 }
 Pose Refine(const std::vector<Match>&m)const{
  double ax=0,ay=0,bx=0,by=0;for(auto pair:m){ax+=a[pair.a].x;ay+=a[pair.a].y;bx+=b[pair.b].x;by+=b[pair.b].y;}ax/=m.size();ay/=m.size();bx/=m.size();by/=m.size();double dot=0,cross=0;
  for(auto pair:m){const double x=a[pair.a].x-ax,y=a[pair.a].y-ay,u=b[pair.b].x-bx,v=b[pair.b].y-by;dot+=x*u+y*v;cross+=x*v-y*u;}const double length=std::hypot(dot,cross);if(length<1e-9)return {};const float c=float(dot/length),s=float(cross/length);return {c,s,float(bx-c*ax+s*ay),float(by-s*ax-c*ay)};
 }
public:
 Registration(const std::vector<Point>&source,const std::vector<Point>&target):a(source),b(target){for(unsigned i=0;i<b.size();++i)cells[Key(int(std::floor(b[i].x/3)),int(std::floor(b[i].y/3)))].push_back(i);}
 Fit Solve(Pose guess={})const{
  if(a.size()<24||b.size()<24)return {};
  auto best=Score(guess);Pose pose=guess;
  const unsigned required=std::max(24U,unsigned(std::min(a.size(),b.size())*.25f));
  // A good prediction is cheap. Otherwise seek rigid ordered-pair hypotheses;
  // draw order narrows the search, but all points independently validate it.
  if(best.size()<std::min(a.size(),b.size())*.6f){const unsigned na=std::min(32U,unsigned(a.size())),nb=std::min(32U,unsigned(b.size()));
   for(unsigned i=0;i<na;++i)for(unsigned k=i+1;k<std::min(na,i+4);++k){const float ax=a[k].x-a[i].x,ay=a[k].y-a[i].y,al=std::hypot(ax,ay);if(al<30)continue;
    for(unsigned j=0;j<nb;++j)for(unsigned l=j+1;l<std::min(nb,j+4);++l){if((a[i].colour&&b[j].colour&&a[i].colour!=b[j].colour)||(a[k].colour&&b[l].colour&&a[k].colour!=b[l].colour))continue;const float bx=b[l].x-b[j].x,by=b[l].y-b[j].y,bl=std::hypot(bx,by);if(std::abs(al-bl)>1.5f)continue;const float c=(ax*bx+ay*by)/(al*bl),s=(ax*by-ay*bx)/(al*bl);if(c<.5f)continue;Pose candidate{c,s,b[j].x-c*a[i].x+s*a[i].y,b[j].y-s*a[i].x-c*a[i].y};auto matches=Score(candidate);if(matches.size()>best.size()){best=std::move(matches);pose=candidate;}}
   }
  }
  if(best.size()<required)return {};
  for(unsigned i=0;i<3;++i){pose=Refine(best);best=Score(pose);if(best.size()<required)return {};}
  float loX=1e9f,hiX=-1e9f,loY=1e9f,hiY=-1e9f,error=0;for(auto m:best){loX=std::min(loX,a[m.a].x);hiX=std::max(hiX,a[m.a].x);loY=std::min(loY,a[m.a].y);hiY=std::max(hiY,a[m.a].y);error+=m.error;}
  const float rms=std::sqrt(error/best.size());if(hiX-loX<50||hiY-loY<50||rms>1)return {};
  return {pose,unsigned(best.size()),rms,true};
 }
};
class Tracker {
 std::vector<Point>reference,previous;float referenceAngle=0,angle=0;Pose prediction{},referencePose{},currentPose{};unsigned failed=0;
public:
 void Reset(){reference.clear();previous.clear();referenceAngle=angle=0;prediction=referencePose=currentPose={};failed=0;}
 float Angle()const{return angle;}
 const Pose&Transform()const{return currentPose;}
 Fit Update(const std::vector<Point>&points){
  if(points.size()<24){Reset();return {};}
  if(reference.empty()){reference=previous=points;prediction={};referenceAngle=angle=0;return {{},unsigned(points.size()),0,true};}
  Fit fit=Registration(reference,points).Solve(prediction);
  const auto change=fit.valid?Compose(Compose(fit.pose,referencePose),Inverse(currentPose)):Pose{};
  if((!fit.valid||std::hypot(change.x,change.y)>64)&&!previous.empty()){
   const Fit local=Registration(previous,points).Solve();if(local.valid){reference=previous;referenceAngle=angle;referencePose=currentPose;fit=local;}
  }
  if(fit.valid){currentPose=Compose(fit.pose,referencePose);angle=referenceAngle+std::atan2(fit.pose.s,fit.pose.c);prediction=fit.pose;previous=points;failed=0;}
  else if(++failed>=3){Reset();reference=previous=points;}
  return fit;
 }
};
}
