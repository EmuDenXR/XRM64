"""Check real Qt Tab routing without starting the emulator or showing a window."""
from pathlib import Path
import os,shlex,subprocess
root=Path(__file__).resolve().parents[2]
tools=Path('C:/msys64/ucrt64')
out=root/'Tests/XR/results/live-shortcut';out.mkdir(parents=True,exist_ok=True)
env=dict(os.environ,PATH=str(tools/'bin')+';'+os.environ.get('PATH',''),
         QT_QPA_PLATFORM='offscreen',QT_PLUGIN_PATH=str(tools/'share/qt6/plugins'))
subprocess.run([str(tools/'share/qt6/bin/moc.exe'),str(root/'Source/RMG/UserInterface/EventFilter.hpp'),
                '-o',str(out/'moc_EventFilter.cpp')],env=env,check=True)
flags=shlex.split(subprocess.check_output([str(tools/'bin/pkg-config.exe'),'--cflags','--libs','Qt6Widgets','Qt6Test'],text=True))
exe=out/'test-live-shortcut.exe'
subprocess.run([str(tools/'bin/g++.exe'),'-std=c++17','-I'+str(root/'Source/RMG'),'-I'+str(root/'Source/RMG/XR'),
               str(root/'Tests/XR/test_live_shortcut.cpp'),str(root/'Source/RMG/UserInterface/EventFilter.cpp'),
               str(out/'moc_EventFilter.cpp'),'-o',str(exe),*flags],env=env,check=True)
subprocess.run([str(exe)],env=env,check=True)
