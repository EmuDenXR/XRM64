"""Pair uninstrumented captures across camera modes or renderer builds."""
import argparse
from html import escape
import json
from pathlib import Path
from report import rows, previews

# Examples chosen after reviewing the paired frames. Fall back to the middle
# matched shot when the sample cadence changes.
EXAMPLES={'kkj_13':256,'dgb_15':244,'iwa_10':436,'kmr_11':534,'trd_07':432,
          'jan_16':432,'kpa_81':430,'kpa_83':430}


def signature(row):
    return tuple(row[key] for key in ('vi','tick','script','free','stick','story','x','y','z','tx','ty','tz'))


def pairs(root, interactive, normal, update=False):
    meta, ref = [json.loads((f/'run.json').read_text()) for f in (interactive,normal)]
    if meta['mode']!=5 or ref['mode']!=(5 if update else 0) or meta['probe'] or ref['probe']:
        raise ValueError('Check camera modes and disable instrumentation')
    for key in ['rom_md5','ticks','flags','partner']:
        if meta.get(key)!=ref.get(key): raise ValueError('Different control '+key)
    def controls(run):
        return {k:v for k,v in run['files'].items()
                if not (update and k=='Plugin/GFX/mupen64plus-video-GLideN64.dll')}
    if controls(meta)!=controls(ref): raise ValueError('Different control files')
    if not all((p/'finished.json').exists() for p in (interactive,normal)):
        raise ValueError('Incomplete control run')
    cases={r['case']:r for r in meta['cases']}
    data=[]
    for item in ref['cases']:
        name=item['case']
        if cases.get(name)!=item: raise ValueError('Route mismatch for '+name)
        a,b=interactive/name,normal/name
        if update and json.loads((a/'fixture.json').read_text())!=json.loads((b/'fixture.json').read_text()):
            raise ValueError('Different test setup for '+name)
        observed=[rows(p/'frames.csv') for p in (a,b)]
        if not all(json.loads((p/'exit.json').read_text())['code'] in (0,4) for p in (a,b)):continue
        # Require identical measured gameplay from the beginning to this VI.
        # Once inputs or game state diverge, no later image can be paired.
        common={}
        for x,y in zip(*observed):
            if signature(x)!=signature(y) or (not update and y['ready']!='0'): break
            if update and x['fresh']!=y['fresh']: break
            if x['fresh']==y['fresh']=='1': common[int(x['vi'])]=int((y if update else x)['ready'])
        for p in (a,b):previews(p)
        shots=[]
        for vi,ready in common.items():
            f='eye-'+str(vi)+'.png'
            if (a/f).exists() and (b/f).exists():
                shots.append([vi,ready,(a/f).relative_to(root).as_posix(),(b/f).relative_to(root).as_posix()])
        if not shots: continue
        sel=EXAMPLES.get(item['name'],shots[len(shots)//2][0])
        data.append(dict(name=item['name'],region=item['region'],entry=item['entry'],shots=shots,
                         pick=min(range(len(shots)),key=lambda j:abs(shots[j][0]-sel))))
    data.sort(key=lambda q:list(EXAMPLES).index(q['name']) if q['name'] in EXAMPLES else 999)
    return data


def render(root, interactive, normal, update=False):
    data=pairs(root,interactive,normal,update)
    if not data: raise RuntimeError('No comparable shots')
    left_label,right_label=('Before','After') if update else ('Tabletop · Interactive','Normal camera')
    cards=[]
    for n,case in enumerate(data):
        vi,locked,left,right=case['shots'][case['pick']]
        cards.append(f"""<article><h2>{escape(case['name'])} <small>{escape(case['region'])} · Entry {int(case['entry'])}</small></h2>
<div class="eyes"><figure><figcaption>{left_label}</figcaption><img src="{escape(left)}" alt="{left_label}"></figure>
<figure><figcaption>{right_label}</figcaption><img src="{escape(right)}" alt="{right_label}"></figure></div>
<input aria-label="Sample for {escape(case['name'])}" type="range" min="0" max="{len(case['shots'])-1}" value="{case['pick']}">
<output></output></article>""")
    page="""<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Paper Mario · Paired camera checks</title>
<style>
body{margin:30px auto;max-width:920px;padding:0 12px;background:#0c111b;color:#eff4fa;font:16px/1.55 'Segoe UI',sans-serif}
h1{font-size:clamp(24px,5vw,40px);margin:14px 0}p,output,small{color:#aabdcf}small{font-size:.7em;font-weight:400}
h2{font:650 20px Consolas,monospace;margin:0 0 12px}article{margin:22px 0;padding:18px;border:1px solid #294255;background:#151e2c;border-radius:16px}
.eyes{display:grid;grid-template-columns:1fr 1fr;gap:12px}figure{margin:0}img{width:100%;aspect-ratio:4/3}
figcaption{padding:4px 0 8px;color:#6ee2cf;font-weight:600}input{width:100%;margin:14px 0 6px;accent-color:#6ee2cf}
@media(max-width:520px){.eyes{grid-template-columns:1fr}article{padding:12px}}
</style><body><h1>Paper Mario · Camera comparisons</h1>
<p>Same local renderer, controller sequence and simulated left eye. Move a slider to compare the same moment in both runs.
Only matching gameplay samples are shown. Pink is the mixed reality background key.
The normal mode also uses different display rules. Compare the framing of the action.</p>"""
    name='cinematic-comparison' if update else 'compare'
    if update:
        page=page.split('<p>')[0]+f"""<p>Tabletop · Interactive Camera · {len(data)} entrances · simulated left eye.
Move each slider to compare the same moment before and after the update.
The label below each pair describes the new camera. Only matching samples are shown.
Pink marks the mixed reality background.</p>"""
    (root/(name+'.json')).write_text(json.dumps(data,indent=2))
    (root/(name+'.html')).write_text(page+''.join(cards)+'<script>const data='+json.dumps(data).replace('<',r'\u003c')+""";
document.querySelectorAll('article').forEach((a,i)=>{
 const slider=a.querySelector('input'), imgs=a.querySelectorAll('img');
 function update(){
 const [vi,lock,left,right]=data[i].shots[slider.value];
 imgs[0].src=left;imgs[1].src=right;
 a.querySelector('output').textContent='Sample '+(+slider.value+1)+' / '+data[i].shots.length+' · VI '+vi+' · '+(lock?'Locked':'Framing');
 }
 slider.oninput=update;update();
});
</script></body></html>""",encoding='utf8')
    print('Matched',len(data),'cases and',sum(len(r['shots']) for r in data),'image pairs')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('interactive',type=Path)
    parser.add_argument('normal',type=Path)
    parser.add_argument('--update',action='store_true',help='Compare Interactive Camera before and after an update')
    args=parser.parse_args()
    render(args.interactive.resolve().parent,args.interactive.resolve(),args.normal.resolve(),args.update)
