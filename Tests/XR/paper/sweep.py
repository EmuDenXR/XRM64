"""Isolated Paper Mario US Tabletop scene sweep for Windows."""
import argparse
import csv
import datetime
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import time
from concurrent.futures import ThreadPoolExecutor, as_completed

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
GFX = 'Plugin/GFX/mupen64plus-video-GLideN64.dll'
CORE = 'Core/mupen64plus.dll'
RSP = 'Plugin/RSP/mupen64plus-rsp-hle.dll'
MD5 = 'a722f8161ff489943191330bf8416496'


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def environment(runtime):
    env = {k:v for k,v in os.environ.items() if not k.upper().startswith(('RMG_XR_', 'RMGXR_', 'XRM64_', 'XR_', 'QT_'))}
    defaults = (ROOT/'Source/RMG/XR/PortableRendererDefaults.hpp').read_text()
    for group, value in [('enabled','1'), ('disabled','0')]:
        block = defaults.split(' '+group+'[] = {',1)[1].split('};',1)[0]
        env.update({k:value for k in re.findall(r'"(RMG_XR_\w+)"',block)})
    env.update(RMG_XR_AUTO_FRAME_COST='0', SDL_AUDIO_DRIVER='dummy', SDL_AUDIODRIVER='dummy',
               PATH=str(runtime)+os.pathsep+str(Path(os.environ['SystemRoot'])/'System32'),
               __GL_SHADER_DISK_CACHE='0')
    return env


def routes(names, debug, full):
    with (HERE/'maps.csv').open(newline='',encoding='utf-8-sig') as f:
        rows=list(csv.DictReader(f))
    base={r['name']:r for r in rows}
    if names and set(names)-set(base)-{'intro'}:
        raise ValueError('Unknown maps: '+str(set(names)-set(base)-{'intro'}))
    if not names or 'intro' in names:
        yield dict(base['kmr_20'], case='intro', entry='0', story='-128', kind='opening')
    for row in rows:
        if row['kind']=='test' and not debug: continue
        if names and row['name'] not in names: continue
        entries=row['entries'].split() if full else [row['entry']]
        for entry in entries:
            if row['name']=='kmr_20' and entry=='0': continue
            if not re.fullmatch(r'[a-z0-9_]+', row['name']): raise ValueError(row)
            # The same room serves the opening and chapter 8. Early scenes
            # rely on the intro cast, absent in the chapter 8 story state.
            story='-128' if row['name']=='kkj_13' and entry in ('2','3') else row['story']
            yield dict(row,case=row['name']+'-e'+entry,entry=entry,story=story)


def execute(cmd,cwd,env,timeout):
    cwd.mkdir()
    private=env.copy()
    for key in ['TEMP','TMP','LOCALAPPDATA','APPDATA','USERPROFILE']:
        private[key]=str(cwd)
    start=time.monotonic()
    with (cwd/'worker.log').open('wb') as log:
        try:
            code=subprocess.run(cmd,cwd=cwd,env=private,stdout=log,stderr=subprocess.STDOUT,
                                creationflags=subprocess.CREATE_NO_WINDOW,timeout=timeout).returncode
        except subprocess.TimeoutExpired:
            code='timeout'
    result={'code':code,'seconds':round(time.monotonic()-start,2)}
    (cwd/'exit.json').write_text(json.dumps(result))
    return result


def replay_seed(source, seed, meta):
    """Reuse a verified private startup snapshot, without writing to its run."""
    base=json.loads((source/'run.json').read_text())
    digest=json.loads((source/'finished.json').read_text())['seed_sha256']
    if base['rom_md5']!=meta['rom_md5'] or any(
            base['files'][key]!=meta['files'][key] for key in (CORE,RSP,'worker.exe')):
        raise ValueError('Different ROM, core, RSP or worker in source run')
    src=source/'init'/'seed.st'
    if sha(src)!=digest: raise ValueError('Source startup snapshot changed')
    seed.parent.mkdir()
    shutil.copyfile(src,seed)
    if sha(seed)!=digest: raise ValueError('Snapshot copy mismatch')
    meta['replayed_seed_sha256']=digest


