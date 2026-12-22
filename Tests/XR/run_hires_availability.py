"""Exercise the packaged GLideN64 DLL or a Windows GLideNHQ build with synthetic assets."""
from pathlib import Path
import argparse
import sys
import tempfile

here = Path(__file__).resolve().parent
root = here.parents[1]
sys.path.insert(0, str(root / 'Tests/UI'))
from fixture_tools import compile_test, run_fixture

parser = argparse.ArgumentParser()
source = parser.add_mutually_exclusive_group(required=True)
source.add_argument('--build-dir', type=Path, help='CMake build tree containing the GLideN64 objects')
source.add_argument('--package', type=Path, help='Staged Windows package containing Plugin/GFX')
args = parser.parse_args()
package = args.package.resolve() if args.package else None
if package:
    library = package / 'Plugin/GFX/mupen64plus-video-GLideN64.dll'
    if not library.is_file():
        parser.error('Missing packaged GLideN64 DLL under Plugin/GFX.')
    # GNU ld can import the production txfilter_* API directly from its DLL.
    inputs = [library]
else:
    plugin = args.build_dir.resolve() / 'Source/3rdParty/mupen64plus-video-GLideN64'
    library = plugin / 'GLideNHQ/libGLideNHQ.a'
    osal = plugin / 'osal/libosal.a'
    parameters = list(plugin.rglob('opengl_Parameters.cpp.obj'))
    if not library.is_file() or not osal.is_file() or len(parameters) != 1:
        parser.error('Build the GLideN64 target first (one production parameters object required).')
    inputs = [library, osal, parameters[0]]

with tempfile.TemporaryDirectory(prefix='xrm64-hires-') as work:
    exe = Path(work) / 'test_hires_availability.exe'
    compile_test('-std=c++17', '-DOS_WINDOWS',
                 '-I' + str(root / 'Source/3rdParty/mupen64plus-video-GLideN64/src/GLideNHQ'),
                 here / 'test_hires_availability.cpp', *inputs, '-lpng', '-lz', '-o', exe)
    run_fixture(exe, package=package, scratch=True)
