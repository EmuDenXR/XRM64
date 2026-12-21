"""Build one report across initial, alternate-entry and follow-up runs."""
import argparse
from collections import Counter,defaultdict
import json
from pathlib import Path
from report import inspect,publish


def merge(group):
    # Preserve warnings even if another entry or story state looked fine.
    priority={'review':4,'opening_ok':3,'stable':2,'limited':1,'unreached':0}
    chosen=max(group,key=lambda r:(priority[r['status']],r['actor_alerts']>0,r['camera_alert'],r['fresh']))
    result=chosen.copy()
    result['flags']=list(chosen['flags'])
    for key in ('camera_alert','actor_alerts','possible_leak','possible_overhide'):
        result[key]=max(r[key] for r in group)
    result['runs']=[r['case'] for r in group]
    for other in group:
        if other is chosen or other['status']!='review':continue
        for line in other['flags']:
            if line.startswith(('Check ','Scripted ','Lock ')) and line not in chosen['flags']:
                result['flags'].append(other['case'].split('/')[0]+' · '+line)
    return result


def combine(paths):
    root=paths[0].parent
    grouped=defaultdict(list)
    versions=set()
    for out in paths:
        if out.parent!=root or not (out/'finished.json').exists(): raise ValueError('Incomplete run '+str(out))
        meta=json.loads((out/'run.json').read_text())
        if meta['mode']!=5: raise ValueError('Exclude normal-camera controls')
        versions.add((meta['rom_md5'],meta['original_gfx'],meta['files']['Core/mupen64plus.dll']))
        for case in meta['cases']:
            r=inspect(out,case,meta['probe'],True)
            r['case']=out.name+'/'+r['case']
            r['evidence']=[out.name+'/'+v for v in r['evidence']]
            r.setdefault('partner',bool(meta.get('partner')))
            key=(r['name'],r['entry'])
            # A corrected story fixture supersedes the old setup for the same
            # entrance. Keep all raw attempts in their own run directories.
            if grouped[key] and grouped[key][0]['story']!=r['story']: grouped[key].clear()
            grouped[key].append(r)
    if len(versions)!=1: raise ValueError('Cannot merge different builds')
    results=[merge(group) for group in grouped.values()]
    public=[r for r in results if r['kind']!='test']
    reached=[r for r in public if r['status']!='unreached']
    maps={r['name'] for r in public}
    seen={r['name'] for r in reached}
    counts=dict(runs=[p.name for p in paths],maps=len(maps),seen=len(seen),missed=sorted(maps-seen),
                entrances=len(public),measured=len(reached),samples=Counter(r['status'] for r in public),
                camera=sum(r['camera_alert'] for r in public),
                camera_maps=len({r['name'] for r in public if r['camera_alert']}),
                actor=sum(r['actor_alerts']>0 for r in public),
                actor_maps=len({r['name'] for r in public if r['actor_alerts']}),
                overlap=sum(r['actor_alerts']>0 and r['camera_alert'] for r in public),
                overhide=sum(r['possible_overhide']>0 for r in public),
                outside_draw=sum(r['possible_leak']>0 for r in public))
    print(counts,flush=True)
    (root/'coverage.json').write_text(json.dumps(counts,indent=2))
    # Keep internal test areas in their own reports.
    return publish(root,public)


if __name__=='__main__':
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('runs',nargs='+',type=Path)
    raise SystemExit(combine([p.resolve() for p in ap.parse_args().runs]))
