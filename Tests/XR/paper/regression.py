"""Compare two completed Interactive Camera sweeps, without changing captures.

Exit 2 means some comparisons are incomplete or invalid, 1 means new concerns,
and 0 means no new concerns in the sampled windows. Existing limited or review
rows remain visible in the report. A paired sample is not a headset test.
"""
import argparse
from collections import Counter
import csv
import json
import math
from pathlib import Path
from report import angle, camera, rows


def read(path):
    return json.loads(path.read_text(encoding='utf-8-sig'))


def index(items):
    by_case = {r['case']: r for r in items}
    if not by_case or len(by_case) != len(items):
        raise ValueError('Empty or duplicate case IDs')
    return by_case


def load(root):
    meta = read(root/'run.json')
    if meta['mode'] != 5 or not read(root/'finished.json').get('seed_sha256'):
        raise ValueError(f'Expected a completed Interactive Camera run at {root}')
    cases, results = index(meta['cases']), index(read(root/'results.json'))
    if len({(r['name'], r['entry']) for r in cases.values()}) != len(cases):
        raise ValueError(f'Duplicate entrances at {root}')
    if cases.keys() != results.keys():
        raise ValueError(f'Missing or extra results at {root}')
    for key, case in cases.items():
        if any(case[k] != results[key][k] for k in ('name', 'entry', 'story', 'kind')):
            raise ValueError(f'Result does not match fixture at {root/key}')
        fixture = root/key/'fixture.json'
        partner = read(fixture)['partner'] if fixture.exists() else meta.get('partner', False)
        if results[key].get('partner', partner) != partner:
            raise ValueError(f'Companion mismatch at {root/key}')
        case['partner'] = partner
    return meta, cases, results


def basis(f, axis):
    return tuple(float(f[f'r{axis+i}']) for i in (0, 4, 8))


def anchor_delta(a, b):
    if all(a[f'r{i}'] == b[f'r{i}'] for i in range(16)):
        return 0., 0.
    distance = math.dist(camera(a, 'r')[0], camera(b, 'r')[0])
    turn = max(angle(basis(a, i), basis(b, i)) for i in range(3))
    return distance, turn


def events(frames):
    """VI sets prevent a new failure replacing an old one with identical counts."""
    found = {k: set() for k in ('script_lock', 'script_acquire', 'brief_relock', 'control_lock',
                               'drop', 'moving_gap', 'late_gap', 'drift')}
    origin = prev = None
    free = 0
    for i, f in enumerate(frames):
        vi = int(f['vi'])
        if prev and vi - int(prev['vi']) > 8:
            origin = prev = None
            free = 0
        if f['script'] == '1':
            # A one- or two-sample gap between scripted spans is shorter
            # than the normal three-sample settling window.
            if 0 < free < 3 and i > free and frames[i-free-1]['script'] == '1':
                for gap in frames[i-free:i]:
                    if gap['ready'] == '1':
                        found['brief_relock'].add(int(gap['vi']))
            # A script may deliberately release a lock and change the next
            # anchor. Never compare the two sides as one continuous walk.
            origin = None
            free = 0
            if f['ready'] == '1':
                found['script_lock'].add(vi)
                if not prev or prev['ready'] == '0':
                    found['script_acquire'].add(vi)
        else:
            free += 1
            if f['ready'] == '1':
                found['control_lock'].add(vi)
                origin = origin or f
                distance, turn = anchor_delta(origin, f)
                if distance > 1 or turn > .15:
                    found['drift'].add(vi)
            else:
                if origin:
                    found['drop'].add(vi)
                if free > 18:
                    found['late_gap'].add(vi)
                if free > 1 and any(prev[k] != f[k] for k in 'xyz'):
                    found['moving_gap'].add(vi)
        prev = f
    return found


def first_difference(a, b):
    # Test *every* VI before selecting fresh pairs. A divergent input or story
    # invalidates later comparisons even if the two routes eventually rejoin.
    keys = ('vi', 'tick', 'story', 'script', 'free', 'stick', 'x', 'y', 'z', 'tx', 'ty', 'tz', 'fresh')
    for i, (x, y) in enumerate(zip(a, b)):
        for k in keys:
            if x[k] != y[k]:
                return i, f'tick {i} {k}: {x[k]} -> {y[k]}'
        if int(x['tick']) != i or int(x['vi']) != int(a[0]['vi']) + i:
            return i, f'nonconsecutive tick {i}'
    return min(len(a), len(b)), '' if len(a) == len(b) else f'duration {len(a)} -> {len(b)}'


