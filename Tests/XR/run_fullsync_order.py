"""Exercise the actual gDPFullSync body with a deferred-write/lifetime model.

This checks CPU submission/readback ordering, not GPU accuracy or ROM scoring.
The previous ordering must fail the same fixture (negative control).
"""
from pathlib import Path
import sys
import subprocess

root = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(root / 'Tests/UI'))
from fixture_tools import compile_test

source = root / 'Source/3rdParty/mupen64plus-video-GLideN64/src/gDP.cpp'
text = source.read_text(encoding='utf-8')
start = text.index('void gDPFullSync()')
end = text.index('\nvoid gDPTileSync()', start)
body = text[start:end]
out = root / 'Tests/XR/results'
out.mkdir(exist_ok=True)
fixture = r'''
#include <cstdint>
#include <iostream>
#include <vector>
#include "TinyCopyProbe.h"
#include "RMGXRDK64PhotoDepth.h"
#include "RMGXRTooieReadback.h"
#include "RMGXRPerfTiming.h"
std::uint8_t header[64]{}, *HEADER = header;
using u32=uint32_t;
std::uint8_t ram[0x800000]{},*RDRAM=ram;u32 RDRAMSize=sizeof(ram)-1;
namespace Config { enum {ctDisable=0,ctSync=1,cdDisable=0}; }
struct {
 struct {int copyAuxToRDRAM=0,copyToRDRAM=1,copyDepthToRDRAM=1;} frameBufferEmulation;
 struct {unsigned hacks=0;} generalEmulation;
 struct {bool threadedVideo=false;} video;
} config;
constexpr unsigned hack_subscreen=64;
struct {struct{u32 address=0;}colorImage;}gDP;
struct {bool LLE=false;}RSP;
namespace FBInfo {struct {bool supported=false;bool isSupported(){return supported;}}fbInfo;}
unsigned failures=0; bool pending=true,alive=true;int pixels=0,readPixelsValue=-1;
unsigned flushes=0,interrupts=0,colorCopies=0,depthCopies=0,auxCopies=0;
std::vector<int> events;
void check(bool ok){if(!ok)++failures;}
struct FrameBuffer{
 u32 m_startAddress=0, m_width=320, m_height=240, m_size=2;
 void copyDepthTexture(){check(!pending);events.push_back(5);}
 bool isAuxiliary(){return false;}
}buffer;
struct Buffers{
 void copyAux(){check(alive&&!pending);readPixelsValue=pixels;++auxCopies;events.push_back(2);}
 void removeAux(){check(!pending);alive=false;events.push_back(3);}
 void updateCurrentBufferEndAddress(){check(!pending);events.push_back(4);}
 FrameBuffer* getCurrent(){return alive?&buffer:nullptr;}
}buffers;
Buffers&frameBufferList(){return buffers;}
struct Drawer{void flush(){check(alive);pending=false;pixels=42;++flushes;events.push_back(0);}
 void dropRenderState(){check(!pending);events.push_back(1);}}drawer;
struct Window{Drawer&getDrawer(){return drawer;}u32 getBuffersSwapCount() const{return 42;}}window;
Window&dwnd(){return window;}
void FrameBuffer_CopyToRDRAM(u32,bool sync){
 check(!pending&&sync);
 check(!rmgxr::tooie_readback::request.address);
 ++colorCopies;events.push_back(6);
}
void FrameBuffer_CopyDepthBuffer(u32){check(!pending);++depthCopies;events.push_back(7);}
u32 mi=0,dpc=0xffffffff;
struct{u32*MI_INTR=&mi;u32*DPC_STATUS=&dpc;}REG;
constexpr u32 MI_INTR_DP=0x20;
void CheckInterrupts(){check(!pending);check((mi&MI_INTR_DP)!=0);++interrupts;events.push_back(8);}
#define DebugMsg(...) ((void)0)
#define LOG(...) ((void)0)
@BODY@
void reset(){pending=true;alive=true;pixels=0;readPixelsValue=-1;events.clear();mi=0;dpc=0xffffffff;}
int main(){
 config.frameBufferEmulation.copyAuxToRDRAM=1;
 reset();gDPFullSync();
 check(readPixelsValue==42);check(events==std::vector<int>({0,1,2,3,4,8}));
 config.frameBufferEmulation.copyAuxToRDRAM=0;RSP.LLE=true;
 // An unrelated automatic copy must not inherit or replace an outer request.
 auto& request=rmgxr::tooie_readback::request;
 request={3916928,40};
 reset();gDPFullSync();
 check(request.address==3916928 && request.frame==40);
 request={};
 check(events==std::vector<int>({0,1,4,5,6,7,8}));
 FBInfo::fbInfo.supported=true;
 reset();gDPFullSync();
 check(events==std::vector<int>({0,1,4,5,8}));
 check(flushes==3&&interrupts==3&&auxCopies==1&&colorCopies==1&&depthCopies==1);
 check((dpc&(0x020|0x040|0x008))==0);
 // A zero preset stays zero through viewfinder entry, capture and exit.
 auto put=[](std::uint8_t* p,u32 value){std::memcpy(p,&value,4);};
 put(header+0x10,0xec58eabf);put(header+0x14,0xad7c7169);
 put(ram+0x755318,6u<<24);put(ram+0x7fbb4c,0x80476b00);
 put(ram+0x476b58,5);
 config.frameBufferEmulation.copyDepthToRDRAM=0;
 FBInfo::fbInfo.supported=false;
 for(unsigned action : {79u,5u,101u,5u,3u,12u}){
    put(ram+0x476c54,action<<24);
    const auto before=depthCopies;
    reset();gDPFullSync();
    check(depthCopies==before+(action==5 || action==101));
    check(config.frameBufferEmulation.copyDepthToRDRAM==0);
 }
 std::cout<<"failures="<<failures<<"\n";
 return failures?1:0;
}
'''
old_order = '''\tif (config.frameBufferEmulation.copyAuxToRDRAM != 0) {
\t\tframeBufferList().copyAux();
\t\tframeBufferList().removeAux();
\t}
\tdwnd().getDrawer().flush();
\tdwnd().getDrawer().dropRenderState();'''
begin = body.index('\t// Submit deferred source texrects')
finish = body.index('\n\tframeBufferList().updateCurrentBufferEndAddress();', begin)
previous = body[:begin] + old_order + '\n' + body[finish:]
for label, implementation, expected in [('fixed', body, 0), ('previous', previous, 1)]:
    cpp = out / f'fullsync_order_{label}.cpp'
    exe = out / f'fullsync_order_{label}.exe'
    cpp.write_text(fixture.replace('@BODY@', implementation), encoding='utf-8')
    compile_test('-std=c++17', '-I'+str(root / 'Source/3rdParty/RMGXRDiagnostics'),
                 '-I'+str(source.parent),
                 cpp, '-o', exe)
    result = subprocess.run([exe], capture_output=True, text=True, timeout=20, cwd=out)
    print(label, result.stdout.strip(), flush=True)
    if result.returncode != expected or not result.stdout.startswith('failures='):
        raise RuntimeError(f'{label} exited {result.returncode}: {result.stderr}')
print('PASS: production FullSync ordering and failing previous-order control')
