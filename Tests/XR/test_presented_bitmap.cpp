#include "RMGXRPresentedBitmap.h"
#include <cassert>
#include <iostream>
#include <limits>
using namespace rmgxr::presented_bitmap;
struct V{float x=0,y=0,z=0,w=1;};
struct P{bool rmgxrScreenSpace=true,rmgxrScreenBackdrop=true;V*vertices=nullptr;unsigned verticesCount=4;void*elements=nullptr;};
int main(){
 V vertices[4]={{0,0},{320,0},{0,240},{320,240}};P p;p.vertices=vertices;
 Target t{320,240,512,6545408,1612288,6545408,6699007,320,240,2,6,true,false,320,240,237};
 assert(Prove(t,p,true,2,false,false)&&Prove(t,p,true,0,false,false));assert(Bound(6,6)&&!Bound(0,0)&&!Bound(6,16));
 for(unsigned field=0;field<15;++field){auto b=t;switch(field){case 0:b.displayed=false;break;case 1:b.depthBuffer=true;break;case 2:b.framebuffer=0;break;case 3:b.width=64;break;case 4:b.capacityHeight=150;break;case 5:b.declaredWidth=320;break;case 6:b.color=b.depth;break;case 7:++b.start;break;case 8:b.end=b.start-1;break;case 9:b.capacityWidth=64;break;case 10:b.size=1;break;case 11:b.mainWidth=0;break;case 12:b.mainHeight=0;break;case 13:b.visibleHeight=0;break;case 14:b.visibleHeight=241;break;}assert(!Prove(b,p,true,2,false,false));}
 assert(!Prove(t,p,false,2,false,false)&&!Prove(t,p,true,1,false,false)&&!Prove(t,p,true,3,false,false)&&!Prove(t,p,true,2,true,false)&&!Prove(t,p,true,2,false,true));
 p.rmgxrScreenSpace=false;assert(!Prove(t,p,true,2,false,false));p.rmgxrScreenSpace=true;p.rmgxrScreenBackdrop=false;assert(!Prove(t,p,true,2,false,false));p.rmgxrScreenBackdrop=true;
 p.verticesCount=3;assert(!Prove(t,p,true,2,false,false));p.verticesCount=4;p.elements=vertices;assert(!Prove(t,p,true,2,false,false));p.elements=nullptr;
 vertices[0].w=2;assert(!Prove(t,p,true,2,false,false));vertices[0].w=1;vertices[0].z=.1f;assert(!Prove(t,p,true,2,false,false));vertices[0].z=0;vertices[0].x=1;assert(!Prove(t,p,true,2,false,false));vertices[0].x=0;
 vertices[2]=vertices[0];assert(!Prove(t,p,true,2,false,false));vertices[2]={0,240};vertices[0].y=std::numeric_limits<float>::quiet_NaN();assert(!Prove(t,p,true,2,false,false));vertices[0].y=0;
 Target first{328,216,512,7774208,1612288,7774208,7915247,328,215,2,16,true,false,328,480,214};
 vertices[1].x=vertices[3].x=328;vertices[2].y=vertices[3].y=215.414627f;assert(Prove(first,p,true,2,false,false));
 Target next{412,266,512,6545408,1612288,6545408,6750583,412,249,2,6,true,false,412,480,264};
 vertices[1].x=vertices[3].x=412;vertices[2].y=vertices[3].y=268.427185f;assert(Prove(next,p,true,2,false,false));
 for(unsigned touched:{1U,17U,149U,249U,266U,300U}){auto b=next;b.height=touched;b.end=b.start+412*touched*2-1;assert(Prove(b,p,true,2,false,false));}
 for(unsigned w:{320U,328U,384U,412U,448U})for(unsigned h:{216U,240U,266U,288U}){
  auto b=next;b.mainWidth=b.width=b.capacityWidth=w;b.mainHeight=h;b.visibleHeight=h-2;vertices[1].x=vertices[3].x=float(w);vertices[2].y=vertices[3].y=float(h)+2.427185f;assert(Prove(b,p,true,2,false,false));}
 vertices[1].x=vertices[3].x=412;vertices[2].y=vertices[3].y=268.427185f;
 auto bad=next;bad.capacityHeight=268;assert(!Prove(bad,p,true,2,false,false));bad=next;bad.capacityWidth=384;assert(!Prove(bad,p,true,2,false,false));bad=next;bad.displayed=false;assert(!Prove(bad,p,true,2,false,false));
 vertices[3].y=269;assert(!Prove(next,p,true,2,false,false));vertices[2].y=vertices[3].y=263.9f;assert(!Prove(next,p,true,2,false,false));vertices[2].y=vertices[3].y=481;assert(!Prove(next,p,true,2,false,false));
 std::cout<<"Presented bitmap PASS: menu and both captured gameplay layouts, actual attachment capacity independent of touched-row cache, dynamic widths/heights/overscan; target/depth/geometry/coverage/binding exclusions\n";
}
