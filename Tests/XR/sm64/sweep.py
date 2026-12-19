"""Run SM64 US camera checks against a local portable Windows build."""
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import argparse
import datetime
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import time

STAGES = {
    9: "Bob-omb Battlefield", 24: "Whomp's Fortress", 12: "Jolly Roger Bay",
    5: "Cool, Cool Mountain", 4: "Big Boo's Haunt", 7: "Hazy Maze Cave",
    22: "Lethal Lava Land", 8: "Shifting Sand Land", 23: "Dire, Dire Docks",
    10: "Snowman's Land", 11: "Wet-Dry World", 36: "Tall, Tall Mountain",
    13: "Tiny-Huge Island", 14: "Tick Tock Clock", 15: "Rainbow Ride",
    6: "Castle interior", 16: "Castle grounds", 26: "Castle courtyard",
    17: "Bowser in the Dark World", 19: "Bowser in the Fire Sea", 21: "Bowser in the Sky",
    30: "Bowser 1", 33: "Bowser 2", 34: "Bowser 3",
    18: "Vanish Cap Under the Moat", 20: "The Secret Aquarium",
    27: "The Princess's Secret Slide", 28: "Cavern of the Metal Cap",
    29: "Tower of the Wing Cap", 31: "Wing Mario Over the Rainbow",
}
ROOT = Path(__file__).resolve().parents[3]
GFX = 'Plugin/GFX/mupen64plus-video-GLideN64.dll'
CORE = 'Core/mupen64plus.dll'
RSP = 'Plugin/RSP/mupen64plus-rsp-hle.dll'
ROM_MD5 = '20b854b239203baf6c961b850a4a51a2'


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def environment(runtime):
    env = {k: v for k, v in os.environ.items() if not k.upper().startswith(('RMG_XR_', 'RMGXR_'))}
    source = (ROOT / 'Source/RMG/XR/PortableRendererDefaults.hpp').read_text()
    for group, value in [('enabled', '1'), ('disabled', '0')]:
        block = source.split(' ' + group + '[] = {', 1)[1].split('};', 1)[0]
        env.update({name: value for name in re.findall(r'"(RMG_XR_\w+)"', block)})
    env.update(RMG_XR_SM64_CULL_PROFILE='1', RMG_XR_AUTO_FRAME_COST='0',
               SDL_AUDIODRIVER='dummy', PATH=str(runtime) + os.pathsep + env['PATH'])
    return env


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--rom', type=Path, required=True)
    parser.add_argument('--package', type=Path, required=True)
    parser.add_argument('--worker', type=Path, required=True)
    modes = {'full': 2, 'rotation': 1, 'yaw': 4}
    parser.add_argument('--lock', choices=modes, default='full',
                        help='Compare full lock, rotation lock or yaw follow with normal camera')
    parser.add_argument('--out', type=Path, help='New directory (default: timestamped folder next to worker)')
    parser.add_argument('--stages', nargs='+', type=int, choices=list(STAGES), default=list(STAGES))
    parser.add_argument('--jobs', type=int, choices=[1, 2, 3, 4], default=2)
    args = parser.parse_args()
    rom, package = args.rom.resolve(), args.package.resolve()
    default_out = args.worker.resolve().parent / datetime.datetime.now().strftime('run-%Y%m%d-%H%M%S')
    out = (args.out or default_out).resolve()
    if rom.stat().st_size != 8388608 or hashlib.md5(rom.read_bytes()).hexdigest() != ROM_MD5:
        parser.error('Expected an unmodified SM64 USA .z64. No emulation started.')
    if out.is_relative_to(package) or out.exists():
        parser.error('Choose a new output directory outside the portable build.')
    stages = list(dict.fromkeys(args.stages))
    runtime = out / 'runtime'
    runtime.mkdir(parents=True)
    # Only code and shared resources are needed. No user data or ROM copies.
    for path in [CORE, GFX, RSP, 'Data/mupen64plus.ini', 'Data/GLideN64.custom.ini', 'Data/font.ttf']:
        (runtime / path).parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(package / path, runtime / path)
    for file in package.glob('*.dll'):
        shutil.copyfile(file, runtime / file.name)
    worker = runtime / 'worker.exe'
    shutil.copyfile(args.worker, worker)
    env = environment(runtime)
    meta = dict(started=datetime.datetime.now().astimezone().isoformat(), rom_md5=ROM_MD5, stages=stages,
                lock=args.lock, files={k: sha(runtime / k) for k in (CORE, GFX, RSP, 'worker.exe')},
                flags={k: v for k, v in env.items() if k.startswith('RMG_XR_')})
    (out / 'run.json').write_text(json.dumps(meta, indent=2))

    def launch(job):
        stage, mode = job
        case = out / ('locked' if mode else 'normal') / f'{stage:02d}'
        case.mkdir(parents=True)
        start = time.monotonic()
        with (case / 'worker.log').open('wb') as log:
            try:
                code = subprocess.run([worker, runtime, rom, str(stage), str(mode)], cwd=case, env=env,
                                      stdout=log, stderr=subprocess.STDOUT, timeout=150,
                                      creationflags=subprocess.CREATE_NO_WINDOW).returncode
            except subprocess.TimeoutExpired:
                code = 'timeout'
        duration = round(time.monotonic() - start, 2)
        (case / 'exit.json').write_text(json.dumps(dict(code=code, seconds=duration)))
        print(f'{stage:02d} {STAGES[stage]} mode={mode} worker={code} ({duration}s)', flush=True)

    lock_mode = modes[args.lock]
    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        list(pool.map(launch, [(stage, mode) for stage in stages for mode in (lock_mode, 0)]))
    if hashlib.md5(rom.read_bytes()).hexdigest() != ROM_MD5:
        raise RuntimeError('ROM changed during the run')
    from report import summarize
    result = summarize(out)
    print(f'Report saved to {out / "report.html"}', flush=True)
    return result


if __name__ == '__main__':
    sys.exit(main())
