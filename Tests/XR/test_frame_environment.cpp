#include "RMGXRFrameEnvironment.h"
#include <cassert>
#include <iostream>
using namespace rmgxr::frame_environment;
int main(){
 Cache c;unsigned queries=0;std::string value="0";bool present=true;auto read=[&](const char*)->const char*{++queries;return present?value.c_str():nullptr;};
 assert(std::string(c.Get(Key::LEGACY_2D,read))=="0");value="1";assert(std::string(c.Get(Key::LEGACY_2D,read))=="1"&&queries==2);
 c.Activate();for(unsigned i=0;i<10000;++i)assert(std::string(c.Get(Key::LEGACY_2D,read))=="1");assert(queries==3);
 value="0";assert(std::string(c.Get(Key::LEGACY_2D,read))=="1");c.NextFrame();assert(std::string(c.Get(Key::LEGACY_2D,read))=="0"&&queries==4);
 present=false;assert(!c.Get(Key::SHARED_2D,read));assert(!c.Get(Key::SHARED_2D,read));assert(queries==5);present=true;value="";c.NextFrame();assert(c.Get(Key::SHARED_2D,read)&&!*c.Get(Key::SHARED_2D,read));assert(queries==6);
 c.Reset();value="changed";assert(std::string(c.Get(Key::LEGACY_2D,read))=="changed"&&queries==7);
 Cache triangle;triangle.Activate();unsigned triangleQueries=0;
 auto enabled=[&](const char*)->const char*{++triangleQueries;return "1";};
 for(unsigned i=0;i<20000;++i)for(auto key:{Key::NATIVE_UNCLIPPED,Key::NATIVE_CAMERA,Key::DIRECT_EYES,Key::NATIVE_BILLBOARDS})assert(*triangle.Get(key,enabled)=='1');
 assert(triangleQueries==4);triangle.NextFrame();assert(*triangle.Get(Key::NATIVE_UNCLIPPED,enabled)=='1'&&triangleQueries==5);
 Cache sky;sky.Activate();unsigned skyQueries=0;
 auto skyRead=[&](const char*)->const char*{++skyQueries;return "1";};
 for(unsigned draw=0;draw<10000;++draw)
  for(auto key:{Key::PROJECTIVE_SKY,Key::FLAT_REPEAT,Key::RASTER_PANORAMA})assert(*sky.Get(key,skyRead)=='1');
 assert(skyQueries==3);
 sky.NextFrame();assert(*sky.Get(Key::PROJECTIVE_SKY,skyRead)=='1'&&skyQueries==4);
 Cache feature;feature.Activate();unsigned calls=0;
 const Key keys[]={Key::SCENE_SURFACE,Key::CLOUD_OVERSCAN,Key::CLOUD_NO_REPEAT,Key::STABLE_CLOUDS,Key::SOURCE_EPOCH};
 const char* expected[]={"RMG_XR_EXPERIMENTAL_SCENE_SURFACE","RMG_XR_EXPERIMENTAL_CLOUD_OVERSCAN","RMG_XR_EXPERIMENTAL_CLOUD_NO_REPEAT","RMG_XR_EXPERIMENTAL_STABLE_CLOUDS","RMG_XR_EXPERIMENTAL_SOURCE_EPOCH"};
 for(unsigned frame=0;frame<3;++frame){
   for(unsigned draw=0;draw<5000;++draw)for(unsigned i=0;i<5;++i){
     const char* got=feature.Get(keys[i],[&](const char* name)->const char*{
       assert(std::string(name)==expected[i]);++calls;return frame==0?nullptr:frame==1?"1":"0";});
     if(frame==0)assert(!got);else assert(std::string(got)==(frame==1?"1":"0"));
   }
   assert(calls==5*(frame+1));feature.NextFrame();
 }
 std::cout<<"Frame environment PASS: inactive reads remain live; 10000 active reads use one environment query; missing vs empty preserved, mid-frame changes refresh at boundary, reset restores immediate reads\n";
}
