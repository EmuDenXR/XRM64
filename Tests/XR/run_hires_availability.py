"""Exercise real GLideNHQ assets using an existing Windows development build."""
from pathlib import Path
import argparse
import subprocess

parser = argparse.ArgumentParser()
parser.add_argument('--build-dir', type=Path, required=True)
args = parser.parse_args()
here = Path(__file__).resolve().parent
root = here.parents[1]
plugin = args.build_dir / 'Source/3rdParty/mupen64plus-video-GLideN64'
library = plugin / 'GLideNHQ/libGLideNHQ.a'
osal = plugin / 'osal/libosal.a'
parameters = list(plugin.rglob('opengl_Parameters.cpp.obj'))
if not library.is_file() or not osal.is_file() or len(parameters) != 1:
    parser.error('Build the GLideN64 target first (one production parameters object required).')
out = here / 'results'
out.mkdir(exist_ok=True)
exe = out / 'test_hires_availability.exe'
subprocess.run([
    'g++', '-std=c++17', '-DOS_WINDOWS',
    '-I' + str(root / 'Source/3rdParty/mupen64plus-video-GLideN64/src/GLideNHQ'),
    str(here / 'test_hires_availability.cpp'), str(library), str(osal),
    str(parameters[0]), '-lpng', '-lz', '-o', str(exe),
], check=True, cwd=root)
subprocess.run([str(exe)], check=True, cwd=root, timeout=30)
