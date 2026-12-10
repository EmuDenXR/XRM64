#pragma once
#include "QuestControllerMapping.hpp"
#include <cstdint>
namespace XR::quest {
class DpadToggleGesture {
 bool armed=false,down=false;std::int64_t pressed=0,firstRelease=0,last=0;
public:
 void Reset(){armed=down=false;pressed=firstRelease=last=0;}
 bool Step(const Controls&c,bool rightClick,bool focused,bool editing,std::int64_t time){
  if(!focused||!c.active||editing||time<=0){Reset();return false;}
  if(last&&(time<=last||time-last>250000000)){Reset();return false;}last=time;
  bool neutral=true;for(float axis:{c.lx,c.ly,c.rx,c.ry})neutral&=std::isfinite(axis)&&std::abs(axis)<=.15f;
  for(float grip:{c.z,c.r,c.l,c.rightGrip})neutral&=std::isfinite(grip)&&grip<=.2f;
  if(rightClick||c.start||c.a||c.b||c.x||c.cUp||!neutral){Reset();return false;}
  if(!c.dpad){
   bool toggle=false;
   if(down&&armed&&time>pressed&&time-pressed<=250000000){
    if(firstRelease&&pressed-firstRelease<=350000000){toggle=true;firstRelease=0;}else firstRelease=time;
   }else if(down)firstRelease=0;
   down=false;armed=true;if(firstRelease&&time-firstRelease>350000000)firstRelease=0;return toggle;
  }
  if(!down&&armed){down=true;pressed=time;if(firstRelease&&time-firstRelease>350000000)firstRelease=0;}
  if(down&&time-pressed>250000000)firstRelease=0;
  return false;
 }
};
}
