#include "../../Source/RMG/XR/QuestDpadToggleGesture.hpp"
#include "../../Source/RMG/XR/QuestControlsResetGesture.hpp"
#include <cassert>
#include <iostream>
int main(){using namespace XR::quest;
 for(int hz:{30,60,90,120}){DpadToggleGesture toggle;ControlsResetGesture reset;Controls c;c.active=true;std::int64_t time=1000000000;int toggles=0,resets=0;
  const auto tick=[&](bool right=false,bool focus=true,bool edit=false){time+=1000000000/hz;toggles+=toggle.Step(c,right,focus,edit,time);resets+=reset.Step(c,right,focus,edit,time);};
  const auto tap=[&]{c.dpad=true;for(int i=0;i<hz/10;++i)tick();c.dpad=false;tick();};
  tick();tap();for(int i=0;i<hz/10;++i)tick();tap();assert(toggles==1&&resets==0);
  for(int i=0;i<hz;++i)tick();tap();for(int i=0;i<hz/10;++i)tick();tap();assert(toggles==2&&resets==0);
  c.dpad=true;for(int i=0;i<hz*2;++i)tick();c.dpad=false;tick();assert(toggles==2&&resets==1);
  // Startup-held click and focus/edit interruption cannot complete a tap pair.
  toggle.Reset();c.dpad=true;for(int i=0;i<hz;++i)tick();c.dpad=false;tick();assert(toggles==2);
  for(int i=0;i<hz;++i)tick();tap();c.dpad=true;tick(false,false);c.dpad=false;tick();assert(toggles==2);
 }
 for(int conflict=0;conflict<7;++conflict){DpadToggleGesture toggle;Controls c;c.active=true;std::int64_t t=1000000000;toggle.Step(c,false,true,false,t);for(int tap=0;tap<2;++tap){c.dpad=true;if(conflict==0)c.lx=.9f;if(conflict==1)c.ry=.8f;if(conflict==2)c.l=1;if(conflict==3)c.a=true;if(conflict==4)c.lx=NAN;t+=20000000;assert(!toggle.Step(c,conflict==5,true,conflict==6,t));c.dpad=false;t+=80000000;assert(!toggle.Step(c,conflict==5,true,conflict==6,t));}}
 std::cout<<"D-pad toggle PASS: two neutral short releases toggle once at30/60/90/120Hz; long reset hold does not toggle; conflicts/focus/edit/startup-held gates retained.\n";
}
