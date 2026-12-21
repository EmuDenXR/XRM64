"""Score fresh, verified Paper Mario world frames. May be rerun offline."""
import argparse
import csv
import json
import math
from pathlib import Path
import re
from collections import Counter
from PIL import Image


def rows(file):
    if not file.is_file():
        return []
    with file.open() as f:
        return list(csv.DictReader(f))


def camera(row, k):
    # Rigid view in GL column-major storage. Compare positions in world space,
    # not the translated column of a rotating view.
    v=[float(row[k+str(i)]) for i in range(16)]
    pos=tuple(-sum(v[4*i+j]*v[12+j] for j in range(3)) for i in range(3))
    return pos,tuple(v[i] for i in (2,6,10))


def angle(a,b):
    n=math.hypot(*a)*math.hypot(*b)
    if not n: return 180.
    return math.degrees(math.acos(max(-1.,min(1.,sum(x*y for x,y in zip(a,b))/n))))


def excursion(data):
    return max((math.dist(data[0],p) for p in data),default=0.)


def motion(frames,k):
    values=[camera(f,k) for f in frames]
    return excursion([x[0] for x in values]),max((angle(values[0][1],v[1]) for v in values),default=0.)


def scripted_motion(locked):
    # Only measure contiguous sections where player input is disabled. A pan
    # while the player walks is desirable and must not be reported as a cut.
    group=[]
    dist=degrees=0.
    for f in locked+[None]:
        if f is None or f['script']=='0' or (group and int(f['vi'])-int(group[-1]['vi'])>8):
            if len(group)>=6:
                p,a=motion(group,'c')
                dist,degrees=max(dist,p),max(degrees,a)
            group=[]
        if f is not None and f['script']=='1':
            group.append(f)
    return dist,degrees


def anchor_drift(frames, cutaways):
    # Only split an anchor when both the renderer AND the observed input
    # trace document an unlocked cutaway between two periods of gameplay.
    groups = [[]]
    pending = False
    for f in frames:
        if f['script']=='1':
            if f['ready']=='0' and groups[-1] and cutaways:
                pending = True
        elif f['ready']=='1':
            if pending:
                groups.append([])
                cutaways -= 1
                pending = False
            groups[-1].append(f)
    distance = rotation = 0.
    for group in groups:
        if not group: continue
        pos, turn = motion(group, 'r')
        distance, rotation = max(distance, pos), max(rotation, turn)
        for i in (0,1):
            basis=[[float(f['r'+str(c+i)]) for c in (0,4,8)] for f in group]
            rotation=max(rotation,max(angle(basis[0],b) for b in basis))
    return distance, rotation


