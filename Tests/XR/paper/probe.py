"""Build a private, instrumented plugin alongside an existing MSYS Makefiles build.
Never modifies the checkout, existing build outputs or the portable install."""
from pathlib import Path
import argparse
import re
import subprocess
import shlex
from concurrent.futures import ThreadPoolExecutor

ROOT = Path(__file__).resolve().parents[3]
PLUGIN = Path('Source/3rdParty/mupen64plus-video-GLideN64')
NAME = PLUGIN.name
GL = ROOT/PLUGIN/'src/Graphics/OpenGLContext'
FILES = ['opengl_'+n+'.cpp' for n in ('ContextImpl','BufferedDrawer','UnbufferedDrawer')]

# Observe decisions without changing routing, including the exact same guard
# bands as normal eye frustum culling. Passing a frustum test does not establish
# final pixel visibility (depth, occlusion and alpha are intentionally unknown).
HOOK = """
    if (nativeRasterPair && route==1 && stereoGeometry && !rasterGeometry && !RSP.LLE &&
        paper_tabletop::camera.active && gSP.matrix.modelViewi==1 &&
        (gDP.otherMode._u64==0x8acff00551238ULL || gDP.otherMode._u64==0x82cff00504f50ULL)) {
        const auto* combiner=CombinerInfo::get().getCurrent();
        const auto* batch=::rmgxr::eye_cull::current;
        const bool shadow=gDP.otherMode._u64==0x82cff00504f50ULL;
        if (batch && batch->vertices && batch->references==6 && batch->mode==4 && combiner &&
            gSP.geometryMode==(shadow?5u:0x200005u) &&
            combiner->getKey().getMux()==(shadow?0x38ffb3ffff2fffffULL:0x38fffffffffcf279ULL)) {
            using Observe=void(*)(const float*,int,int,int);
            static auto observe=reinterpret_cast<Observe>(GetProcAddress(GetModuleHandleW(nullptr),"PaperDraw"));
            if(observe) {
                const auto inView=::rmgxr::eye_cull::Visible(nativeTransforms);
                const int eyes=offstageActor?0:int(eyeVisible[0])+2*int(eyeVisible[1]);
                observe(gSP.matrix.modelView[1][3],int(shadow),int(offstageActor),
                        eyes & (int(inView[0])+2*int(inView[1])));
            }
        }
    }
"""

def windows(line):
    return re.sub(r'/([a-zA-Z])/',lambda m:m[1]+':/',line)

def build(build_dir, out):
    cwd = build_dir/PLUGIN
    cm = cwd/('CMakeFiles/'+NAME+'.dir')
    make = (cm/'build.make').read_text()
    flags = [windows(x.split(' = ',1)[1]) for x in (cm/'flags.make').read_text().splitlines()
             if x.startswith(('CXX_DEFINES = ', 'CXX_INCLUDES = ', 'CXX_FLAGS = '))]
    link, = (shlex.split(windows(x)) for x in make.splitlines() if ' -shared ' in x and NAME+'.dll ' in x)
    header = GL/'RMGXRNativeStereoProbe.h'
    code = header.read_text()
    anchor = '    if (offstageActor) {'
    if code.count(anchor)!=1:
        raise RuntimeError('Recheck the draw observation point for this checkout')
    out.mkdir(parents=True)
    (out/header.name).write_text(code.replace(anchor,HOOK+anchor))
    def compile_one(name):
        src = out/name
        original = (GL/name).read_text()
        if '#include "RMGXRNativeStereoProbe.h"' not in original:
            raise RuntimeError('Probe include changed in '+name)
        src.write_text(original)
        subprocess.run([link[0], *shlex.split(' '.join(flags)), '-I',GL,'-c',src,
                        '-o',out/(name+'.obj')], cwd=cwd, check=True)
    with ThreadPoolExecutor(3) as pool:
        list(pool.map(compile_one,FILES))
    obj = shlex.split((cm/'objects1.rsp').read_text())
    if sorted(Path(f).name for f in obj if Path(f).name[:-4] in FILES) != sorted(n+'.obj' for n in FILES):
        raise RuntimeError('Check renderer object list')
    rsp = out/'private.rsp'
    rsp.write_text(' '.join('"'+((out/Path(f).name).as_posix() if Path(f).name[:-4] in FILES else f)+'"' for f in obj))
    archive = out/'private.a'
    subprocess.run([Path(link[0]).with_name('ar.exe'),'qc',archive,'@'+str(rsp)],cwd=cwd,check=True)
    link[link.index('-o')+1] = out/'probe.dll'
    link = [archive if str(x).endswith('/objects.a') else x for x in link if not str(x).startswith('-Wl,--out-implib,')]
    subprocess.run(link, cwd=cwd, check=True)

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('build_dir',type=Path)
    p.add_argument('out',type=Path)
    args=p.parse_args()
    build(args.build_dir.resolve(),args.out.resolve())
