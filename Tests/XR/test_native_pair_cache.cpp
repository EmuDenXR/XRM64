#include "RMGXRUniformLocations.h"
#include <cassert>
#include <iostream>
using rmgxr::uniform_locations::Cache;
int main(){
 Cache c;std::array<float,16>l{},r{};l[0]=r[0]=1;r[12]=.1f;
 unsigned queries=0,uploads=0;
 auto query=[&](unsigned,const char*name){assert(std::strcmp(name,"uRMGXRNativeClipPair[0]")==0);++queries;return 9;};
 auto upload=[&](int loc,const float*values){assert(loc==9);++uploads;assert(std::memcmp(values,l.data(),64)==0&&std::memcmp(values+16,r.data(),64)==0);};
 assert(!c.TryNativePair(7,l.data(),r.data(),query,upload)&&queries==0&&uploads==0);
 c.Register(7);
 for(unsigned i=0;i<10000;++i)assert(c.TryNativePair(7,l.data(),r.data(),query,upload));
 assert(queries==1&&uploads==1);
 r[12]=.2f;assert(c.TryNativePair(7,l.data(),r.data(),query,upload)&&uploads==2);
 l[1]=-0.f;assert(c.TryNativePair(7,l.data(),r.data(),query,upload)&&uploads==3);
 unsigned nan=0x7fc01234;std::memcpy(&r[3],&nan,4);
 assert(c.TryNativePair(7,l.data(),r.data(),query,upload)&&uploads==4);
 assert(c.TryNativePair(7,l.data(),r.data(),query,upload)&&uploads==4);
 Cache copy=c;c.Remove(7);assert(copy.TryNativePair(7,l.data(),r.data(),query,upload)&&uploads==4);
 Cache moved=std::move(copy);assert(moved.TryNativePair(7,l.data(),r.data(),query,upload)&&uploads==4);
 moved.Register(7);assert(moved.TryNativePair(7,l.data(),r.data(),query,upload)&&uploads==5&&queries==2);
 Cache missing;missing.Register(8);unsigned misses=0;
 for(unsigned i=0;i<10;++i)assert(!missing.TryNativePair(8,l.data(),r.data(),[&](unsigned,const char*){++misses;return -1;},upload));
 assert(misses==1&&uploads==5);
 for(unsigned id=9;id<530;++id)moved.Register(id);
 assert(!moved.TryNativePair(7,l.data(),r.data(),query,upload));
 moved.Register(7);assert(moved.TryNativePair(7,l.data(),r.data(),query,upload)&&uploads==6);
 std::cout<<"Native pair cache PASS: 10000 identical setups/one upload, exact both-eye changes/signedzero/NaN, unregistered/legacy decline, relink/delete/FIFO/copy/move lifetimes\n";
}
