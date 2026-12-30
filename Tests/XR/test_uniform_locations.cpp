#include "RMGXRUniformLocations.h"
#include <cassert>
#include <iostream>
#include <string>
using namespace rmgxr::uniform_locations;
int main(){
 Cache c;unsigned calls=0;int generation=10;
 auto query=[&](unsigned id,const char*name){++calls;return std::string(name)=="uRMGXRNativeCameraEnabled"?-1:int(id)+generation;};
 c.Register(7);for(unsigned i=0;i<2000;++i){assert(c.Get(7,Slot::DirectProjectionEnabled,query)==17);assert(c.Get(7,Slot::NativeCameraEnabled,query)==-1);}assert(calls==2);
 c.Register(8);assert(c.Get(8,Slot::DirectProjectionEnabled,query)==18&&calls==3);
 c.Remove(7);generation=40;c.Register(7);assert(c.Get(7,Slot::DirectProjectionEnabled,query)==47&&calls==4);
 c.Remove(7);assert(c.Get(7,Slot::DirectProjectionEnabled,query)==47);assert(c.Get(7,Slot::DirectProjectionEnabled,query)==47&&calls==6);
 c.Register(8);generation=90;assert(c.Get(8,Slot::DirectProjectionEnabled,query)==98&&calls==7);
 for(unsigned i=1;i<1026;++i)c.Register(i);assert(c.Get(1025,Slot::DirectProjectionEnabled,query)==1115);assert(c.Get(1,Slot::DirectProjectionEnabled,query)==91);
 // At capacity a relink resets only its own lifetime. One new program evicts
 // one oldest record; the other 511 locations stay warm instead of all flushing.
 Cache pressure;unsigned pressureQueries=0;auto pressureQuery=[&](unsigned id,const char*){++pressureQueries;return int(id);};
 for(unsigned id=1;id<=512;++id){pressure.Register(id);assert(pressure.Get(id,Slot::DirectProjectionEnabled,pressureQuery)==int(id));}
 assert(pressureQueries==512);pressure.Register(512);
 for(unsigned id=1;id<=512;++id)assert(pressure.Get(id,Slot::DirectProjectionEnabled,pressureQuery)==int(id));assert(pressureQueries==513);
 pressure.Register(513);assert(pressure.Get(513,Slot::DirectProjectionEnabled,pressureQuery)==513);assert(pressureQueries==514);
 for(unsigned id=2;id<=512;++id)assert(pressure.Get(id,Slot::DirectProjectionEnabled,pressureQuery)==int(id));assert(pressureQueries==514);
 pressure.Get(1,Slot::DirectProjectionEnabled,pressureQuery);pressure.Get(1,Slot::DirectProjectionEnabled,pressureQuery);assert(pressureQueries==516);
 Cache flags;unsigned uploads=0;int last=-1;
 auto flagQuery=[](unsigned,const char*){return 3;};
 auto upload=[&](int location,int value){assert(location==3);++uploads;last=value;};
 flags.Register(7);
 for(unsigned i=0;i<10000;++i)flags.SetInteger(7,Slot::NativeSbsEnabled,0,flagQuery,upload);
 assert(uploads==1&&last==0);
 flags.SetInteger(7,Slot::NativeSbsEnabled,1,flagQuery,upload);
 flags.SetInteger(7,Slot::NativeSbsEnabled,0,flagQuery,upload);assert(uploads==3&&last==0);
 for(unsigned i=0;i<10000;++i)flags.SetInteger(7,Slot::ScreenDepth,0,flagQuery,upload);
 assert(uploads==4);flags.SetInteger(7,Slot::ScreenDepth,1,flagQuery,upload);
 flags.SetInteger(7,Slot::ScreenDepth,0,flagQuery,upload);assert(uploads==6&&last==0);
 flags.Register(8);flags.SetInteger(8,Slot::ScreenDepth,0,flagQuery,upload);assert(uploads==7);
 flags.Register(7);flags.SetInteger(7,Slot::ScreenDepth,0,flagQuery,upload);assert(uploads==8);
 flags.Remove(7);for(unsigned i=0;i<2;++i)flags.SetInteger(7,Slot::ScreenDepth,0,flagQuery,upload);assert(uploads==10);
 flags.Register(7);for(unsigned i=0;i<2;++i)flags.SetInteger(7,Slot::NativeCameraEnabled,0,flagQuery,upload);assert(uploads==11);
 flags.SetInteger(7,Slot::ScreenDepth,0,[](unsigned,const char*){return -1;},upload);assert(uploads==11);
 flags.Register(9);for(unsigned i=10;i<1035;++i)flags.Register(i);
 for(unsigned i=0;i<2;++i)flags.SetInteger(9,Slot::ScreenDepth,0,flagQuery,upload);assert(uploads==13);
 // Layer support is queried once per linked program, including absent uniforms.
 Cache layers;unsigned layerQueries=0;int layerLocation=0;
 auto queryLayer=[&](unsigned id,const char* name){
  assert(id==77&&std::string(name)=="uRMGXRLayerBase");
  ++layerQueries;return layerLocation;
 };
 for(int location:{0,-1,12}){
  layers.Register(77);layerLocation=location;
  for(int n=0;n<1000;++n)assert(layers.Get(77,Slot::LayerBase,queryLayer)==location);
 }
 assert(layerQueries==3);
 layers.Remove(77);
 for(int n=0;n<2;++n)assert(layers.Get(77,Slot::LayerBase,queryLayer)==12);
 assert(layerQueries==5);
 // A layered draw selects both eyes immediately. Failed pairing keeps the
 // scalar gate, and separate eye passes retain their individual selectors.
 static_assert(NativeCameraSelector(true,true,0,true)==6);
 static_assert(NativeCameraSelector(true,false,0,true)==1);
 static_assert(NativeCameraSelector(true,true,0,false)==4);
 static_assert(NativeCameraSelector(true,true,1,false)==5);
 static_assert(NativeCameraSelector(false,false,0,false)==0);
 // All new owned gates preserve transitions and skip identical requests.
 Cache gates;gates.Register(77);unsigned sent=0;
 for(auto slot:{Slot::NativeCameraEnabled,Slot::DirectProjectionEnabled,Slot::CloudEnabled,Slot::GradientEnabled,Slot::BackdropEdges}){
  for(int i=0;i<1000;++i)gates.SetInteger(77,slot,0,flagQuery,[&](int,int){++sent;});
  gates.SetInteger(77,slot,1,flagQuery,[&](int,int){++sent;});
  gates.SetInteger(77,slot,0,flagQuery,[&](int,int){++sent;});
 }
 assert(sent==15); // 5010 requests, every 0 -> 1 -> 0 transition retained
 unsigned vectors=0;float depth[3]{};auto vecUpload=[&](int,const float*){++vectors;};
 for(int i=0;i<10000;++i)gates.SetFloat3(77,Slot::PrimitiveClipDepth,depth,flagQuery,vecUpload);
 assert(vectors==1);depth[2]=1;gates.SetFloat3(77,Slot::PrimitiveClipDepth,depth,flagQuery,vecUpload);
 depth[2]=0;gates.SetFloat3(77,Slot::PrimitiveClipDepth,depth,flagQuery,vecUpload);assert(vectors==3);
 depth[0]=-0.f;gates.SetFloat3(77,Slot::PrimitiveClipDepth,depth,flagQuery,vecUpload);assert(vectors==4);
 gates.Register(77);gates.SetFloat3(77,Slot::PrimitiveClipDepth,depth,flagQuery,vecUpload);assert(vectors==5);
 gates.Remove(77);for(int i=0;i<2;++i)gates.SetFloat3(77,Slot::PrimitiveClipDepth,depth,flagQuery,vecUpload);assert(vectors==7);
 for(int i=0;i<2;++i)gates.SetFloat3(77,Slot::ScreenXYClip,depth,flagQuery,vecUpload);assert(vectors==9);
 std::cout<<"Uniform cache PASS: locations/lifetime/missing/reuse/eviction; 20000 same-value owned integer requests upload twice; transitions preserved; other slots and unregistered programs always upload\n";
}
