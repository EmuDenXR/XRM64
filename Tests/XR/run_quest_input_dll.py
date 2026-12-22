"""Verify the staged RMG-Core to RMG-Input bridge without starting emulation."""
from pathlib import Path
import argparse
import sys
import tempfile

here = Path(__file__).resolve().parent
sys.path.insert(0, str(here.parent / 'UI'))
from fixture_tools import compile_test, run_fixture

parser = argparse.ArgumentParser()
parser.add_argument('--package', type=Path, required=True,
                    help='Staged Windows package containing libRMG-Core.dll and Plugin/Input')
package = parser.parse_args().package.resolve()
core = package / 'libRMG-Core.dll'
plugin = package / 'Plugin/Input/RMG-Input.dll'
if not core.is_file() or not plugin.is_file():
    parser.error('Expected libRMG-Core.dll and Plugin/Input/RMG-Input.dll in the package.')

with tempfile.TemporaryDirectory(prefix='xrm64-input-') as work:
    exe = Path(work) / 'test_quest_input_dll.exe'
    compile_test('-std=c++17', '-municode', here / 'test_quest_input_dll.cpp', core, '-o', exe)
    run_fixture(exe, plugin, package=package)
