import importlib.util
import json
from pathlib import Path
path=Path(__file__).resolve().parents[2]/'Tools/Inspector/summarize_trace.py'
spec=importlib.util.spec_from_file_location('summary',path);module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
def trace(*rows):return '\n'.join(json.dumps(row)for row in rows)
header={'schema':'rmgxr-inspector-2','frame':7}
outcome={'kind':'route-outcome','frame':7,'draw':0,'callback_counts':dict(source=1,left_eye=1,right_eye=1,hud=0,other=0),'backdrop_cover_state':[1,2]}
result=module.summarize(trace(header,{'draw':0},outcome,{'end':True,'truncated':False}))
assert result['counts']['both_eyes']==1 and result['counts']['invalid_backdrop_domain']==1
assert result['missing_outcomes']==0 and result['orphan_outcomes']==0
partial=module.summarize(trace(header,{'draw':0,'eye_routes':None}))
assert partial['missing_outcomes']==1 and partial['truncated'] is None
assert partial['counts']['source_only']==0 # Missing observation is not a source-only decision.
duplicate=module.summarize(trace(header,{'draw':0},outcome,outcome,{'end':True,'truncated':True}))
assert duplicate['duplicate_record_ids']==1 and duplicate['truncated']
try:module.summarize(trace(header,{**outcome,'frame':8}))
except ValueError:pass
else:raise AssertionError('Mixed frames accepted')
print('Trace summary PASS: correlation, invalid domain, missing/duplicate records, truncation and mixed-frame guards')
