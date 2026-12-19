"""ROM-free negative controls for the local camera sweep."""
import math
import unittest
from dashboard import render

from report import evaluate
from sweep import STAGES


def path(locked=True):
    rows = []
    for tick in range(340):
        vi = 600 + tick
        angle = tick * .001
        x, z = math.sin(angle), math.cos(angle)
        pose = [z, 0, -x, 0, 0, 1, 0, 0, x, 0, z, 0, -z*tick, 0, x*tick, 1]
        reference = [1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1]
        h = tick + 1 + (500 if locked else 0)
        rows.append([vi, tick, 9, 6, 1, 1, 0, tick, 0, 0, vi+1-tick%2, 9, int(locked)]
                    + (pose + reference if locked else [0]*32)
                    + [tick+x, 0, -z, tick, 0, 0, 0, 1, 64, h, 200, h+1000, 200])
    return rows


class TestMotion(unittest.TestCase):
    def test_coverage(self):
        self.assertEqual(set(STAGES), set(range(4, 25)) | set(range(26, 32)) | {33, 34, 36})

    def test_stable_excludes_repeated_video_interrupts(self):
        result = evaluate(9, path(), path(False))
        self.assertEqual((result['status'], result['frames']), ('Stable', 130))

    def test_intermittent(self):
        rows = path()
        rows[110:130] = path(False)[110:130]
        result = evaluate(9, rows, path(False))
        self.assertEqual((result['status'], result['longest_gap']), ('Intermittent', 10))

    def test_yaw_tracks_heading_and_position_but_rejects_tilt(self):
        rows = path()
        for row in rows:
            row[29:45] = row[13:29]  # Already level, changing heading and position
        self.assertEqual(evaluate(9, rows, path(False), 'yaw')['status'], 'Stable')
        self.assertEqual(evaluate(9, rows, path(False))['status'], 'Reference changed')
        self.assertEqual(evaluate(9, path(), path(False), 'yaw')['status'], 'Yaw follow mismatch')
        for a, b in [(0, 2), (1, 2), (0, 1)]:
            r = rows[130]
            saved = r[29:45]
            for i in range(29, 45, 4):
                r[i+a], r[i+b] = r[i+b], -r[i+a]
            self.assertEqual(evaluate(9, rows, path(False), 'yaw')['status'], 'Yaw follow mismatch')
            r[29:45] = saved
        rows[152][41] += 10
        self.assertEqual(evaluate(9, rows, path(False), 'yaw')['status'], 'Yaw follow mismatch')

    def test_offline_view(self):
        result = dict(name="Whomp's Fortress", stage=24, status="Intermittent",
                      frames=4, locked=3, paired=4, identical_both_eyes=1)
        page = render(dict(started='test'), [result], {24: [(3,1), (5,1), (7,0), (9,1)]})
        self.assertIn('Whomp&#x27;s Fortress', page)
        self.assertIn('data-group="gap"', page)
        self.assertIn('VI 3–5', page)
        self.assertIn('VI 7–7', page)
        self.assertNotIn('https://', page)
        self.assertIn('تثبيت المكان والدوران', page)  # Also supports older runs without a mode.
        rotation = render(dict(started='test', lock='rotation'), [result], {})
        self.assertIn('تثبيت الدوران فقط', rotation)
        self.assertNotIn('تثبيت المكان والدوران', rotation)

    def test_no_lock(self):
        self.assertEqual(evaluate(9, path(False), path(False))['status'], 'No lock signal')

    def test_wrong_stage_or_control(self):
        for level, control in ((9, path()), (24, path(False))):
            with self.assertRaises(ValueError):
                evaluate(level, path(), control)

    def test_reference_or_source_camera_changed(self):
        for index, expected in ((41, 'Reference changed'), (25, 'Camera mismatch')):
            rows = path()
            rows[152][index] += 10
            self.assertEqual(evaluate(9, rows, path(False))['status'], expected)

    def test_skip_empty_or_frozen_targets_and_unmatched_input(self):
        for index, value, expected in ((55, 0, 'Insufficient pairs'), (54, 888, 'Frozen control'),
                                       (53, 17, 'Insufficient pairs')):
            control = path(False)
            for row in control:
                row[index] = value
            self.assertEqual(evaluate(9, path(), control)['status'], expected)

    def test_frozen_or_duplicate_eye(self):
        rows = path()
        for row in rows:
            row[56] = row[54]
        self.assertEqual(evaluate(9, rows, path(False))['status'], 'Missing stereo')
        for row in rows:
            row[56] = 12345
        self.assertEqual(evaluate(9, rows, path(False))['status'], 'Frozen test')

    def test_reject_missing_or_malformed_data(self):
        for index, value in ((10, float('nan')), (29, 0), (0, 1)):
            rows = path()
            rows[104][index] = value
            with self.assertRaises(ValueError):
                evaluate(9, rows, path(False))
        with self.assertRaises(ValueError):
            evaluate(9, path()[:-1], path(False))

    def test_static_player_or_unchanged_images(self):
        rows, control = path(), path(False)
        for a, b in zip(rows, control):
            a[54:] = b[54:]
        self.assertEqual(evaluate(9, rows, control)['status'], 'Weak image difference')
        for row in rows + control:
            row[7] = 1
        self.assertEqual(evaluate(9, rows, control)['status'], 'Insufficient motion or frames')


if __name__ == '__main__':
    unittest.main()
