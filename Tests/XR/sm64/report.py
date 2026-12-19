"""Evaluate the actual GLideN64 lock signal against independent SM64 camera data."""
import csv
import itertools
import json
import math
from collections import Counter, defaultdict, deque
from pathlib import Path
from sweep import STAGES
from dashboard import render


def unit(v):
    n = math.hypot(*v)
    if n < 1e-6:
        raise ValueError('no camera direction')
    return [x/n for x in v]


def angle(a, b):
    dot = sum(x*y for x, y in zip(unit(a), unit(b)))
    return math.degrees(math.acos(max(-1., min(1., dot))))


def direction(row):
    return [row[45+i] - row[48+i] for i in range(3)]


def position(m):
    return [-sum(m[i*4+j]*m[12+j] for j in range(3)) for i in range(3)]


def rigid(m):
    axes = [m[i:i+3] for i in (0, 4, 8)]
    return (all(abs(m[i]) < .001 for i in (3, 7, 11)) and abs(m[15]-1) < .001
            and all(abs(math.hypot(*a)-1) < .01 for a in axes)
            and all(abs(sum(x*y for x, y in zip(a, b))) < .01
                    for a, b in itertools.combinations(axes, 2)))


def gameplay(stage, rows):
    if len(rows) != 340 or any(len(r) != 58 or r[1] != i or not all(map(math.isfinite, r))
                               for i, r in enumerate(rows)):
        raise ValueError('incomplete or invalid trace')
    # The worker labels the next VI's target with VI + 2. Reused VIs (30 Hz
    # game on 60 Hz VI), transitions and draws without a stereo pair don't count.
    frames = [r for r in rows if r[1] >= 80 and r[2] == stage and r[4] == 1 and r[5]
              and r[6] == 0 and r[10] == r[0]+1 and r[11] > 0]
    if not frames:
        raise ValueError('no matching stereo gameplay frames')
    if stage in list(STAGES)[:15] and any(r[52] != list(STAGES).index(stage)+1 for r in frames):
        raise ValueError('wrong course')
    if any(r[12] not in (0, 1) for r in frames):
        raise ValueError('invalid camera flag')
    if any(r[0] <= prev[0] for prev, r in zip(rows, rows[1:])):
        raise ValueError('out-of-order or duplicate VI')
    if any(r[12] and not (rigid(r[13:29]) and rigid(r[29:45])) for r in frames):
        raise ValueError('invalid camera transform')
    return frames


def yaw_metrics(locked):
    """Check the actual steering view against the live camera and Lakitu's focus."""
    def heading(m):
        return [m[2], m[10]] if math.hypot(m[2], m[10]) >= .01 else [-m[8], m[0]]

    def pitch(m):
        return math.degrees(math.atan2(m[6], math.hypot(m[2], m[10])))

    def transform(m, p):
        return [sum(m[4*j+i]*p[j] for j in range(3)) + m[12+i] for i in range(3)]

    def framed(m, row):
        # Approximate torso, both eyes of eye_bridge.hpp. This checks the
        # view volume, not occlusion, draw distance or headset visibility.
        x, y, z = transform(m, (row[7], row[8]+80, row[9]))
        return z < 0 and abs(y) < -z*math.tan(.72) and abs(x)+3.2 < -z*math.tan(.85)

    poses = [(r[13:29], r[29:45]) for r in locked]
    tilts = [pitch(view) for live, view in poses]
    return dict(yaw_travel_deg=max(angle(heading(live), heading(poses[0][0])) for live, view in poses),
                max_yaw_error_deg=max(angle(heading(live), heading(view)) for live, view in poses),
                pitch_span_deg=max(tilts) - min(tilts),
                max_roll_deg=max(abs(math.degrees(math.atan2(view[4], view[5]))) for live, view in poses),
                max_focus_error=max(math.dist(transform(live, r[45:48]), transform(view, r[45:48]))
                                    for r, (live, view) in zip(locked, poses)),
                lost_framing=sum(framed(live, r) and not framed(view, r)
                                 for r, (live, view) in zip(locked, poses)))


