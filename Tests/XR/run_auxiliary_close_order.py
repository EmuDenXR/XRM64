"""Check actual target-switch/retirement bodies against producer lifetime guards."""
from pathlib import Path
import os
import subprocess

root = Path(__file__).resolve().parents[2]
src = root / 'Source/3rdParty/mupen64plus-video-GLideN64/src'
out = root / 'Tests/XR/results'

def function(path, first, following):
    text = path.read_text()
    return text[text.index(first):text.index(following, text.index(first))]

switch = function(src/'gDP.cpp', 'void gDPSetColorImage(', '\nvoid gDPSetTextureImage(')
retire = function(src/'FrameBuffer.cpp', 'void FrameBufferList::retireAuxiliaryCopyOnSwitch()', '\nvoid FrameBufferList::copyAux()')
fixture = r'''
#include <cstdint>
#include <cstdlib>
#include <vector>
#include <iostream>
#include "@POLICY@"
using u32=std::uint32_t;using u16=std::uint16_t;
struct{struct{unsigned format=0,size=2,width=8,height=8,address=64;}colorImage;}gDP;
struct{struct{int enable=1,copyAuxToRDRAM=1;}frameBufferEmulation;}config;
unsigned failures=0;std::vector<int> events;
void check(bool b){if(!b)++failures;}
void oldState(){check(gDP.colorImage.width==8&&gDP.colorImage.address==64);}
struct Buffer{unsigned m_startAddress=64,m_width=8,m_height=8,m_rmgxrWriteCycles=4;bool aux=true;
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
void reset(){gDP.colorImage={0,2,8,8,64};buffers.m_pCurrent=&buffer;buffer.aux=true;buffer.m_rmgxrWriteCycles=4;
config.frameBufferEmulation.copyAuxToRDRAM=1;events.clear();}
int main(int argc,char**argv){
bool enabled=argc>1&&argv[1][0]=='1';
reset();gDPSetColorImage(0,2,320,128);
check(events==(enabled?std::vector<int>({1,2,3,4,5}):std::vector<int>({5})));
reset();gDPSetColorImage(0,2,8,64);check(events==std::vector<int>({5}));
reset();buffer.m_rmgxrWriteCycles=5;gDPSetColorImage(0,2,320,128);check(events==std::vector<int>({5}));
reset();buffer.aux=false;gDPSetColorImage(0,2,320,128);check(events==std::vector<int>({5}));
reset();config.frameBufferEmulation.copyAuxToRDRAM=0;gDPSetColorImage(0,2,320,128);check(events==std::vector<int>({5}));
std::cout<<"failures="<<failures<<"\n";return failures?1:0;
}
'''
env = dict(os.environ)
env['PATH'] = 'C:/msys64/ucrt64/bin;C:/msys64/usr/bin;' + env['PATH']
policy = (src/'RMGXRReadbackPolicy.h').as_posix()
hook = '\tif (address != gDP.colorImage.address || width != gDP.colorImage.width ||\n\t\tsize != gDP.colorImage.size || format != gDP.colorImage.format)\n\t\tframeBufferList().retireAuxiliaryCopyOnSwitch();\n'
assert switch.count(hook)==1
wrong = switch.replace(hook,'').replace('\tframeBufferList().saveBuffer(', '\tframeBufferList().retireAuxiliaryCopyOnSwitch();\n\tframeBufferList().saveBuffer(',1)
for label, body in [('fixed',switch),('late',wrong)]:
    cpp=out/f'auxiliary_close_{label}.cpp';exe=out/f'auxiliary_close_{label}.exe'
    cpp.write_text(fixture.replace('@POLICY@',policy).replace('@RETIRE@',retire).replace('@SWITCH@',body))
    subprocess.run(['g++','-std=c++17',str(cpp),'-o',str(exe)],env=env,check=True)
    for enabled in ([0,1] if label=='fixed' else [1]):
        child=dict(env);child['RMG_XR_EXPERIMENTAL_AUX_CLOSE_READBACK']=str(enabled)
        r=subprocess.run([str(exe),str(enabled)],env=child,capture_output=True,text=True)
        print(label,enabled,r.stdout.strip(),flush=True)
        assert r.returncode==(1 if label=='late' else 0),r.stderr
print('PASS: production source state preserved until readback; late-read negative control fails')