def actor_signals(path):
    # Keep identities even when a new leak replaces a resolved one. Include
    # shadows and per-eye visibility. A signal is not proof of visible pixels.
    return {(d['slot'], d['id'], d['reason'], d['shadow'], d['hidden'], d['eyes']):
            (d['first'], d['last'], d['frames'], d['draws']) for d in rows(path/'draws.csv')}


def compare_case(paths, results, probe):
    a, b = results
    raw = [rows(p/'frames.csv') for p in paths]
    frames = [[f for f in trace if f['fresh'] == '1'] for trace in raw]
    incomplete, regressions, review, changes = [], [], [], []
    length, diff = first_difference(*raw)
    if diff:
        incomplete.append('unmatched_trace')
    for side, folder, result, fresh in zip(('before', 'after'), paths, results, frames):
        if result['code'] not in (0, 4) or not fresh or result['status'] == 'unreached':
            incomplete.append('unmeasured_' + side)
        locked = [f for f in fresh if f['ready'] == '1']
        if (len(fresh) != result['fresh'] or len(locked) != result['locked']
                or sum(f['script'] == '0' for f in locked) != result['locked_free']):
            incomplete.append('stale_result_' + side)
        if probe and not all((folder/k).is_file() for k in ('actors.csv', 'draws.csv')):
            incomplete.append('missing_probe_' + side)
    if a['status'] in ('stable', 'opening_ok') and a['status'] != b['status']:
        review.append('lost_' + a['status'])
    if a['status'] != 'unreached' and b['status'] == 'unreached':
        regressions.append('lost_measurement')
    if a['code'] != b['code']:
        incomplete.append('exit_changed')
    details = {}
    old, new = map(events, frames)
    released = lost = gained = distance = turn = None
    if not incomplete:
        for what, ticks in new.items():
            added = ticks - old[what]
            if added:
                details[what] = min(added)
                if what in ('drop', 'late_gap', 'drift'):
                    regressions.append(what)
                elif what in ('script_lock', 'script_acquire', 'brief_relock', 'moving_gap'):
                    review.append(what)
        released = len(old['script_lock'] - new['script_lock'])
        lost = len(old['control_lock'] - new['control_lock'])
        gained = len(new['control_lock'] - old['control_lock'])
        if released:
            changes.append('script_released')
        if lost:
            changes.append('delayed_lock')
            if not new['control_lock']:
                review.append('no_gameplay_lock')
        if gained:
            changes.append('gained_lock')
        distance = turn = 0.
        for x, y in zip(*frames):
            if x['script'] == '0' and x['ready'] == y['ready'] == '1':
                d, t = anchor_delta(x, y)
                distance, turn = max(distance, d), max(turn, t)
                if d > 1 or t > .15:
                    details.setdefault('reframed', int(x['vi']))
        if 'reframed' in details:
            (changes if released or gained or lost else review).append('reframed')
        distance, turn = round(distance, 3), round(turn, 3)
        if probe:
            left, right = map(actor_signals, paths)
            if left != right or any(a.get(k) != b.get(k) for k in
                                    ('actors', 'draws', 'hidden', 'actor_alerts', 'possible_overhide', 'possible_leak')):
                review.append('actor_change')
                details['changed_draws'] = ['/'.join(k) for k in sorted(left.keys() | right.keys())
                                            if left.get(k) != right.get(k)]
        if b.get('camera_alert') and not a.get('camera_alert'):
            review.append('new_camera_alert')
        if b['timeout_lock'] and not a['timeout_lock']:
            review.append('new_timeout_lock')
        if a['status'] != b['status']:
            changes.append('status_changed')
    verdict = ('incomplete' if incomplete else 'regression' if regressions else 'review' if review
               else 'changed' if changes else 'unchanged')
    row = dict(case=b['case'], verdict=verdict, before=a['status'], after=b['status'],
               incomplete=incomplete, regressions=regressions, review=review, changes=changes,
               mismatch=diff, details=details,
               paired=0 if incomplete else len(frames[0]),
               common_prefix=sum(f['fresh'] == '1' for f in raw[0][:length]),
               released_script=released, lost_control=lost, gained_control=gained,
               anchor_distance=distance, anchor_turn=turn)
    for key in old:
        for side, seen in (('before', old), ('after', new)):
            row[f'{key}_{side}'] = len(seen[key])
    for key in ('code', 'fresh', 'locked_free', 'travel', 'camera_alert', 'actor_alerts',
                'possible_leak', 'possible_overhide', 'hidden', 'flags'):
        for side, r in zip(('before', 'after'), results):
            row[f'{key}_{side}'] = r.get(key)
    return row


