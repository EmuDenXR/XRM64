#include <cassert>
#include <iostream>
#include "RMGXRSharedRasterPolicy.h"
namespace s=rmgxr::shared_raster;
int main(){
 s::ImageRange selected{1041024,1194623,320,240,false};
 assert(s::CpuDisplayUpload(true,true,1041024,1041024,320,237,selected,237));
 assert(rmgxr::two_d::SourceOnlyTarget(320,400)); // Stale gDP state remains auxiliary absent proof.
 assert(!s::CpuDisplayUpload(false,true,1041024,1041024,320,237,selected,237));
 assert(!s::CpuDisplayUpload(true,false,1041024,1041024,320,237,selected,237));
 assert(!s::CpuDisplayUpload(true,true,1041026,1041024,320,237,selected,237));
 assert(!s::CpuDisplayUpload(true,true,1041024,1041026,320,237,selected,237));
 assert(!s::CpuDisplayUpload(true,true,1041024,1041024,400,237,selected,237));
 assert(!s::CpuDisplayUpload(true,true,1041024,1041024,320,237,selected,236));
 selected.depth=true;assert(!s::CpuDisplayUpload(true,true,1041024,1041024,320,237,selected,237));selected.depth=false;
 selected.height=200;assert(!s::CpuDisplayUpload(true,true,1041024,1041024,320,237,selected,237));selected.height=240;
 selected.end=selected.start;assert(!s::CpuDisplayUpload(true,true,1041024,1041024,320,237,selected,237));
 // Transparent CPU delta on the selected VI raster, origin inset by one scanline.
 selected={4040704,4193663,320,239,false};
 assert(s::CpuRasterDeltaUpload(false,true,false,4041344,320,240,2,selected,240));
 assert(!s::CpuRasterDeltaUpload(true,true,false,4041344,320,240,2,selected,240));
 assert(!s::CpuRasterDeltaUpload(false,false,false,4041344,320,240,2,selected,240));
 assert(!s::CpuRasterDeltaUpload(false,true,true,4041344,320,240,2,selected,240));
 assert(!s::CpuRasterDeltaUpload(false,true,false,4041345,320,240,2,selected,240));
 assert(!s::CpuRasterDeltaUpload(false,true,false,4040704+320*2*3,320,240,2,selected,240));
 assert(!s::CpuRasterDeltaUpload(false,true,false,4041344,320,240,2,selected,120));
 selected.depth=true;assert(!s::CpuRasterDeltaUpload(false,true,false,4041344,320,240,2,selected,240));selected.depth=false;
 // Captured double buffering: live register still names front, native frame is lastOrigin.
 assert(s::CpuRasterDeltaUpload(false,true,false,3887744,320,240,2,selected,240,4041344));
 assert(!s::CpuRasterDeltaUpload(false,true,false,3887744,320,240,2,selected,240,4041345));
 assert(!s::CpuRasterDeltaUpload(false,true,false,3887744,320,240,2,selected,240,0));
 // CPU draw destination is explicit; last RDP color state may name the other buffer.
 rmgxr::two_d::UiTarget cpuTarget{320,240,320,false,2,false,false};
 assert(s::CpuRasterDeltaCanvas(true,true,false,false,cpuTarget));
 assert(!s::CpuRasterDeltaCanvas(true,false,false,false,cpuTarget));
 assert(!s::CpuRasterDeltaCanvas(true,true,true,false,cpuTarget));
 assert(!s::CpuRasterDeltaCanvas(true,true,false,true,cpuTarget));
 assert(!s::CpuRasterDeltaCanvas(false,true,false,false,cpuTarget));
 cpuTarget.depthTarget=true;assert(!s::CpuRasterDeltaCanvas(true,true,false,false,cpuTarget));cpuTarget.depthTarget=false;
 cpuTarget.colorWidth=64;assert(!s::CpuRasterDeltaCanvas(true,true,false,false,cpuTarget));
 // Internal resolves still win before source-image routing.
 assert(rmgxr::two_d::Resolve({0,true,false,false,true,false,false})==rmgxr::two_d::Role::Resolve);
 std::cout<<"CPU presentation PASS: live VI origin/main-width/full-height proof, stale color width retained; normal upload/foreign origin/depth/range/partial/invalid target guards, resolve priority\n";
}
