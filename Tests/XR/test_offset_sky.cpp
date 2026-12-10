#include "offset_sky_fixture.h"
#include <cassert>
#include <iostream>
using namespace offset_fixture;namespace sky=rmgxr::offset_sky;
int main(){
 sky::Sample a,b;assert(sky::Read(projection0.data(),combined0.data(),a));assert(sky::Read(projection1.data(),combined1.data(),b));assert(std::abs(a.height+10)<.01f&&std::abs(b.height-a.height)<.01f);
 sky::Tracker tracker;assert(!tracker.Observe(1,100,a));assert(!tracker.Observe(2,100,a));assert(!tracker.Observe(3,100,a));assert(tracker.Observe(4,100,b));assert(tracker.Observe(4,100,b));assert(tracker.Observe(5,100,a));
 assert(!tracker.Observe(6,101,b));tracker.Reset();assert(!tracker.Observe(1,100,a));assert(!tracker.Observe(1,100,b));assert(tracker.Observe(2,100,b));assert(!tracker.Observe(20,100,a));
 tracker.Reset();assert(!tracker.Observe(1,100,a));assert(!tracker.Observe(3,101,a));assert(tracker.Observe(5,100,b));assert(tracker.Observe(7,101,b));
 auto changed=b;changed.height+=3;assert(!tracker.Observe(21,100,changed));
 auto bad=combined0;bad[0]*=2;assert(!sky::Read(projection0.data(),bad.data(),changed));bad=combined0;bad[12]+=2;assert(!sky::Read(projection0.data(),bad.data(),changed));bad=combined0;bad[13]+=300;assert(!sky::Read(projection0.data(),bad.data(),changed));bad=combined0;bad[1]=INFINITY;assert(!sky::Read(projection0.data(),bad.data(),changed));
 std::cout<<"Offset sky PASS: paired captured matrices preserve world-up10 offset after camera translation/yaw; static/same-frame/foreign/stale/height/object-scale/horizontal/NaN guards\n";
}
