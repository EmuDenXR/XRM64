"""UCRT64 integration fixture for the production Qt Inspector dialog."""
from pathlib import Path
import os, shlex, shutil, subprocess

here=Path(__file__).resolve().parent
root=here.parents[1]
source=root/'Source/RMG/UserInterface/Dialog/XR'
out=here/'results';out.mkdir(exist_ok=True)
prefix=Path(shutil.which('g++') or '').parent.parent
moc=prefix/'share/qt6/bin/moc.exe'
flags=shlex.split(subprocess.check_output(['pkg-config','--cflags','--libs','Qt6Widgets'],text=True))
flags=[s.replace('/C/','C:/').replace('/c/','C:/') for s in flags]
generated=out/'moc_HunterControlDialog.cpp'
subprocess.run([str(moc),'-DRMG_XR',str(source/'HunterControlDialog.hpp'),'-o',str(generated)],check=True)
exe=out/'test_inspector_dialog.exe'
subprocess.run(['g++','-std=c++20','-O2','-DRMG_XR','-I'+str(root/'Source'),
                str(here/'test_inspector_dialog.cpp'),str(source/'HunterControlDialog.cpp'),
                str(generated),*flags,'-o',str(exe)],check=True)
env=dict(os.environ,QT_QPA_PLATFORM='offscreen')
subprocess.run([str(exe)],env=env,check=True,timeout=20)
