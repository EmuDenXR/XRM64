"""Read-only audit of capture sequences. Observations, never routing authority.

A unique draw signature permits a route comparison; reused signatures remain
ambiguous. Resolve-only updates do not prove loss of world/HUD classification.
The capture does not contain complete geometry, so this is not image replay.
"""
import argparse
from collections import Counter, defaultdict
from datetime import datetime
import hashlib
import json
from pathlib import Path
import re

LIMIT = 64 * 1024 * 1024
NAME = re.compile(r".*-(\d{8})-(\d{6})-frame(\d+)\.jsonl$")
CONTEXT = ("pipeline", "material", "element", "primitive", "target",
           "color_address", "depth_address", "color_width", "color_height",
           "geometry_mode", "depth_compare", "depth_update", "texture_enabled")

def read_frame(path):
    if path.stat().st_size > LIMIT:
        raise ValueError("Capture exceeds bounded reader: " + path.name)
    digest = hashlib.sha256()
    draws, routes, boundary = {}, {}, {}
    with path.open("rb") as stream:
        for line in stream:
            digest.update(line)
            if not line.strip():
                continue
            row = json.loads(line)
            if row.get("kind") == "route-outcome":
                if row["draw"] in routes:
                    raise ValueError("Duplicate route outcome: " + path.name)
                routes[row["draw"]] = row
            elif row.get("kind") == "native-boundary":
                boundary = row
            elif "pipeline" in row and "draw" in row:
                if row["draw"] in draws:
                    raise ValueError("Duplicate draw: " + path.name)
                draws[row["draw"]] = row
    # Source metadata is recorded before final routing. Resolve is identified by
    # its outcome, never by a missing triangle or a large screen-sized rectangle.
    resolve_only = bool(draws) and all(
        "copy-resolve" in routes.get(i, {}).get("reasons", []) for i in draws)
    groups = defaultdict(list)
    asymmetric = 0
    missing = 0
    for i, draw in draws.items():
        route = routes.get(i)
        if route is None:
            missing += 1
            continue
        calls = route.get("callback_counts", {})
        left, right = bool(calls.get("left_eye")), bool(calls.get("right_eye"))
        asymmetric += left != right
        key = tuple(draw.get(k) for k in CONTEXT)
        # Routing is observed separately from the shader family and input flags.
        groups[key].append((draw, (left, right, bool(calls.get("hud")))))
    unique = {k: rows[0] for k, rows in groups.items() if len(rows) == 1}
    match = NAME.fullmatch(path.name)
    if not match:
        raise ValueError("Unsupported capture name: " + path.name)
    return dict(name=path.name, sha256=digest.hexdigest(),
                time=datetime.strptime(match[1] + match[2], "%Y%m%d%H%M%S"),
                frame=int(match[3]), draws=len(draws), resolve_only=resolve_only,
                unique=unique, ambiguous=sum(len(v) for v in groups.values() if len(v)>1),
                missing_routes=missing, asymmetric_eyes=asymmetric,
                boundary=boundary)

def audit(frames):
    totals = Counter(frames=0, draws=0, resolve_only_updates=0,
                     ambiguous_draws=0, missing_routes=0, asymmetric_eyes=0,
                     compared_unique_draws=0, observed_route_changes=0,
                     observed_flag_changes=0, sequences=0)
    previous = None
    last = None
    changes = []
    manifest = []
    for frame in frames:
        totals["frames"] += 1
        for source, target in [("draws","draws"),("ambiguous","ambiguous_draws"),
                               ("missing_routes","missing_routes"),("asymmetric_eyes","asymmetric_eyes")]:
            totals[target] += frame[source]
        continuous = last is not None and 0 < frame["frame"]-last["frame"] <= 8 and 0 <= (frame["time"]-last["time"]).total_seconds() <= 3
        if not continuous:
            previous = None
            totals["sequences"] += 1
        last = frame
        manifest.append({k:frame[k] for k in ("name","sha256","frame","draws","resolve_only","ambiguous","missing_routes","asymmetric_eyes")})
        if frame["resolve_only"]:
            totals["resolve_only_updates"] += 1
            continue
        if previous:
            for key in previous["unique"].keys() & frame["unique"].keys():
                a, old = previous["unique"][key]
                b, new = frame["unique"][key]
                totals["compared_unique_draws"] += 1
                route_changed = old != new
                flags_changed = a.get("descriptor_xr_flags") != b.get("descriptor_xr_flags")
                totals["observed_route_changes"] += route_changed
                totals["observed_flag_changes"] += flags_changed
                if (route_changed or flags_changed) and len(changes) < 256:
                    changes.append(dict(before=previous["name"], after=frame["name"],
                        before_draw=a["draw"], after_draw=b["draw"],
                        before_route=old, after_route=new,
                        before_flags=a.get("descriptor_xr_flags"), after_flags=b.get("descriptor_xr_flags")))
        previous = frame
    return dict(schema=1, routing_authority=False, totals=dict(totals),
        limitations=["Unique signatures are candidate correspondences, not object identity.",
            "Route changes can be legitimate transitions; this audit does not label them as defects.",
            "Partial clip samples cannot reproduce complete game geometry or prove pixel visibility.",
            "Historical captures have no triangle_evidence_family; new captures add explicit decision evidence."],
        changes=changes, manifest=manifest)

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory",type=Path)
    parser.add_argument("--prefix",action="append",required=True,help="Capture date/time prefix, e.g. 20261129")
    parser.add_argument("--output",type=Path,required=True)
    args=parser.parse_args()
    files=sorted({p for prefix in args.prefix for p in args.directory.glob("*-"+prefix+"*.jsonl") if NAME.fullmatch(p.name)}, key=lambda p:(NAME.fullmatch(p.name)[1],NAME.fullmatch(p.name)[2],int(NAME.fullmatch(p.name)[3])))
    if not files:parser.error("No matching source captures")
    # Generator keeps only the previous two source frames resident.
    report=audit(read_frame(path) for path in files)
    args.output.write_text(json.dumps(report,indent=2)+"\n")
    print(json.dumps(report["totals"],indent=2))
if __name__ == "__main__":main()
