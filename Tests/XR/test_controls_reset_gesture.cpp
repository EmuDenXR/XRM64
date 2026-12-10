#include "../../Source/RMG/XR/QuestControlsResetGesture.hpp"
#include <cassert>
#include <iostream>
int main(){using namespace XR::quest;
 for(int hz:{30,60,90,120}){ControlsResetGesture gesture;Controls c;c.active=true;std::int64_t t=1000000000;gesture.Step(c,false,true,false,t);c.dpad=true;int fires=0;
  for(int i=0;i<hz*4;++i){t+=1000000000/hz;fires+=gesture.Step(c,false,true,false,t);const auto keys=Map(c);assert(keys.buttons==0&&keys.x==0&&keys.y==0);}assert(fires==1);
  c.dpad=false;t+=20000000;gesture.Step(c,false,true,false,t);c.dpad=true;for(int i=0;i<hz*2;++i){t+=1000000000/hz;fires+=gesture.Step(c,false,true,false,t);}assert(fires==2);
 }
 for(int conflict=0;conflict<8;++conflict){ControlsResetGesture gesture;Controls c;c.active=true;std::int64_t t=1000000000;gesture.Step(c,false,true,false,t);c.dpad=true;
  if(conflict==0)c.lx=.8f;if(conflict==1)c.ry=.8f;if(conflict==2)c.l=1;if(conflict==3)c.a=true;if(conflict==4)c.lx=NAN;
  for(int i=0;i<150;++i){t+=20000000;assert(!gesture.Step(c,conflict==5,conflict!=6,conflict==7,t));}
  c={};c.active=c.dpad=true;for(int i=0;i<100;++i){t+=20000000;assert(!gesture.Step(c,false,true,false,t));} // release required after conflict/focus/edit
 }
 ControlsResetGesture gesture;Controls c;c.active=c.dpad=true;std::int64_t t=1000000000;for(int i=0;i<100;++i){t+=20000000;assert(!gesture.Step(c,false,true,false,t));} // held at startup
 c.dpad=false;t+=20000000;gesture.Step(c,false,true,false,t);c.dpad=true;t+=20000000;gesture.Step(c,false,true,false,t);t+=1000000000;assert(!gesture.Step(c,false,true,false,t));for(int i=0;i<100;++i){t+=20000000;assert(!gesture.Step(c,false,true,false,t));}
 std::cout<<"Controls reset gesture PASS: one fire per neutral left-click hold at30/60/90/120Hz; no N64 keys; D-pad/right-click/edit/buttons/grips/NaN/focus/gap/held-start conflicts require release.\n";
}
