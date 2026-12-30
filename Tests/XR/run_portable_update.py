"""Exercise the production updater with the staged binaries and a temporary install."""
import argparse
from pathlib import Path
import sys
import tempfile
import zipfile

root = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(root / 'Tests/UI'))
from fixture_tools import compile_test, qt_flags, run_fixture, tool

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--package', type=Path, required=True)
package = parser.parse_args().package.resolve(strict=True)
core = package / 'libRMG-Core.dll'
if not core.is_file() or not (package / 'portable.txt').is_file():
    parser.error('Expected the staged portable distribution')

with tempfile.TemporaryDirectory(prefix='xrm64-update-') as tmp:
    exe = Path(tmp) / 'test_portable_update.exe'
    compile_test('-std=c++20', '-UNDEBUG', '-I' + str(root / 'Source'),
                 root / 'Tools/Release/test_portable_update.cpp', core,
                 *qt_flags('Qt6Network'), '-o', exe)
    # Nothing under Build/Release is written or replaced by this rehearsal.
    payload = Path(tmp) / (package.name + '.zip')
    with zipfile.ZipFile(payload, 'x') as archive:
        for path in package.rglob('*'):
            if path.is_file():
                archive.write(path, path.relative_to(package.parent).as_posix())
    invalid = Path(tmp) / 'invalid.zip'
    with zipfile.ZipFile(invalid, 'x') as archive:
        archive.writestr('../outside.txt', 'invalid path')
    # The shipping package includes the Windows platform plugin. Use the
    # build toolchain's headless Qt platform for the consent dialog only.
    platforms = tool('g++').parents[1] / 'share/qt6/plugins/platforms'
    run_fixture(exe, payload, invalid, package=package,
                extra_env={'QT_QPA_PLATFORM_PLUGIN_PATH': str(platforms)})
print('Portable update passed consent, request count, invalid download, staged files, settings, save, profile and locked-file checks.')
