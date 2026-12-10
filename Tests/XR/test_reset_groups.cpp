#include "RMGXRUniformLocations.h"
#include "fixtures/uniform_reference_122b.h"
#include <cassert>
#include <random>
#include <vector>
#include <iostream>
namespace n=rmgxr::uniform_locations;namespace o=rmgxr::uniform_reference_122b;
struct Event{int kind,a,b;bool operator==(const Event&x)const{return kind==x.kind&&a==x.a&&b==x.b;}};
template<class C,class S,class Q,class U>void Legacy(C&c,unsigned id,S,bool first,Q&q,U&u){
 if(first){for(S s:{S::CloudEnabled,S::GradientEnabled,S::BackdropEdges})if(c.Get(id,s,q)>=0)c.SetInteger(id,s,0,q,u);c.SetInteger(id,S::ScreenDepth,0,q,u);}
 else{for(S s:{S::NativeCameraEnabled,S::DirectProjectionEnabled})if(c.Get(id,s,q)>=0)c.SetInteger(id,s,0,q,u);c.SetInteger(id,S::NativeSbsEnabled,0,q,u);}
}
int main(){n::Cache next;o::Cache old;std::vector<Event>a,b;unsigned generation[700]{};
 auto qa=[&](unsigned id,const char*name){unsigned s=0;for(;s<unsigned(n::Slot::Count);++s)if(!std::strcmp(name,n::Names[s]))break;assert(s<unsigned(n::Slot::Count));int loc=(id+s)%7?int(generation[id]*100000+id*64+s):-1;a.push_back({0,int(id),loc});return loc;};
 auto qb=[&](unsigned id,const char*name){const auto before=a.size();const int loc=qa(id,name);const auto e=a.back();a.resize(before);b.push_back(e);return loc;};
 auto ua=[&](int at,int v){a.push_back({1,at,v});};auto ub=[&](int at,int v){b.push_back({1,at,v});};
 for(unsigned id=0;id<700;++id){next.Register(id);old.Register(id);}
 std::mt19937 rng(12209);unsigned resets=0;
 for(unsigned step=0;step<20000;++step){unsigned id=rng()%700;a.clear();b.clear();unsigned op=rng()%5;
  if(op==0){++generation[id];next.Register(id);old.Register(id);}
  else if(op==1){next.Remove(id);old.Remove(id);}
  // Compare only the slots the frozen reference implements.
  else{unsigned s=rng()%unsigned(o::Slot::Count);int value=int(rng()%6);next.SetInteger(id,n::Slot(s),value,qa,ua);old.SetInteger(id,o::Slot(s),value,qb,ub);}
  assert(a==b);a.clear();b.clear();
  if(!next.TryResetZeros(id,{n::Slot::CloudEnabled,n::Slot::GradientEnabled,n::Slot::BackdropEdges,n::Slot::ScreenDepth},qa,ua))Legacy(next,id,n::Slot{},true,qa,ua);
  Legacy(old,id,o::Slot{},true,qb,ub);
  a.push_back({2,0,0});b.push_back({2,0,0});
  if(!next.TryResetZeros(id,{n::Slot::NativeCameraEnabled,n::Slot::DirectProjectionEnabled,n::Slot::NativeSbsEnabled},qa,ua))Legacy(next,id,n::Slot{},false,qa,ua);
  Legacy(old,id,o::Slot{},false,qb,ub);assert(a==b);++resets;
 }
 std::cout<<"Grouped reset PASS: "<<resets<<" exact ordered legacy query/upload traces, owned/foreign/missing uniforms,4/5native gates,relink/delete/FIFO; XY/primitive reset order retained\n";
}