def compare(before, after, expect=None, replay_before=(), replay_after=()):
    runs, cases, results = zip(*(load(p) for p in (before, after)))
    for key in ('rom_md5', 'probe', 'flags', 'ticks'):
        if runs[0][key] != runs[1][key]:
            raise ValueError('Different control ' + key)
    for key in ('Core/mupen64plus.dll', 'Plugin/RSP/mupen64plus-rsp-hle.dll', 'worker.exe'):
        if runs[0]['files'][key] != runs[1]['files'][key]:
            raise ValueError('Different binary ' + key)
    if expect is not None and len(cases[0]) != expect:
        raise ValueError(f'Expected {expect} cases, got {len(cases[0])}')
    if cases[0] != cases[1]:
        names = sorted(k for k in cases[0].keys() | cases[1].keys() if cases[0].get(k) != cases[1].get(k))
        raise ValueError('Different coverage or fixtures: ' + ', '.join(names[:10]))
    # Replays are new measurements from the opposite run's exact startup
    # state. Reject overlaps and keep the original comparisons for audit.
    roots = (before, after)
    replays = {}
    for side, folders in enumerate((replay_before, replay_after)):
        for folder in folders:
            run, selection, replayed = load(folder)
            for field in ('rom_md5', 'probe', 'flags', 'ticks', 'files', 'original_gfx'):
                if run.get(field) != runs[side].get(field):
                    raise ValueError(f'Different replay {field} at {folder}')
            seed = read(roots[1-side]/'finished.json')['seed_sha256']
            if run.get('replayed_seed_sha256') != seed or read(folder/'finished.json')['seed_sha256'] != seed:
                raise ValueError(f'Different replay checkpoint at {folder}')
            for key, case in selection.items():
                if key in replays or cases[side].get(key) != case:
                    raise ValueError('Duplicate or different replay case ' + key)
                replays[key] = (side, folder, replayed[key])
    data = []
    original = {}
    for key in cases[0]:
        paths = [root/key for root in roots]
        records = [result[key] for result in results]
        row = compare_case(paths, records, runs[0]['probe'])
        source = ''
        if key in replays:
            original[key] = row
            side, folder, replacement = replays[key]
            records[side] = replacement
            paths[side] = folder/key
            source = str(folder)
            row = compare_case(paths, records, runs[0]['probe'])
        row['replay'] = source
        data.append(row)
    summary = dict(cases=len(data), maps=len({r['name'] for r in cases[0].values()}),
                   paired_cases=sum(r['paired'] > 0 for r in data), paired_frames=sum(r['paired'] for r in data),
                   verdicts=Counter(r['verdict'] for r in data),
                   transitions=Counter(f"{r['before']} -> {r['after']}" for r in data))
    for k in ('incomplete', 'regressions', 'review', 'changes'):
        summary[k] = Counter(reason for r in data for reason in r[k])
    for side in ('before', 'after'):
        summary[side] = {k: sum(bool(r[f'{k}_{side}']) for r in data) for k in
                         ('script_lock', 'script_acquire', 'brief_relock', 'control_lock', 'drop',
                          'late_gap', 'moving_gap', 'drift', 'camera_alert', 'actor_alerts')}
    summary['replayed'] = len(original)
    return dict(before=str(before), after=str(after), summary=summary, cases=data, original=original)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('before', type=Path)
    parser.add_argument('after', type=Path)
    parser.add_argument('--expect', type=int, help='required case count, e.g. 1272')
    parser.add_argument('--out', type=Path, help='defaults to the candidate directory')
    parser.add_argument('--replay-before', type=Path, nargs='+', default=[])
    parser.add_argument('--replay-after', type=Path, nargs='+', default=[])
    args = parser.parse_args()
    out = args.out or args.after
    try:
        data = compare(args.before, args.after, args.expect, args.replay_before, args.replay_after)
    except (ValueError, KeyError, OSError) as exc:
        parser.error(str(exc))
    out.mkdir(parents=True, exist_ok=True)
    (out/'regression.json').write_text(json.dumps(data, indent=2), encoding='utf-8')
    with (out/'regression.csv').open('w', newline='', encoding='utf-8-sig') as f:
        writer = csv.DictWriter(f, fieldnames=list(data['cases'][0]))
        writer.writeheader()
        for row in data['cases']:
            writer.writerow({k: ' | '.join(v) if isinstance(v, list) else json.dumps(v) if isinstance(v, dict)
                             else v for k, v in row.items()})
    summary = data['summary']
    print(json.dumps(summary, indent=2))
    return 2 if summary['incomplete'] else int(bool(summary['regressions'] or summary['review']))


if __name__ == '__main__':
    raise SystemExit(main())
