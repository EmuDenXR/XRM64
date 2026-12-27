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

def model_trace(frame, models, truncated=False):
    draws = [dict(schema="rmgxr-inspector-2", frame=frame)]
    for index, (position, material, n) in enumerate(models):
        draws.append(dict(draw=index, primitive="triangles", forced_combined=False,
                          material=material, modelview=[1,0,0,0,0,1,0,0,0,0,1,0,position,2,3,1],
                          triangle_evidence=dict(supported=True, nonfinite=0, references=n),
                          shader_family=dict(schema=1, id="sf1-123", kind="native-layer",
                                             target="main-sized-color", source="texture",
                                             position="clip", routing_authority=False)))
    draws.append(dict(end=True, truncated=truncated, dropped=0))
    return "\n".join(map(json.dumps, draws))


class VariableModels(unittest.TestCase):
    def test_motion_and_material_changes(self):
        a = model_trace(1, [(12, "a", 6), (12, "b", 12), (18, "a", 6), (18, "b", 12)])
        b = model_trace(2, [(17, "x", 12), (17, "y", 6)])
        c = model_trace(3, [(23, "a", 9)])
        d = model_trace(4, [(13, "a", 6)], truncated=True)
        e = model_trace(5, [])
        groups = m.summarize([a,b,c,d,e])["model_groups"]["groups"]
        self.assertEqual(len(groups), 2)
        original = next(g for g in groups if g["multiple_transforms"])
        self.assertEqual(original["transforms_by_capture"], [2,1,0,None,None])
        self.assertEqual(original["material_combinations"], 2)
        self.assertTrue(original["count_changed"])
        self.assertFalse(original["routing_authority"])
        self.assertEqual(m.summarize([b])["model_groups"]["groups"][0]["id"], original["id"])

    def test_unsafe_or_partial_data_do_not_imply_absence(self):
        a = model_trace(1, [(12, "a", 6)])
        for key in ("forced_combined", "modelview", "primitive", "triangle_evidence"):
            rows = list(map(json.loads, a.splitlines()))
            rows[1].pop(key)
            altered = "\n".join(map(json.dumps, rows))
            groups = m.summarize([a,altered])["model_groups"]["groups"]
            self.assertEqual(groups[0]["transforms_by_capture"], [1,None])
            self.assertFalse(groups[0]["count_changed"])

    def test_changing_submesh_keeps_distinct_topologies(self):
        def two_families(count):
            rows = list(map(json.loads, model_trace(1, [(12, "a", 6), (12, "b", count)]).splitlines()))
            rows[2]["shader_family"]["id"] = "sf1-888"
            return "\n".join(map(json.dumps, rows))
        models = m.summarize([two_families(12),two_families(24)])["model_groups"]
        self.assertEqual(len(models["groups"]), 2)
        self.assertEqual(len(models["shader_combinations"]), 1)
        self.assertEqual(models["shader_combinations"][0]["transforms_by_capture"], [1,1])




if __name__ == "__main__":unittest.main()
