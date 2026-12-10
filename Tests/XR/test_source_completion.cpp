#include "RMGXRSourceCompletion.h"
#include <cassert>
#include <iostream>
int main(){using rmgxr::source_completion::Policy;Policy p;
 assert(!p.Defer(true,2));
 // Captured2159: verified clear + one COPY before VI, world in2160.
 // This used to reset ownership and publish an almost empty eye pair.
 p.Begin(1);assert(p.Defer(true,2));assert(!p.BeforeClear());assert(p.active&&!p.world);
 p.World(1);assert(p.Defer(true,2));assert(p.BeforeClear());p.Reset();
 // Background-only and missing-world epochs remain bounded as well.
 p.Begin(1);for(int i=0;i<4;++i)assert(p.Defer(true,2));assert(!p.Defer(true,2));assert(!p.BeforeClear());
 p.Begin(1);p.World(1);assert(!p.Defer(true,1));assert(!p.BeforeClear()); // same displayed image
 p.Begin(1);p.World(1);assert(p.Defer(true,2));assert(p.BeforeClear());
 p.Reset();assert(!p.BeforeClear()); // one submission, no duplicate callback
 p.Begin(1);p.World(1);for(int i=0;i<4;++i)assert(p.Defer(true,2));assert(!p.Defer(true,2));
 p.Begin(1);p.World(1);p.World(3);assert(!p.Defer(true,2)); // ambiguous multi-target world
 p.Begin(1);p.World(1);assert(!p.Defer(false,0)); // unknown displayed buffer
 p.Begin(1);p.World(1);assert(p.Defer(true,2));p.Begin(3);assert(!p.BeforeClear());assert(!p.world);
 std::cout<<"Source completion ownership, bounded hold and fallback PASS\n";
}
