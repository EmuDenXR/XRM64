"""Exercise paired sweeps with synthetic traces only."""
import csv
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from regression import compare
from report import score


CASE = dict(case='field-e0', name='field', entry='0', region='Test', kind='field', story='0')


def trace(size=55):
    matrix = {f'{key}{i}': str(int(i % 5 == 0)) for key in 'rc' for i in range(16)}
    return [dict(matrix, vi=str(i+20), tick=str(i), script='0', free=str(i+1), stick='0',
                 fresh='1', ready='1', story='0', x=str(i), y='0', z='0',
                 tx='0', ty='0', tz='0', left='200', right='200', stereo='1')
            for i in range(size)]


def write_run(path, frames, draws=(), **changes):
    folder = path/CASE['case']
    folder.mkdir(parents=True, exist_ok=True)
    meta = dict(rom_md5='fixture', mode=5, ticks=len(frames), probe=True, cases=[CASE], flags={},
                files={'Core/mupen64plus.dll': 'core', 'Plugin/RSP/mupen64plus-rsp-hle.dll': 'rsp',
                       'worker.exe': 'controller'})
    meta.update(changes)
    result = score(CASE, frames, {'code': 0}, [], draws, '')
    (path/'results.json').write_text(json.dumps([result]))
    (path/'run.json').write_text(json.dumps(meta))
    (path/'finished.json').write_text(json.dumps({'seed_sha256': path.name}))
    for name, values in [('frames', frames), ('draws', draws), ('actors', [])]:
        with (folder/(name+'.csv')).open('w', newline='') as f:
            if values:
                writer = csv.DictWriter(f, fieldnames=values[0].keys())
                writer.writeheader()
                writer.writerows(values)


class CompareSweeps(unittest.TestCase):
    def setUp(self):
        tmp = TemporaryDirectory(dir=Path(__file__).parent)
        self.addCleanup(tmp.cleanup)
        self.a, self.b = (Path(tmp.name)/name for name in ('old', 'new'))
        write_run(self.a, trace())

    def check(self, frames, **kwargs):
        write_run(self.b, frames, **kwargs)
        return compare(self.a, self.b, 1)['cases'][0]

    def test_controls(self):
        self.assertEqual(self.check(trace())['verdict'], 'unchanged')
        files = json.loads((self.a/'run.json').read_text())['files']
        files['worker.exe'] = 'different'
        with self.assertRaisesRegex(ValueError, 'Different binary'):
            self.check(trace(), files=files)
        write_run(self.b, trace())
        with self.assertRaisesRegex(ValueError, 'Expected 1272'):
            compare(self.a, self.b, 1272)
        for key, value in [('partner', True), ('ticks', 90), ('rom_md5', 'other'), ('probe', False)]:
            with self.assertRaises(ValueError):
                self.check(trace(), **{key: value})

    def test_unmatched_state_and_dead_capture(self):
        for key in ('script', 'x', 'stick', 'story', 'tx', 'fresh'):
            changed = trace()
            changed[11][key] = '0' if key == 'fresh' else '1'
            r = self.check(changed)
            self.assertEqual((r['verdict'], r['paired'], r['common_prefix']), ('incomplete', 0, 11))
            self.assertIn(key, r['mismatch'])
        r = self.check([dict(f, fresh='0') for f in trace()])
        self.assertIn('lost_measurement', r['regressions'])
        self.assertIn('unmeasured_after', r['incomplete'])

    def test_replay_validates_source_and_preserves_original(self):
        changed = trace()
        changed[20]['x'] = '1234'
        write_run(self.b, changed)
        repeat = self.a.parent/'repeat'
        write_run(repeat, trace(), replayed_seed_sha256=self.a.name)
        with self.assertRaisesRegex(ValueError, 'checkpoint'):
            compare(self.a, self.b, replay_after=[repeat])
        (repeat/'finished.json').write_bytes((self.a/'finished.json').read_bytes())
        result = compare(self.a, self.b, replay_after=[repeat])
        self.assertEqual(result['cases'][0]['verdict'], 'unchanged')
        self.assertIn('unmatched_trace', result['original'][CASE['case']]['incomplete'])
        with self.assertRaisesRegex(ValueError, 'Duplicate'):
            compare(self.a, self.b, replay_after=[repeat, repeat])

    def test_script_release_and_follow_up(self):
        old = trace()
        for f in old[:10]:
            f.update(script='1', c12=str(10*int(f['tick'])))
        write_run(self.a, old)
        new = [dict(f, ready='0') if f['script'] == '1' else dict(f, r12='75') for f in old]
        r = self.check(new)
        self.assertEqual((r['released_script'], r['verdict'], r['anchor_distance']), (10, 'changed', 75))
        self.assertFalse(r['regressions'] or r['review'])
        new[8]['ready'] = '1'
        self.assertIn('script_acquire', self.check(new)['review'])

    def test_brief_relock_between_scripts(self):
        base = [dict(f, script='1', ready='0') for f in trace()]
        base[4]['script'] = '0'
        write_run(self.a, base)
        base[4]['ready'] = '1'
        r = self.check(base)
        self.assertIn('brief_relock', r['review'])
        self.assertEqual(r['details']['brief_relock'], 24)

    def test_missing_or_drifting_gameplay_lock(self):
        changed = trace()
        changed[30]['ready'] = '0'
        r = self.check(changed)
        self.assertIn('drop', r['regressions'])
        self.assertIn('moving_gap', r['review'])
        self.assertEqual(r['details']['drop'], 50)
        r = self.check([dict(f, ready='0') for f in trace()])
        self.assertIn('no_gameplay_lock', r['review'])
        self.assertIn('lost_stable', r['review'])
        changed[30].update(ready='1', r12='4')
        self.assertIn('drift', self.check(changed)['regressions'])
        r = self.check([dict(f, r12='4') for f in trace()])
        self.assertIn('reframed', r['review'])

    def test_actor_substitution_with_identical_totals(self):
        draw = dict(slot='3', id='0', reason='above', shadow='0', hidden='0', eyes='3',
                    first='20', last='40', frames='21', draws='21')
        write_run(self.a, trace(), [draw])
        r = self.check(trace(), draws=[dict(draw, id='5')])
        self.assertIn('actor_change', r['review'])
        self.assertEqual(len(r['details']['changed_draws']), 2)


if __name__ == '__main__':
    unittest.main()
