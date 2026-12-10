#include "RMGXRSurfaceUploadTrace.h"
#include <cassert>
#include <iostream>
int main(){using namespace rmgxr::surface_upload;History h;
 assert(!h.Last(100,640));
 h.Record({0,100,999,640,480,474,true,false,false,false,false});
 auto*p=h.Last(100,640);assert(p&&p->sequence==1&&p->lines==474&&!p->selected&&p->fullAlpha);
 h.Record({0,200,999,320,240,240,true,true,false,true,false});
 assert(h.Last(100,640)->sequence==1&&!h.Last(100,320));
 h.Record({0,100,999,640,480,3,false,false,true,false,false});
 p=h.Last(100,640);assert(p->sequence==3&&p->sparse&&!p->fullAlpha&&p->lines==3);
 for(unsigned i=0;i<64;++i)h.Record({0,300+i,999,32,32,32,true,false,false,false,false});
 assert(!h.Last(100,640)&&h.Last(363,32)->sequence==67);
 h.Reset();assert(!h.sequence&&!h.Last(363,32));
 std::cout<<"Surface upload trace PASS: exact surface/width lookup, latest partial producer distinguished, bounded eviction and reset; diagnostics only\n";
}
