import importlib.util
import json
from pathlib import Path
import unittest
ROOT = Path(__file__).resolve().parents[2]
spec = importlib.util.spec_from_file_location("families", ROOT/"Tools/Inspector/summarize_families.py")
m = importlib.util.module_from_spec(spec); spec.loader.exec_module(m)
def trace(route, **family):
    f = dict(schema=1, id="sf1-123", kind="raster-primitive", target="main-color", source="texture", position="unknown", routing_authority=False)
    f.update(family)
    return "\n".join(map(json.dumps, [dict(schema="rmgxr-inspector-2", frame=1), dict(draw=1, shader_family=f), dict(draw=1, kind="route-outcome", callback_counts=route)]))
class FamilyReport(unittest.TestCase):
    def test_routes_stay_observations(self):
        r=m.summarize([trace(dict(source=1,left_eye=1,right_eye=1)),trace(dict(source=1,hud=1))])
        f=r["families"][0]
        self.assertTrue(f["route_variation"]); self.assertEqual(f["captures"],2); self.assertEqual(f["asymmetric_eyes"],0)
    def test_one_eye_flag(self):
        self.assertEqual(m.summarize([trace(dict(left_eye=1))])["families"][0]["asymmetric_eyes"],1)
    def test_legacy_not_invented(self):
        r=m.summarize(['{"schema":"rmgxr-inspector-1","frame":1}\n{"draw":1}'])
        self.assertEqual(r["missing_family_metadata"],1); self.assertEqual(r["families"],[])
    def test_bad_metadata(self):
        for bad in [dict(schema=2),dict(id="rom-id"),dict(routing_authority=True)]:
            with self.assertRaises(ValueError):m.summarize([trace({},**bad)])
    def test_collision_rejected(self):
        with self.assertRaises(ValueError):m.summarize([trace({}),trace({},target="depth")])
    def test_duplicate_rejected(self):
        with self.assertRaises(ValueError):m.summarize([trace({})+'\n{"draw":1}'])
    def test_size_bound(self):
        with self.assertRaises(ValueError):m.summarize([" "*(m.LIMIT+1)])
if __name__ == "__main__":unittest.main()