def evaluate(stage, rows, control, lock='full'):
    frames = gameplay(stage, rows)
    normal = gameplay(stage, control)
    if any(r[12] for r in normal):
        raise ValueError('camera lock was active in the control run')
    def key(r):
        # Match gameplay state, independent of presentation timing.
        return (*r[2:10], *r[45:54])

    by_state = defaultdict(deque)
    for r in normal:
        by_state[key(r)].append(r)
    pairs = [(r, by_state[key(r)].popleft()) for r in frames if by_state[key(r)]]
    usable = [(r, n) for r, n in pairs if min(r[55], r[57], n[55], n[57]) >= 32]
    same = sum(r[54] == n[54] and r[56] == n[56] for r, n in usable)
    both_changed = sum(r[54] != n[54] and r[56] != n[56] for r, n in usable)
    locked = [r for r in frames if r[12] == 1]
    yaw = yaw_metrics(locked) if lock == 'yaw' and locked else {}
    missing = [list(group) for ready, group in itertools.groupby(frames, key=lambda r: r[12]) if not ready]
    refs = {tuple(r[29:45]) for r in locked}
    travel = max(math.dist(r[7:10], frames[0][7:10]) for r in frames)
    movement = max(math.dist(r[48:51], frames[0][48:51]) for r in frames)
    turn = max(angle(direction(r), direction(frames[0])) for r in frames)
    # Rigid view inverse gives camera position. Use the forward vector for
    # comparison even when the game's camera is rolled.
    pos_error = max((math.dist(position(r[13:29]), r[48:51]) for r in locked), default=None)
    dir_error = max((angle([-r[15], -r[19], -r[23]], direction(r)) for r in locked), default=None)
    if len(frames) < 60 or travel < 50 or (movement < 10 and turn < 1):
        status = 'Insufficient motion or frames'
    elif len(usable) < len(frames)*.9:
        status = 'Insufficient pairs'
    elif any(len({n[i] for r, n in usable}) < 3 for i in (54, 56)):
        status = 'Frozen control'
    elif any(len({r[i] for r, n in usable}) < 3 for i in (54, 56)):
        status = 'Frozen test'
    elif any(sum(pair[k][54] != pair[k][56] for pair in usable) < .5 * len(usable) for k in (0, 1)):
        status = 'Missing stereo'
    elif not locked and same == len(usable):
        status = 'No lock signal'
    elif not locked:
        status = 'Image mismatch without lock'
    elif not yaw and len(refs) != 1:
        status = 'Reference changed'
    elif pos_error > 2 or dir_error > .1:
        status = 'Camera mismatch'
    elif missing:
        status = 'Intermittent'
    elif yaw and (yaw['max_yaw_error_deg'] > .1 or yaw['pitch_span_deg'] > .1
                  or yaw['max_roll_deg'] > .1 or yaw['max_focus_error'] > 2 or yaw['lost_framing']):
        status = 'Yaw follow mismatch'
    elif movement < 10 or turn < 1 or (yaw and yaw['yaw_travel_deg'] < 1):
        status = 'Partial motion'
    elif both_changed < .9*len(usable):
        status = 'Weak image difference'
    else:
        status = 'Stable'
    def value(n):
        return round(n, 3) if n is not None else ''
    return dict(status=status, frames=len(frames), locked=len(locked), paired=len(usable),
                **{k: value(v) for k, v in yaw.items()},
                identical_both_eyes=same, changed_both_eyes=both_changed,
                longest_gap=max(map(len, missing), default=0), references=len(refs),
                mario_travel=value(travel), camera_travel=value(movement), camera_turn_deg=value(turn),
                max_position_error=value(pos_error), max_direction_error_deg=value(dir_error),
                missing_vi_ranges=' '.join(f'{int(g[0][0])}-{int(g[-1][0])}' for g in missing))


def summarize(out):
    meta = json.loads((out/'run.json').read_text())
    results = []
    timelines = {}
    for stage in meta['stages']:
        result = dict(stage=stage, name=STAGES[stage])
        try:
            rows = load(out/'locked'/f'{stage:02d}')
            result.update(evaluate(stage, rows, load(out/'normal'/f'{stage:02d}'), meta.get('lock', 'full')))
            timelines[stage] = [(int(r[0]), int(r[12])) for r in gameplay(stage, rows)]
        except (OSError, ValueError, IndexError) as error:
            result.update(status='Inconclusive', reason=str(error))
        results.append(result)
    with (out/'results.csv').open('w', newline='', encoding='utf-8') as f:
        writer = csv.DictWriter(f, fieldnames=list(dict.fromkeys(k for row in results for k in row)))
        writer.writeheader()
        writer.writerows(results)
    (out/'results.json').write_text(json.dumps(results, indent=2))
    (out/'report.html').write_text(render(meta, results, timelines), encoding='utf-8')
    counts = Counter(r['status'] for r in results)
    print(dict(counts), flush=True)
    insufficient = ('Inconclusive', 'Insufficient pairs', 'Frozen control', 'Frozen test', 'Missing stereo',
                    'Insufficient motion or frames', 'Partial motion')
    return 2 if any(counts[k] for k in insufficient) else int(counts['Stable'] != len(results))


def load(case):
    code = json.loads((case/'exit.json').read_text())['code']
    if code != 0:
        raise ValueError(f'{case.parent.name} worker exit {code}')
    with (case/'frames.csv').open() as f:
        # Keep the 64-bit RGB hashes intact. Floating point would lose bits.
        return [[int(x,16) if i in (54,56) else float(x) for i,x in enumerate(row)]
                for row in csv.reader(f)]


if __name__ == '__main__':
    import sys
    sys.exit(summarize(Path(sys.argv[1])))