def score(case,raw,ex,actors,draws,log,probe=True):
    flags=[]
    notes=[]
    code=ex['code']
    fresh=[f for f in raw if f['fresh']=='1']
    free=[f for f in fresh if f['script']=='0']
    locked=[f for f in fresh if f['ready']=='1']
    active=[f for f in free if f['ready']=='1']
    travel=excursion([tuple(float(f[k]) for k in 'xyz') for f in active])
    cutaways=len(re.findall(r'Hybrid framing .*?cutaway=1\b',log))
    pos,rotation=anchor_drift(fresh,cutaways)
    shift,turn=scripted_motion(locked)
    images=[f for f in fresh if int(f['left'])>30 and int(f['right'])>30 and f['stereo']=='1']
    locks=re.findall(r'Hybrid locked [^\n]*',log)
    # Older builds force-locked at 90 samples. New builds may happen to
    # hand control back on sample 90 and report the actual acquisition state.
    late=any('scripted=' not in line and re.search(r'samples=90\b',line) for line in locks)
    observed=re.search(r'Observed (\d+) sprite/shadow calls, (\d+) hidden',log)
    # Count the identities, not the parts of a multipart sprite. An actual
    # stereo draw in the eye frustum is still not proof of unoccluded pixels.
    signals=set()
    uncertain=set()
    outside=set()
    endpoints=set()
    for d in draws:
        key=(d['slot'],d['id'],d['reason'])
        if d['hidden']=='1':
            if d['reason'].startswith('mail-'):
                endpoints.add((d['reason'],d['shadow']))
            continue
        if not int(d['eyes']):
            outside.add(key)
        elif int(d['frames'])>=3 or d['reason'].startswith('mail-'):
            signals.add(key)
        else:
            uncertain.add(key)
    # The opposite failure matters too. Detection uses active sprites and
    # overlapping draw spans, excluding known disposal coordinates. Some
    # upper tiers and basements intentionally disappear with their floor.
    suppressed=set()
    for d in draws:
        if (d['hidden']!='1' or d['shadow']=='1' or int(d['frames'])<3
                or d['reason'] not in ('above','below','') or abs(float(d['y']))>=880):
            continue
        for a in actors:
            if (a['slot']==d['slot'] and a['id']==d['id'] and int(a['sprite_samples'])>0
                    and int(a['start'])<=int(d['last']) and int(a['end'])>=int(d['first'])):
                suppressed.add((d['slot'],d['id']))
    if suppressed:
        flags.append('Check active sprites suppressed on other levels — slots '+
                     ', '.join(sorted({x[0] for x in suppressed},key=int)))
    if signals:
        details=', '.join('%s (slot %s)'%(k[2],k[0]) for k in sorted(signals)[:4])
        flags.append('Check offstage draws — '+details)
    if outside-signals:
        notes.append('Some candidate draws fell outside the sampled view.')
    if uncertain-signals:
        notes.append('Brief actor signal under 3 frames.')
    actor_flags=len(flags)
    opening=case['kind']=='opening'
    if opening:
        if locked or locks: flags.append('Opening locked during the letter sequence')
        targets={(f['tx'],f['ty'],f['tz']) for f in fresh}
        if not {('550','0','20'),('250','30','-80')} <= targets:
            flags.append('Opening camera cut inside the house was not observed')
        if probe and len(endpoints)!=4:
            notes.append('Incomplete coverage of delivery endpoints or shadows.')
    elif fresh:
        if any('scripted=1' in line for line in locks):
            flags.append('Camera acquired while player input was disabled')
        if cutaways:
            notes.append(f'In-room cinematic reframes observed: {cutaways}.')
        if (shift>=50 or turn>=3):
            flags.append(f'Scripted camera moved {shift:.0f} units / {turn:.1f}° after lock')
        if pos>1.0 or rotation>.15:
            flags.append(f'Lock changed during play by {pos:.1f} units / {rotation:.2f}°')
        # Interactive mode can spend up to 18 free samples settling after
        # a scripted entry. Count repeated losses after that allowance.
        play=free[18:]
        if len(play)>=12 and sum(f['ready']=='0' for f in play)>len(play)*.2:
            flags.append('Lock absent on over 20% of playable frames after settling')
        if late:
            notes.append('90-frame fallback reached during entry.')
    camera_alert=len(flags)>actor_flags
    if code==4: notes.append('Exited target before the end of the route.')
    if code not in (0,4) or not fresh:
        status='unreached'
        if raw and not fresh:
            notes.append('Map loaded without a fresh stereo pair. Check the entry script.')
        else:
            notes.append('No verified measurement. Check worker.log and the selected entry.')
    elif flags:
        status='review'
    elif opening:
        status='opening_ok' if probe and len(endpoints)==4 and len(fresh)>=450 and len(images)>=2 else 'limited'
    elif len(active)>=24 and travel>=20 and images and not late:
        status='stable'
    else:
        status='limited'
        if len(active)<24: notes.append('Too few locked gameplay frames.')
        if travel<20: notes.append('Insufficient movement or scripted scene.')
        if not images: notes.append('No sampled stereo image pair with detail.')
    if not probe: notes.append('Stock renderer control. No actor draw probe.')
    return dict(case=case['case'],name=case['name'],entry=case['entry'],story=case['story'],
                region=case['region'],kind=case['kind'],status=status,flags=flags+notes,code=code,
                fresh=len(fresh),free=len(free),locked=len(locked),locked_free=len(active),
                travel=round(travel,2),drift=round(pos,3),rotation=round(rotation,3),
                script_travel=round(shift,2),script_turn=round(turn,2),timeout_lock=late,
                actors=len({(a['slot'],a['id']) for a in actors}),
                camera_alert=camera_alert,actor_alerts=len({a[:2] for a in signals}|suppressed),
                possible_leak=len(signals),possible_overhide=len(suppressed),
                brief=len(uncertain-signals),outside=len(outside-signals),
                draws=int(observed[1]) if observed else 0,hidden=int(observed[2]) if observed else 0,
                evidence=[],seconds=ex.get('seconds',0))


def previews(folder):
    for path in folder.glob('eye-*.rgba'):
        if path.stat().st_size!=320*240*4: continue
        dst=path.with_suffix('.png')
        im=Image.frombytes('RGBA',(320,240),path.read_bytes()).transpose(Image.Transpose.FLIP_TOP_BOTTOM)
        im.convert('RGB').save(dst,compress_level=2)
        # Only remove the private, redundant readback once RGB is verified.
        with Image.open(dst) as check:
            if im.convert('RGB').tobytes()==check.convert('RGB').tobytes():
                path.unlink()
    return [folder.name+'/'+x.name for x in sorted(folder.glob('eye-*.png'),key=lambda p:int(p.stem[4:]))]


def inspect(out,case,probe=True,convert=False):
    folder=out/case['case']
    info=folder/'exit.json'
    ex=json.loads(info.read_text()) if info.exists() else {'code':'missing'}
    log=folder/'worker.log'
    res=score(case,rows(folder/'frames.csv'),ex,rows(folder/'actors.csv'),rows(folder/'draws.csv'),
              log.read_text(errors='replace') if log.is_file() else '',probe)
    casefile=folder/'fixture.json'
    if casefile.exists(): res['partner']=json.loads(casefile.read_text())['partner']
    if convert and info.exists(): res['evidence']=previews(folder)
    return res


def summarize(out):
    meta=json.loads((out/'run.json').read_text())
    if meta['mode']!=5: raise ValueError('Use compare.py for normal camera controls')
    results=[inspect(out,c,meta['probe'],True) for c in meta['cases']]
    return publish(out,results)


def publish(out,results):
    (out/'results.json').write_text(json.dumps(results,indent=2))
    with (out/'results.csv').open('w',encoding='utf-8-sig',newline='') as f:
        w=csv.DictWriter(f,fieldnames=list(results[0]))
        w.writeheader()
        for r in results:
            w.writerow({k:' | '.join(v) if isinstance(v,list) else v for k,v in r.items()})
    print(Counter(r['status'] for r in results))
    from dashboard import render
    render(out,results)
    print(out/'report.html')
    return 2 if any(r['status']=='unreached' for r in results) else int(any(r['status'] in ('review','limited') for r in results))


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('out',type=Path)
    raise SystemExit(summarize(p.parse_args().out.resolve()))
