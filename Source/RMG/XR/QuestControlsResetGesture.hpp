#pragma once
#include "QuestControllerMapping.hpp"
#include <cstdint>
namespace XR::quest {
class ControlsResetGesture {
 bool armed=false;std::int64_t start=0,last=0;
public:
 void Reset(){armed=false;start=last=0;}
 bool Step(const Controls&c,bool rightClick,bool focused,bool editing,std::int64_t time){
  if(!focused||!c.active||editing||time<=0){Reset();return false;}
  if(last&&(time<=last||time-last>250000000)){Reset();return false;}last=time;
  if(!c.dpad){armed=true;start=0;return false;}
  bool neutral=true;for(float axis:{c.lx,c.ly,c.rx,c.ry})neutral&=std::isfinite(axis)&&std::abs(axis)<=.15f;
  for(float grip:{c.z,c.r,c.l,c.rightGrip})neutral&=std::isfinite(grip)&&grip<=.2f;
  if(rightClick||c.start||c.a||c.b||c.x||c.cUp||!neutral){armed=false;start=0;return false;}
  if(!armed)return false;
  if(!start)start=time;
  if(time-start<1000000000)return false;
  armed=false;start=0;return true;
 }
};
}
