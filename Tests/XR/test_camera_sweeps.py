"""Offline camera contracts. Run with python -B Tests/XR/test_camera_sweeps.py.

Exercise the production camera code against generated moves, keyed by the
existing route manifests. No emulator, game image, save or capture is used.
For real gameplay or stereo measurements use paper/sweep.py and sm64/sweep.py.
"""
import argparse
import os
from pathlib import Path
import runpy
import shutil
import subprocess
from tempfile import TemporaryDirectory


HERE = Path(__file__).resolve().parent
GL = HERE.parents[1] / 'Source/3rdParty/mupen64plus-video-GLideN64/src/Graphics/OpenGLContext'


def scenarios():
    routes = runpy.run_path(str(HERE / 'paper/sweep.py'))['routes']
    stages = runpy.run_path(str(HERE / 'sm64/sweep.py'))['STAGES']
    entries = list(routes(None, False, True))
    keys = {(c['area'], c['map'], c['entry']) for c in entries}
    if (len(entries) != 1272 or len(keys) != 1272 or
            len({c['case'] for c in entries}) != 1272 or
            len({c['name'] for c in entries}) != 411 or
            [c['case'] for c in entries if c['kind'] == 'opening'] != ['intro'] or
            any(c['kind'] == 'test' for c in entries)):
        raise ValueError('Unexpected Paper Mario entry manifest')
    if len(stages) != 30 or len(set(stages.values())) != 30:
        raise ValueError('Unexpected SM64 stage manifest')
    for c in entries:
        yield f"{c['case']} {c['area']} {c['map']} {c['entry']}"
    for stage in stages:
        yield f'stage {stage}'


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--cxx', default=os.environ.get('CXX', 'g++'))
    found = shutil.which(parser.parse_args().cxx)
    if not found:
        parser.error('Run with a C++17 compiler on PATH or pass --cxx PATH')
    compiler = Path(found).absolute()
    # An explicit UCRT64 compiler path also locates its C++ runtime DLLs.
    env = dict(os.environ, PATH=str(compiler.parent) + os.pathsep + os.environ.get('PATH', ''))
    inputs = '\n'.join(scenarios()) + '\n'
    with TemporaryDirectory(prefix='xrm64-camera-') as tmp:
        for name in ('test_actor_scan', 'camera_sweeps'):
            binary = Path(tmp) / (name + ('.exe' if os.name == 'nt' else ''))
            subprocess.run([compiler, '-std=c++17', '-O2', '-UNDEBUG', '-I', GL,
                            HERE / 'paper' / (name + '.cpp'), '-o', binary],
                           check=True, cwd=tmp, env=env, timeout=120)
            subprocess.run([binary], input=inputs if name == 'camera_sweeps' else '',
                           text=True, check=True, cwd=tmp, env=env, timeout=60)
    print('PASS: offline actor and synthetic camera checks. No game or headset session.')


if __name__ == '__main__':
    main()
