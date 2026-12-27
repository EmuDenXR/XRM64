"""Offline Windows XR checks. CI is a subset. Packaging always runs the full suite."""
import argparse
import configparser
import json
import os
from pathlib import Path
import subprocess
import sys
import time

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
OUT = HERE / 'results'
# These use their own Qt/compiler setup or the staged DLLs. All remaining
# test_*.cpp files must produce individual run.py results.
SPECIAL = {
    'test_banjo_fix_widget': '../UI/run.py',
    'test_inspector_dialog': 'run_inspector_dialog.py',
    'test_live_shortcut': 'run_live_shortcut.py',
    'test_vr_settings': 'run_vr_settings.py',
    'test_hires_availability': 'run_hires_availability.py',
    'test_quest_input_dll': 'run_quest_input_dll.py',
}
PACKAGE_CHECKS = ('run_quest_input_dll.py', 'run_hires_availability.py', 'run_portable_update.py')
COMMON = (
    'test_release_gate.py', 'test_camera_sweeps.py', 'paper/test_regression.py',
    'paper/test_report.py', 'sm64/test_report.py', 'test_family_report.py',
    'test_temporal_routes.py', 'test_trace_summary.py', 'test_publication_audit.py',
    'run_auxiliary_close_order.py', 'run_fullsync_order.py', '../UI/run.py',
    'run_vr_settings.py', 'run_live_shortcut.py', 'run_inspector_dialog.py',
)


def inventory():
    scripts = set(COMMON + PACKAGE_CHECKS)
    found = {p.relative_to(HERE).as_posix() for directory in (HERE, HERE/'paper', HERE/'sm64')
             for glob in ('test_*.py', 'run_*.py') for p in directory.glob(glob)}
    missing = sorted(found - scripts)
    if missing or not set(SPECIAL.values()) <= scripts:
        raise ValueError(f'Unregistered XR checks: {missing}')
    for item in scripts:
        if not (HERE / item).is_file():
            raise FileNotFoundError(item)
    cases = {p.stem for p in HERE.glob('test_*.cpp')}
    if not set(SPECIAL) <= cases:
        raise ValueError(f'Missing standalone fixtures: {sorted(set(SPECIAL) - cases)}')
    return cases - set(SPECIAL)


def verify_core(expected, results):
    names = [r['test'] for r in results]
    if not expected or len(names) != len(set(names)) or set(names) != expected:
        raise ValueError('XR inventory mismatch. Missing: {}. Unexpected: {}. Duplicates: {}'.format(
            sorted(expected - set(names)), sorted(set(names) - expected), len(names) - len(set(names))))
    failed = [r['test'] for r in results if r['exit'] != 0 or r['stage'] != 'run']
    if failed:
        raise ValueError('Failed fixtures: ' + ', '.join(failed))


def check_dk64_preset(path):
    # The title demo jumps every 21 frames with depth readback enabled.
    # A local GLideN64 override can hide a broken preset in the release.
    settings = configparser.RawConfigParser()
    settings.optionxform = str
    with path.open(encoding='utf-8-sig') as file:
        settings.read_file(file)
    if settings.get('DONKEY%20KONG%2064', r'frameBufferEmulation\copyDepthToRDRAM', fallback=None) != '0':
        raise ValueError(f'DK64 requires depth readback off in {path}')


def check_package(package, version):
    if package.name != f'XRM64-{version}-Windows-x64' or not (package / 'XRM64.exe').is_file():
        raise ValueError(f'Expected staged XRM64-{version}-Windows-x64')
    for name in ('Config', 'Save', 'Cache', 'Screenshots', 'Data/Textures', 'Data/RMG-XR/RenderTraces'):
        if (package / name).exists():
            raise ValueError(f'Stage contains user data ({name}). Use a fresh release staging directory.')
    check_dk64_preset(package / 'Data/GLideN64.custom.ini')