def main():
    ap=argparse.ArgumentParser(description=__doc__)
    for arg in ('rom','package','worker','out'):
        ap.add_argument('--'+arg,type=Path,required=True)
    ap.add_argument('--probe',type=Path,help='optional trusted renderer built by probe.py')
    ap.add_argument('--seed-from',type=Path,help='Reuse the private checkpoint of a trusted completed sweep')
    ap.add_argument('--maps',nargs='+')
    ap.add_argument('--cases',nargs='+',help='Only these case IDs, e.g. kkj_13-e3 intro')
    ap.add_argument('--debug-maps',action='store_true')
    ap.add_argument('--every-entry',action='store_true')
    ap.add_argument('--remaining',action='store_true',help='All other entry points after the initial scan')
    ap.add_argument('--partner', action='store_true', help='Spawn Goombario for scripts requiring a partner')
    ap.add_argument('--normal',action='store_true',help='Normal camera control for visual comparison')
    ap.add_argument('--jobs',type=int,choices=range(1,9),default=3)
    ap.add_argument('--ticks',type=int,default=240)
    ap.add_argument('--timeout',type=int,default=55)
    args=ap.parse_args()
    out=args.out.resolve()
    pkg=args.package.resolve()
    rom=args.rom.resolve()
    cases=list(routes(args.maps,args.debug_maps,args.every_entry or args.remaining or args.cases))
    if args.cases:
        cases=[r for r in cases if r['case'] in args.cases]
        if len(cases)!=len(set(args.cases)):ap.error('Unknown or excluded case ID')
    if args.remaining:
        prior={r['case'] for r in routes(args.maps,args.debug_maps,False)}
        cases=[r for r in cases if r['case'] not in prior]
    if not cases or not 48<=args.ticks<=4000 or args.timeout<10: ap.error('No cases or invalid timing')
    if out.exists() or out.is_relative_to(pkg): ap.error('Choose a fresh directory outside the install')
    if rom.stat().st_size!=41943040 or hashlib.md5(rom.read_bytes()).hexdigest()!=MD5:
        ap.error('Expected unmodified US rev 0 .z64')
    runtime=out/'runtime'
    runtime.mkdir(parents=True)
    for name in [GFX,CORE,RSP,'Data/mupen64plus.ini','Data/GLideN64.custom.ini','Data/font.ttf']:
        (runtime/name).parent.mkdir(parents=True,exist_ok=True)
        shutil.copyfile(args.probe if name==GFX and args.probe else pkg/name,runtime/name)
    for file in pkg.glob('*.dll'):
        shutil.copyfile(file,runtime/file.name)
    worker=runtime/'worker.exe'
    shutil.copyfile(args.worker,worker)
    env=environment(runtime)
    env.pop('PAPER_QA_NORMAL',None)
    env.pop('PAPER_QA_PARTNER',None)
    if args.partner: env['PAPER_QA_PARTNER']='1'
    if args.normal: env['PAPER_QA_NORMAL']='1'
    seed=out/'init'/'seed.st'
    meta=dict(start=datetime.datetime.now().astimezone().isoformat(),rom_md5=MD5,mode=0 if args.normal else 5,
              ticks=args.ticks,partner=args.partner,probe=bool(args.probe),cases=cases,original_gfx=sha(pkg/GFX),
              files={k:sha(runtime/k) for k in [GFX,CORE,RSP,'worker.exe']},
              flags={k:v for k,v in env.items() if k.startswith('RMG_XR_')})
    if args.seed_from: replay_seed(args.seed_from.resolve(),seed,meta)
    (out/'run.json').write_text(json.dumps(meta,indent=2))
    cmd=[worker,runtime,rom,seed]
    if not args.seed_from and (execute(cmd,out/'init',env,75)['code'] or not seed.is_file()):
        raise RuntimeError('Could not prepare isolated starting state. See init/worker.log')
    digest=sha(seed)
    def run(c):
        ticks=max(args.ticks,2200) if c['case']=='intro' else args.ticks
        # Map scripts for these doors access NPC_PARTNER without checking
        # for its existence. First visits and train arrivals require a party.
        required=c['name'] in {'trd_08','omo_09','omo_11','omo_16','kzn_04','kzn_11',
                  'kkj_25','hos_04','kkj_15','omo_03','omo_06','omo_08','omo_10','omo_17',
                  'flo_10','flo_19'} and -115<=int(c['story'])<96
        private=env.copy()
        if required: private['PAPER_QA_PARTNER']='1'
        launch=execute(cmd+[c[k] for k in ('area','map','entry','story','name')]+[str(ticks)],
                       out/c['case'],private,max(args.timeout,100) if c['case']=='intro' else args.timeout)
        (out/c['case']/'fixture.json').write_text(json.dumps(dict(partner='PAPER_QA_PARTNER' in private)))
        return launch
    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        tasks={pool.submit(run,c):c for c in cases}
        for i,job in enumerate(as_completed(tasks),1):
            print(i,len(tasks),tasks[job]['case'],job.result(),flush=True)
    if sha(seed)!=digest or hashlib.md5(rom.read_bytes()).hexdigest()!=MD5:
        raise RuntimeError('Checkpoint or ROM changed during sweep')
    (out/'finished.json').write_text(json.dumps(dict(seed_sha256=digest,
        end=datetime.datetime.now().astimezone().isoformat())))
    if args.normal:
        from report import previews
        for c in cases: previews(out/c['case'])
        return 2 if any(json.loads((out/c['case']/'exit.json').read_text())['code'] not in [0,4] for c in cases) else 0
    from report import summarize
    return summarize(out)


if __name__=='__main__':
    raise SystemExit(main())
