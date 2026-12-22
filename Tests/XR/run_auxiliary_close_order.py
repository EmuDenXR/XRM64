"""Check actual target-switch/retirement bodies against producer lifetime guards."""
from pathlib import Path
import sys
import subprocess

root = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(root / 'Tests/UI'))
from fixture_tools import compile_test

src = root / 'Source/3rdParty/mupen64plus-video-GLideN64/src'
out = root / 'Tests/XR/results'
out.mkdir(exist_ok=True)

def function(path, first, following):
    text = path.read_text(encoding='utf-8')
    return text[text.index(first):text.index(following, text.index(first))]

switch = function(src/'gDP.cpp', 'void gDPSetColorImage(', '\nvoid gDPSetTextureImage(')
retire = function(src/'FrameBuffer.cpp', 'void FrameBufferList::retireAuxiliaryCopyOnSwitch()', '\nvoid FrameBufferList::copyAux()')
fixture = r'''
#include <cstdint>
#include <cstdlib>
#include <vector>
#include <iostream>
using u32=std::uint32_t;using u16=std::uint16_t;
struct{struct{unsigned format=0,size=2,width=8,height=8,address=64;}colorImage;}gDP;
constexpr unsigned hack_Snap=1;
struct{struct{int enable=1,copyAuxToRDRAM=1;}frameBufferEmulation;struct{unsigned hacks=0;}generalEmulation;}config;
unsigned failures=0;std::vector<int> events;
void check(bool b){if(!b)++failures;}
void oldState(){check(gDP.colorImage.width==8&&gDP.colorImage.address==64);}
struct Buffer{unsigned m_startAddress=64;bool aux=true;
bool isAuxiliary(){return aux;}void updateEndAddress(){oldState();events.push_back(2);}}buffer;
struct Drawer{void flush(){oldState();events.push_back(1);}}drawer;
struct Window{Drawer&getDrawer(){return drawer;}}window;
Window&dwnd(){return window;}
struct FrameBufferList{
Buffer*m_pCurrent=&buffer;
void retireAuxiliaryCopyOnSwitch();
void removeBuffer(unsigned a){oldState();check(a==64);events.push_back(4);m_pCurrent=nullptr;}
void saveBuffer(unsigned a,u16,u16,unsigned w,bool){check(gDP.colorImage.address==a&&gDP.colorImage.width==w);events.push_back(5);}
}buffers;
FrameBufferList&frameBufferList(){return buffers;}
u32 RSP_SegmentToPhysical(u32 a){return a;}
void FrameBuffer_CopyToRDRAM(unsigned a,bool sync){oldState();check(a==64&&sync);events.push_back(3);}
#define LOG(...) ((void)0)
@RETIRE@
@SWITCH@
void reset(){gDP.colorImage={0,2,8,8,64};buffers.m_pCurrent=&buffer;buffer.aux=true;
config={};events.clear();}
int main(){
reset();gDPSetColorImage(0,2,320,128);
check(events==std::vector<int>({1,2,3,4,5}));
buffers.retireAuxiliaryCopyOnSwitch();check(events==std::vector<int>({1,2,3,4,5}));
reset();gDPSetColorImage(0,2,320,64);check(events==std::vector<int>({1,2,3,4,5}));
reset();gDPSetColorImage(0,2,641,128);check(events==std::vector<int>({5}));
reset();gDPSetColorImage(0,2,8,64);check(events==std::vector<int>({5}));
reset();config.generalEmulation.hacks=hack_Snap;gDPSetColorImage(0,2,320,128);check(events==std::vector<int>({5}));
reset();config.frameBufferEmulation.enable=0;gDPSetColorImage(0,2,320,128);check(events==std::vector<int>({5}));
reset();buffer.aux=false;gDPSetColorImage(0,2,320,128);check(events==std::vector<int>({5}));
reset();config.frameBufferEmulation.copyAuxToRDRAM=0;gDPSetColorImage(0,2,320,128);check(events==std::vector<int>({5}));
std::cout<<"failures="<<failures<<"\n";return failures?1:0;
}
'''
hook = switch[switch.index('if (width <= 640'):switch.index('gDP.colorImage.format = format;')]
if switch.count(hook)!=1:
    raise RuntimeError('Expected one production retirement guard')
wrong = switch.replace(hook,'').replace('\tframeBufferList().saveBuffer(', '\tframeBufferList().retireAuxiliaryCopyOnSwitch();\n\tframeBufferList().saveBuffer(',1)
for label, body in [('fixed',switch),('late',wrong)]:
    cpp=out/f'auxiliary_close_{label}.cpp';exe=out/f'auxiliary_close_{label}.exe'
    cpp.write_text(fixture.replace('@RETIRE@',retire).replace('@SWITCH@',body), encoding='utf-8')
    compile_test('-std=c++17',cpp,'-o',exe)
    r=subprocess.run([exe],capture_output=True,text=True,timeout=20,cwd=out)
    print(label,r.stdout.strip(),flush=True)
    if r.returncode!=(1 if label=='late' else 0) or not r.stdout.startswith('failures='):
        raise RuntimeError(f'{label} exited {r.returncode}: {r.stderr}')
print('PASS: production source state preserved until readback; late-read negative control fails')
