import importlib.util
import json
from datetime import datetime,timedelta
from pathlib import Path
import tempfile
import unittest
spec=importlib.util.spec_from_file_location("temporal",Path(__file__).resolve().parents[2]/"Tools/Inspector/audit_temporal_routes.py")
m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)

def frame(n, route=(True,True,False),resolve=False,key="a",flags=0):
    return dict(name=str(n),sha256="test",time=datetime(2026,11,29)+timedelta(seconds=n//10),frame=n,
        draws=1,resolve_only=resolve,unique={key:({"draw":0,"descriptor_xr_flags":flags},route)},
        ambiguous=0,missing_routes=0,asymmetric_eyes=route[0]!=route[1],boundary={})

class TemporalAudit(unittest.TestCase):
    def test_resolve_is_not_class_demotion(self):
        r=m.audit([frame(1),frame(2,(False,False,False),True),frame(3)])
        self.assertEqual(r["totals"]["resolve_only_updates"],1)
        self.assertEqual(r["totals"]["compared_unique_draws"],1)
        self.assertEqual(r["totals"]["observed_route_changes"],0)
    def test_real_change_observed_without_forcing_class(self):
        r=m.audit([frame(1),frame(2,(False,False,True),flags=2)])
        self.assertEqual(r["totals"]["observed_route_changes"],1)
        self.assertEqual(r["totals"]["observed_flag_changes"],1)
        self.assertFalse(r["routing_authority"])
    def test_target_or_element_change_is_not_same_draw(self):
        r=m.audit([frame(1),frame(2,key="other")])
        self.assertEqual(r["totals"]["compared_unique_draws"],0)
    def test_epoch_restart_not_compared(self):
        r=m.audit([frame(40),frame(1,(False,False,True))])
        self.assertEqual(r["totals"]["sequences"],2)
        self.assertEqual(r["totals"]["compared_unique_draws"],0)
    def test_missing_both_eyes_not_asymmetric(self):
        r=m.audit([frame(1,(False,False,True)),frame(2,(True,False,False))])
        self.assertEqual(r["totals"]["asymmetric_eyes"],1)
    def test_ambiguous_signature_not_compared(self):
        with tempfile.TemporaryDirectory() as d:
            p=Path(d)/"inspector-burst-20261129-010000-frame1.jsonl"
            rows=[dict(draw=i,pipeline="x",primitive="triangles",color_address=22) for i in [0,1]]
            rows += [dict(kind="route-outcome",draw=i,callback_counts=dict(left_eye=1,right_eye=1)) for i in [0,1]]
            p.write_text("\n".join(map(json.dumps,rows)))
            f=m.read_frame(p)
            self.assertEqual(f["ambiguous"],2);self.assertEqual(f["unique"],{})
    def test_duplicate_draw_rejected(self):
        with tempfile.TemporaryDirectory() as d:
            p=Path(d)/"inspector-burst-20261129-010000-frame1.jsonl"
            p.write_text('{"draw":0,"pipeline":"x"}\n'*2)
            with self.assertRaises(ValueError):m.read_frame(p)
if __name__=="__main__":unittest.main()