def run_step(script, arguments, log, env, timeout):
    command = [sys.executable, '-B', str(HERE / script), *map(str, arguments)]
    with log.open('wb') as output:
        subprocess.run(command, check=True, cwd=ROOT, env=env, timeout=timeout,
                       stdout=output, stderr=subprocess.STDOUT)


def save(report, path):
    tmp = path.with_suffix('.tmp')
    tmp.write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    tmp.replace(path)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument('--ci', action='store_true', help='CPU, offline sweeps, reports and Qt checks')
    mode.add_argument('--package', type=Path, help='Complete suite with OpenGL and the staged Windows folder')
    parser.add_argument('--jobs', type=int, default=min(6, os.cpu_count() or 1))
    args = parser.parse_args()
    if not __debug__ or args.jobs < 1:
        parser.error('Python assertions and a positive job count are required')
    version = (ROOT / 'VERSION').read_text(encoding='utf-8').strip()
    profile = 'ci' if args.ci else 'release'
    dest = OUT / profile
    dest.mkdir(parents=True, exist_ok=True)
    summary = dest / 'summary.json'
    report = dict(version=version, profile=profile, passed=False, steps=[], headset=False)
    save(report, summary)
    try:
        from PIL import Image  # Required by the Paper Mario readback test
    except ImportError as exc:
        parser.error(f'{exc}. Install Pillow for {sys.executable} (MSYS2 package mingw-w64-ucrt-x86_64-python-pillow).')
    env = dict(os.environ, PYTHONUTF8='1', PYTHONDONTWRITEBYTECODE='1')
    env.pop('PYTHONOPTIMIZE', None)
    expected = inventory()
    cases = dest / 'fixtures.json'
    cases.write_text('[]\n', encoding='utf-8')
    flags = ['--keep-going', '--jobs', args.jobs, '--report', cases]
    tasks = [('run.py', flags)] + [(script, []) for script in COMMON]
    if args.ci:
        expected = {name for name in expected if not name.endswith('_gpu')}
    else:
        package = args.package.resolve()
        check_package(package, version)
        flags.extend(['--gpu', '--rotation-regression'])
        tasks.extend((script, ['--package', package]) for script in PACKAGE_CHECKS)
    report['fixtures'] = len(expected)
    report['gpu'] = sum(name.endswith('_gpu') for name in expected)
    report['cpu'] = len(expected) - report['gpu']
    print(f'XRM64 {version} XR {profile}: {len(expected)} C++ cases and {len(tasks)-1} additional checks', flush=True)
    for script, arguments in tasks:
        log = dest / (script.replace('../', '').replace('/', '-').removesuffix('.py') + '.log')
        step = dict(script=script, passed=False, log=log.name)
        report['steps'].append(step)
        save(report, summary)
        start = time.monotonic()
        print(f'[{len(report["steps"])}/{len(tasks)}] {script}', flush=True)
        try:
            run_step(script, arguments, log, env, 2400 if script == 'run.py' else 420)
            if script == 'run.py':
                verify_core(expected, json.loads(cases.read_text(encoding='utf-8')))
            step['passed'] = True
        except (OSError, ValueError, KeyError, subprocess.SubprocessError) as exc:
            step['error'] = str(exc)
            if script == 'run.py':
                failed = [r['test'] for r in json.loads(cases.read_text(encoding='utf-8')) if r['exit']]
                print('Failed XR fixtures:', ', '.join(failed), flush=True)
            print(f'FAIL {script}: {exc}\n{log.read_text(encoding="utf-8", errors="replace")[-2500:]}', flush=True)
        step['seconds'] = round(time.monotonic() - start, 2)
        save(report, summary)
    report['passed'] = all(step['passed'] for step in report['steps'])
    save(report, summary)
    print('PASS' if report['passed'] else 'FAIL', profile, summary, flush=True)
    return 0 if report['passed'] else 1


if __name__ == '__main__':
    raise SystemExit(main())
