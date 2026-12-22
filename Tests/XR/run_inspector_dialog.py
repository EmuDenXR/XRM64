"""UCRT64 integration fixture for the production Qt Inspector dialog."""
from pathlib import Path
import subprocess, sys

here=Path(__file__).resolve().parent
root=here.parents[1]
sys.path.insert(0, str(root/'Tests/UI'))
from fixture_tools import compile_test, qt_flags, qt_tool, run_fixture

source=root/'Source/RMG/UserInterface/Dialog/XR'
out=here/'results';out.mkdir(exist_ok=True)
generated=out/'moc_HunterControlDialog.cpp'
subprocess.run([qt_tool('moc'),'-DRMG_XR',source/'HunterControlDialog.hpp','-o',generated],
               check=True,timeout=30)
exe=out/'test_inspector_dialog.exe'
compile_test('-std=c++20','-O2','-DRMG_XR','-I'+str(root/'Source'),
             here/'test_inspector_dialog.cpp',source/'HunterControlDialog.cpp',
             generated,*qt_flags(),'-o',exe)
run_fixture(exe)
