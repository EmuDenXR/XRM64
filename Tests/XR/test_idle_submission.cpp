#include "IdleSubmission.hpp"
#include <cassert>
#include <limits>
#include <iostream>
using rmgxr::idle_submission::Coalesce;
int main(){
 assert(Coalesce(true,101,100,6944444));
 assert(Coalesce(true,106.944443,100,6944444));
 assert(!Coalesce(true,106.944444,100,6944444));
 assert(!Coalesce(true,107,100,6944444));
 assert(!Coalesce(false,101,100,6944444));
 assert(!Coalesce(true,99,100,6944444));
 assert(!Coalesce(true,101,0,6944444));
 assert(!Coalesce(true,101,100,0));
 assert(!Coalesce(true,101,100,-1));
 assert(!Coalesce(true,101,100,100000001));
 assert(!Coalesce(true,101,100,999999));
 assert(Coalesce(true,119.99,100,100000000));
 assert(!Coalesce(true,120,100,100000000));
 assert(!Coalesce(true,std::numeric_limits<double>::quiet_NaN(),100,6944444));
 assert(!Coalesce(true,101,std::numeric_limits<double>::infinity(),6944444));
 // Idle callbacks cannot postpone the heartbeat by moving the last submit time.
 unsigned skipped=0,submitted=0;double last=100;
 for(unsigned tick=1;tick<=100;++tick){const double now=100+tick;
  if(Coalesce(true,now,last,6944444))++skipped;else{++submitted;last=now;}}
 assert(skipped==86&&submitted==14);
 std::cout<<"Idle submission PASS: one-period boundary, finite/valid time guards, 20ms heartbeat cap, repeated idle callbacks cannot postpone heartbeat\n";
}
