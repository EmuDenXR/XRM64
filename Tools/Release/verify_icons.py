"""Render packaged SVG icon themes without opening the emulator or a window."""
import os
import shlex
import subprocess
from prepare_portable import ROOT, PACKAGE, UCRT

out = ROOT / 'outputs/portable-icon-check'
out.mkdir(exist_ok=True)
rcc = UCRT / 'share/qt6/bin/rcc.exe'
if not rcc.exists():
    rcc = UCRT / 'share/qt6/libexec/rcc.exe'
resource = out / 'UIResources.rcc'
tool_env = dict(os.environ, PATH=str(UCRT / 'bin')+';'+os.environ.get('PATH',''))
subprocess.run([str(rcc), '--binary', str(ROOT / 'Source/RMG/UserInterface/UIResources.qrc'),
                '-o', str(resource)], env=tool_env, check=True)
flags = subprocess.check_output([str(UCRT / 'bin/pkg-config.exe'), '--cflags', '--libs', 'Qt6Gui', 'Qt6Core'], text=True)
exe = out / 'verify-icons.exe'
subprocess.run([str(UCRT / 'bin/g++.exe'), '-std=c++17',
                str(ROOT / 'Tools/Release/test_icon_resources.cpp'), '-o', str(exe),
                *shlex.split(flags)], env=tool_env, check=True)
env = dict(os.environ, PATH=str(PACKAGE)+';'+os.environ['SystemRoot']+'/System32',
           QT_PLUGIN_PATH=str(PACKAGE / 'plugins'), QT_QPA_PLATFORM='windows')
env.pop('QT_QPA_PLATFORM_PLUGIN_PATH', None)
subprocess.run([str(exe), str(resource), str(PACKAGE / 'plugins')], env=env, check=True)
