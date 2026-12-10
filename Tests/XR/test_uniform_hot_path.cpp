#include "RMGXRUniformLocations.h"
#include "fixtures/uniform_reference_122b.h"
#include <cassert>
#include <chrono>
#include <cstring>
#include <iostream>
#include <random>
#include <vector>
namespace fresh=rmgxr::uniform_locations;
namespace old=rmgxr::uniform_reference_122b;
struct Event{unsigned kind,a,b,c,d;bool operator==(const Event&e)const{return kind==e.kind&&a==e.a&&b==e.b&&c==e.c&&d==e.d;}};
static unsigned Bits(float f){unsigned v;std::memcpy(&v,&f,4);return v;}
int main(){fresh::Cache current;old::Cache previous;std::vector<Event>a,b;unsigned generation[1300]{};
 auto query=[&](std::vector<Event>&events,unsigned id,const char*name){unsigned slot=0;for(;slot<unsigned(fresh::Slot::Count);++slot)if(std::strcmp(name,fresh::Names[slot])==0)break;assert(slot<unsigned(fresh::Slot::Count));events.push_back({0,id,slot,generation[id],0});return (id+slot)%9==0?-1:int(id*10000+generation[id]*100+slot);};
 auto qA=[&](unsigned id,const char*n){return query(a,id,n);};auto qB=[&](unsigned id,const char*n){return query(b,id,n);};
 auto iA=[&](int loc,int value){a.push_back({1,unsigned(loc),unsigned(value),0,0});};auto iB=[&](int loc,int value){b.push_back({1,unsigned(loc),unsigned(value),0,0});};
 auto fA=[&](int loc,const float*v){a.push_back({2,unsigned(loc),Bits(v[0]),Bits(v[1]),Bits(v[2])});};auto fB=[&](int loc,const float*v){b.push_back({2,unsigned(loc),Bits(v[0]),Bits(v[1]),Bits(v[2])});};
 std::mt19937 rng(12203);unsigned queries=0,uploads=0;
 for(unsigned step=0;step<150000;++step){a.clear();b.clear();const unsigned id=step%5?17:unsigned(rng()%1200),slot=unsigned(rng()%unsigned(old::Slot::Count)),op=unsigned(rng()%10);
  if(op==0){++generation[id];current.Register(id);previous.Register(id);}
  else if(op==1){current.Remove(id);previous.Remove(id);}
  else if(op<5){const int value=int(rng()%3);current.SetInteger(id,fresh::Slot(slot),value,qA,iA);previous.SetInteger(id,old::Slot(slot),value,qB,iB);}
  else if(op<8){float v[3]{float(step%7),0,float(step%3)};if(step%31==0)v[1]=-0.f;if(step%47==0){unsigned nan=0x7fc01234;std::memcpy(&v[0],&nan,4);}current.SetFloat3(id,fresh::Slot(slot),v,qA,fA);previous.SetFloat3(id,old::Slot(slot),v,qB,fB);}
  else assert(current.Get(id,fresh::Slot(slot),qA)==previous.Get(id,old::Slot(slot),qB));
  assert(a==b);for(const auto&e:a){queries+=e.kind==0;uploads+=e.kind!=0;}
 }
 // A query for an unregistered ID can register it before SetInteger's
 // second lookup. Preserve that defined callback/lifetime ordering too.
 {fresh::Cache x;old::Cache y;unsigned uploadsX=0,uploadsY=0,queriesX=0,queriesY=0;
  auto qx=[&](unsigned id,const char*){++queriesX;if(queriesX==1)x.Register(id);return 5;};
  auto qy=[&](unsigned id,const char*){++queriesY;if(queriesY==1)y.Register(id);return 5;};
  for(unsigned i=0;i<4;++i){x.SetInteger(17,fresh::Slot::NativeCameraEnabled,1,qx,[&](int,int){++uploadsX;});y.SetInteger(17,old::Slot::NativeCameraEnabled,1,qy,[&](int,int){++uploadsY;});}
  assert(queriesX==queriesY&&uploadsX==uploadsY);
 }
 // Warm-pointer lifetime: copying or moving must not retain another map's node.
 current.Register(77);previous.Register(77);a.clear();b.clear();assert(current.Get(77,fresh::Slot::ScreenDepth,qA)==previous.Get(77,old::Slot::ScreenDepth,qB));assert(a==b);
 fresh::Cache clone=current;old::Cache reference=previous;current.Remove(77);previous.Remove(77);
 a.clear();b.clear();assert(clone.Get(77,fresh::Slot::ScreenDepth,qA)==reference.Get(77,old::Slot::ScreenDepth,qB));assert(a==b);
 current=clone;previous=reference;clone.Remove(77);reference.Remove(77);a.clear();b.clear();assert(current.Get(77,fresh::Slot::ScreenDepth,qA)==previous.Get(77,old::Slot::ScreenDepth,qB));assert(a==b);
 fresh::Cache moved(std::move(current));old::Cache movedRef(std::move(previous));a.clear();b.clear();assert(moved.Get(77,fresh::Slot::ScreenDepth,qA)==movedRef.Get(77,old::Slot::ScreenDepth,qB));assert(a==b);
 current=std::move(moved);previous=std::move(movedRef);a.clear();b.clear();assert(current.Get(77,fresh::Slot::ScreenDepth,qA)==previous.Get(77,old::Slot::ScreenDepth,qB));assert(a==b);
 for(unsigned id=1;id<=514;++id){current.Register(id);previous.Register(id);}a.clear();b.clear();current.Get(514,fresh::Slot::ScreenDepth,qA);previous.Get(514,old::Slot::ScreenDepth,qB);current.Register(1000);previous.Register(1000);assert(current.Get(1,fresh::Slot::ScreenDepth,qA)==previous.Get(1,old::Slot::ScreenDepth,qB));assert(a==b);
 fresh::Cache fast;old::Cache slow;fast.Register(17);slow.Register(17);volatile unsigned runtimeId=17;unsigned q1=0,q2=0,u1=0,u2=0;auto qa=[&](unsigned,const char*){++q1;return 3;};auto qb=[&](unsigned,const char*){++q2;return 3;};auto ua=[&](int,int){++u1;};auto ub=[&](int,int){++u2;};
 const auto start=std::chrono::steady_clock::now();for(unsigned n=0;n<500000;++n){const auto id=runtimeId;fast.SetInteger(id,fresh::Slot::NativeCameraEnabled,n%2,qa,ua);assert(fast.Get(id,fresh::Slot::DirectProjectionEnabled,qa)==3);}const auto middle=std::chrono::steady_clock::now();for(unsigned n=0;n<500000;++n){const auto id=runtimeId;slow.SetInteger(id,old::Slot::NativeCameraEnabled,n%2,qb,ub);assert(slow.Get(id,old::Slot::DirectProjectionEnabled,qb)==3);}const auto end=std::chrono::steady_clock::now();assert(q1==q2&&u1==u2);
 std::cout<<"Uniform hot path PASS:150000 exact query/upload event traces; "<<queries<<" location queries and "<<uploads<<" uploads unchanged; missing/unregistered/eviction/relink/copy/move guards. Synthetic CPU fast="<<std::chrono::duration<double,std::milli>(middle-start).count()<<"ms old="<<std::chrono::duration<double,std::milli>(end-middle).count()<<"ms (not game FPS).\n";
}
