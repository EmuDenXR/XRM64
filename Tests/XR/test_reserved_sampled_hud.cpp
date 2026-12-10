#include "RMGXRSampledPanelUi.h"
#include <cassert>
#include <iostream>
int main(){
 using namespace rmgxr::sampled_panel;
 rmgxr::two_d::UiTarget target{416,220,416,false,0,true,false};
 Image dst{1873984,2057023,416,220,2,false},src{4584416,4626015,416,50,2,false};
 float scale[]{208,85},trans[]{208,85};
 auto test=[&](float y,float end,bool world=true){float uv[]{0,y-170,412.75f,y-170,0,end-170,412.75f,end-170};return ReservedStrip(target,dst,src,src.start,world,true,true,1,scale,trans,0,y,412.75f,end,uv);};
 for(float y=170;y<218;y+=4)assert(test(y,y+4.75f));assert(test(218,221.75f));
 assert(!test(169,174));assert(!test(170,175,false));
 target.depthUpdate=true;assert(!test(170,175));target.depthUpdate=false;
 src.depth=true;assert(!test(170,175));src.depth=false;
 src.start=dst.start;assert(!test(170,175));src.start=4584416;
 src.height=49;assert(!test(170,175));src.height=50;
 trans[1]=90;assert(!test(170,175));trans[1]=85;
 src.width=320;assert(!test(170,175));src.width=416;
 ProducerHistory history;assert(!history.MightContain(src.start));assert(!history.Contains(1,src,99));history.Remember(1,src,99);assert(history.MightContain(src.start));assert(history.Contains(1,src,99));
 auto changed=src;changed.height=220;assert(!history.Contains(1,changed,99));
 assert(!history.Contains(1,src,100));changed=src;changed.depth=true;assert(!history.Contains(1,changed,99));
 assert(!history.Contains(2,src,99));assert(!history.Contains(1,src,99));
 history.Remember(1,src,99);history.Reset();assert(!history.MightContain(src.start));assert(!history.Contains(1,src,99));
 std::cout<<"Reserved sampled HUD PASS: all13captured framebuffer rows; viewport/source/depth/overlap/world guards\n";
}
