"""Check real Qt Tab routing without starting the emulator or showing a window."""
from pathlib import Path
import subprocess, sys
root=Path(__file__).resolve().parents[2]
sys.path.insert(0, str(root/'Tests/UI'))
from fixture_tools import compile_test, qt_flags, qt_tool, run_fixture

out=root/'Tests/XR/results/live-shortcut';out.mkdir(parents=True,exist_ok=True)
subprocess.run([qt_tool('moc'),root/'Source/RMG/UserInterface/EventFilter.hpp',
                '-o',out/'moc_EventFilter.cpp'],check=True,timeout=30)
exe=out/'test-live-shortcut.exe'
compile_test('-std=c++17','-I'+str(root/'Source/RMG'),'-I'+str(root/'Source/RMG/XR'),
             root/'Tests/XR/test_live_shortcut.cpp',root/'Source/RMG/UserInterface/EventFilter.cpp',
             out/'moc_EventFilter.cpp','-o',exe,*qt_flags('Qt6Test'))
run_fixture(exe)
