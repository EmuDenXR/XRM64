"""Self-contained, offline Paper Mario scene report. All links stay relative."""
from collections import Counter
from html import escape
from pathlib import Path
from urllib.parse import quote


LABELS = {
    'review': 'Needs review', 'limited': 'Limited sample',
    'unreached': 'No measurement', 'opening_ok': 'Opening OK', 'stable': 'Stable sample',
}


def h(value):
    return escape(str(value), quote=True)


def link(value):
    path = str(value).replace('\\', '/')
    if path.startswith('/') or ':' in path or '..' in path.split('/'):
        raise ValueError('Expected a relative report path')
    return quote(path)


def card(root, row):
    state = row['status']
    title = h(row['name'])
    folder = row['case']
    photos = []
    for number, file in enumerate(row['evidence'], 1):
        url = link(file)
        alt = f'{title}, capture {number}'
        photos.append(f'<a target="_blank" rel="noopener" href="{url}" title="{alt}">'
                      f'<img loading="lazy" src="{url}" alt="{alt}"></a>')
    links = []
    for file in ('frames.csv', 'actors.csv', 'draws.csv', 'worker.log'):
        ref = f'{folder}/{file}'
        url = link(ref)
        if (root / ref).is_file():
            links.append(f'<a href="{url}">{file}</a>')
    notes = ''.join(f'<li>{h(flag)}</li>' for flag in row['flags'])
    if row['code'] not in (0, '0',4,'4'):
        notes += f'<li>Worker exit · {h(row["code"])}</li>'
    for item in row.get('runs',[]):
        if item!=folder and (root/item/'worker.log').is_file():
            links.append(f'<a href="{link(item)}/worker.log">{h(item.split("/")[0])} log</a>')
    alerts = int(row['actor_alerts'])
    if alerts:
        notes += f'<li>Actors to check · {alerts}</li>'
    readings = [
        ('Fresh frames', row['fresh']), ('Free', row['free']), ('Locked', row['locked']),
        ('Travel', row['travel']), ('Drift', row['drift']), ('Roster', row['actors']),
    ]
    measures = ''.join(f'<div><dt>{name}</dt><dd>{h(value)}</dd></div>' for name, value in readings)
    return f"""<article class="{state}" data-region="{h(row['region'])}" data-alert="{int(bool(alerts))}" data-camera="{int(bool(row.get('camera_alert')))}" >
<header><strong>{title}</strong><span>{LABELS[state]}</span></header>
<div class="sub">{h(row['region'])} · Entry {h(row['entry'])} · {h(row['kind'])} · Story {h(row['story'])}{' · Goombario' if row.get('partner') else ''}</div>
<div class="photos">{''.join(photos) or 'No frame captured'}</div>
<ul>{notes}</ul><dl>{measures}</dl>
<div class="sub">Hidden draw calls · {h(row['hidden'])}</div>
<footer>{' '.join(links)}</footer></article>"""


def render(out, results):
    root = Path(out)
    rows = sorted(results, key=lambda r: (list(LABELS).index(r['status']), -int(r.get('camera_alert',False)), -int(r['actor_alerts'])))
    counts = Counter(r['status'] for r in rows)
    regions = sorted({r['region'] for r in rows})
    maps = len({r['name'] for r in rows})
    seen = len({r['name'] for r in rows if r['status']!='unreached'})
    controls = '<a href="compare.html">Paired camera views ↗</a> · ' if (root/'compare.html').exists() else ''
    groups = {'all': 'All probes', **LABELS}
    counts['all'] = len(rows)
    buttons = ''.join(f'<button data-state="{key}"><b>{counts[key]}</b>{label}</button>'
                      for key, label in groups.items())
    options = ''.join(f'<option>{h(region)}</option>' for region in regions)
    cards = '\n'.join(card(root, r) for r in rows)
    first = 'review' if counts['review'] else 'all'
    page = HEAD + f"""
<body data-first="{first}">
<main>
<div class="brand">XRM64 &nbsp; / &nbsp; TABLETOP &nbsp; / &nbsp; INTERACTIVE CAMERA</div>
<h1>Paper Mario <small>US</small></h1>
<p>{seen} of {maps} maps reached across {len(regions)} regions · {controls}<a href="results.csv">Results CSV</a></p>
<nav aria-label="Filter by outcome">{buttons}</nav>
<details><summary>How to read the results</summary>
<p>Each card samples one entrance with a selected story value. This cannot reproduce every party member,
event, cutscene or approach through a door. Travel and drift use game units. Frame counts describe
the recorded sample. The roster can include characters outside the camera view.</p>
<p>Review signals need visual confirmation. A scripted pan or a flying character can be intentional.
A stable sample only describes the observed interval. Limited probes lack enough evidence,
and a missing measurement means the worker could not verify gameplay in both eyes. These checks use simulated eyes.
Check both offstage draws and hidden residents on other floors. A draw inside the simulated field of view
can still be behind a wall. Magenta is the mixed reality background key. Open any capture to inspect the left eye.
Repeated runs for an entry keep the highest-priority warning. Measurements refer to the pictured run.</p></details>
<section>
<input aria-label="Search maps and signals" type="search" placeholder="Search map, region or signal">
<select aria-label="Filter by region"><option value="">All regions</option>{options}</select>
<label><input type="checkbox"> Character alerts</label>
<label><input id="camera" type="checkbox"> Camera alerts</label>
<button id="reset">Reset filters</button>
<output aria-live="polite"></output>
</section>
<div id="cards">{cards}</div>
<p id="empty" hidden>No matching probes. Try resetting the filters.</p>
</main>""" + SCRIPT
    (root / 'report.html').write_text(page, encoding='utf-8')


HEAD = """<!doctype html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Paper Mario · Tabletop review · XRM64</title>
<style>
*{box-sizing:border-box}
:root{color-scheme:dark;--rim:#2d3c50;--dim:#a9bbce;--accent:#7aead4}
body{margin:0;background:#0c111b;color:#ecf2fb;font:15px/1.45 'Segoe UI',sans-serif}
main{width:min(1460px,94%);margin:40px auto}
a,.brand{color:var(--accent)}
.brand{letter-spacing:2px;font-size:12px;font-weight:700}
h1{font-size:38px;letter-spacing:-1px;margin:8px 0}
small{font-size:16px;color:var(--dim)}
p,.sub,dt{color:var(--dim);margin:5px 0}
nav,#cards,dl,.photos{display:grid;gap:12px}
nav{grid-template-columns:repeat(auto-fit,minmax(132px,1fr));margin:22px 0 14px}
input,button,select,article{font:inherit;background:#151f2e;border:1px solid var(--rim);color:inherit;border-radius:10px;padding:10px 14px}
button,summary,select,label{cursor:pointer}
nav button{text-align:left;font-size:14px;color:var(--dim)}
button:hover,button[aria-pressed=true]{color:var(--accent);border-color:var(--accent);background:#123538}
b{display:block;font-size:26px;font-variant-numeric:tabular-nums}
details{max-width:940px;margin:12px 0}
summary{color:#c2d2e5}
section,header,footer{display:flex;align-items:center;flex-wrap:wrap;gap:12px}
section{padding:16px 0}
input[type=search]{flex:1;min-width:200px}
select{max-width:100%}
output{font-size:14px;color:var(--dim)}
#cards{grid-template-columns:repeat(auto-fill,minmax(min(345px,100%),1fr));gap:18px}
article{padding:17px;display:flex;flex-direction:column;overflow-wrap:anywhere}
[hidden]{display:none!important}
header{justify-content:space-between}
strong{font:700 20px Consolas,monospace}
header span{color:var(--accent);font-size:13px;font-weight:600}
.review span,.review ul{color:#ffd184}
.limited span{color:#b7bdff}
.unreached span{color:#ff9b9b}
.sub,footer,dt{font-size:13px}
.photos{margin:9px 0;gap:5px;grid-template-columns:repeat(auto-fit,minmax(92px,1fr));color:var(--dim)}
.photos img{display:block;width:100%;aspect-ratio:4/3;object-fit:contain;border-radius:5px;background:#0b1119}
.photos a:hover{outline:2px solid var(--accent);cursor:zoom-in}
ul{padding-left:18px;margin:4px 0 12px;font-size:14px}
ul:empty{display:none}
dl{margin:auto 0 0;grid-template-columns:repeat(3,1fr);gap:6px}
dd{margin:0;font:600 15px Consolas,monospace}
footer{margin-top:8px;padding-top:12px;border-top:1px solid var(--rim)}
</style></head>"""


SCRIPT = """
<script>
const cards = Array.from(document.querySelectorAll('article'));
const buttons = document.querySelectorAll('nav button');
const search = document.querySelector('input[type=search]');
const region = document.querySelector('select');
const alerts = document.querySelector('input[type=checkbox]');
const camera = document.querySelector('#camera');
let state = document.body.dataset.first;
function filter(){
  const query = search.value.toLowerCase().trim();
  let visible = 0;
  for (const button of buttons)
    button.setAttribute('aria-pressed', String(state === button.dataset.state));
  for (const card of cards){
    card.hidden = (state !== 'all' && !card.classList.contains(state)) ||
      (region.value !== '' && region.value !== card.dataset.region) ||
      (alerts.checked && card.dataset.alert !== '1') ||
      (camera.checked && card.dataset.camera !== '1') ||
      (query !== '' && !card.textContent.toLowerCase().includes(query));
    if (!card.hidden) visible++;
  }
  document.querySelector('output').textContent = visible + ' of ' + cards.length + ' probes';
  document.getElementById('empty').hidden = visible !== 0;
}
buttons.forEach(btn => btn.onclick = () => {state = btn.dataset.state; filter()});
search.oninput = region.onchange = alerts.onchange = camera.onchange = filter;
document.getElementById('reset').onclick = () => {
  state = 'all'; search.value = region.value = ''; alerts.checked = camera.checked = false; filter();
};
filter();
</script></body></html>"""
