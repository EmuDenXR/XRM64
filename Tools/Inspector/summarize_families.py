"""Compare structural shader families across source captures. Never creates routing rules."""
import argparse
import json
import hashlib
import math
import re
from collections import Counter
from pathlib import Path

LIMIT = 8 * 1024 * 1024

def model_groups(rows, metadata):
    """Observe shared native transforms. A transform can cover several objects."""
    footer = rows[-1]
    if (footer.get("end") is not True or footer.get("truncated") is not False
            or footer.get("dropped") != 0
            or any(x.get("kind") == "omitted-triangle-draws" for x in rows)):
        return None
    transforms = {}
    for row in metadata.values():
        family = row.get("shader_family") or {}
        if (row.get("primitive") != "triangles" or family.get("position") != "clip"
                or family.get("kind") not in ("native-depth-geometry", "native-layer")
                or family.get("target") != "main-sized-color"
                or family.get("source") not in ("texture", "none")
                or row.get("forced_combined") is not False):
            continue
        triangle = row.get("triangle_evidence") or {}
        refs = triangle.get("references")
        model = row.get("modelview")
        if (triangle.get("supported") is not True or triangle.get("nonfinite") != 0
                or type(refs) is not int or refs < 3 or refs % 3
                or not isinstance(model, list) or len(model) != 16
                or any(type(x) not in (int, float) or not math.isfinite(x) for x in model)
                or model[3::4] != [0, 0, 0, 1] or not any(model[12:15])):
            continue
        parts, materials = transforms.setdefault(tuple(model), (Counter(), set()))
        parts[family["id"], refs] += 1
        material = row.get("material")
        if isinstance(material, str):
            materials.add(material)
    return transforms or None


def summarize_models(frames):
    """Group by shader and mesh evidence across frames, never by address/pose."""
    groups = {}
    for index, transforms in enumerate(frames):
        if transforms is None:
            continue
        for matrix, (parts, materials) in transforms.items():
            signature = tuple(sorted((key, refs, n) for (key, refs), n in parts.items()))
            group = groups.setdefault(signature, dict(counts=Counter(), variants=set(), positions=[]))
            group["counts"][index] += 1
            if materials:
                group["variants"].add(tuple(sorted(materials)))
            if len(group["positions"]) < 8 and matrix[12:15] not in group["positions"]:
                group["positions"].append(matrix[12:15])
    result = []
    for parts, group in sorted(groups.items()):
        counts = [group["counts"][i] if f is not None else None for i, f in enumerate(frames)]
        known = [count for count in counts if count is not None]
        key = hashlib.sha256(json.dumps(parts, separators=(",", ":")).encode("ascii")).hexdigest()[:24]
        result.append(dict(id="mg1-" + key, parts=parts, transforms_by_capture=counts,
                           count_changed=len(set(known)) > 1, multiple_transforms=max(known) > 1,
                           material_combinations=len(group["variants"]),
                           sample_translations=group["positions"], routing_authority=False))
    # Keep exact topology groups separate, but also report multi-shader
    # combinations. Animation or a changing submesh can add/remove parts.
    combos = {}
    for group in result:
        keys = tuple(sorted({key for key, _, _ in group["parts"]}))
        if len(keys) < 2:
            continue
        combined = combos.setdefault(keys, dict(families=keys, groups=[],
            transforms_by_capture=[0 if f is not None else None for f in frames]))
        combined["groups"].append(group["id"])
        for i, count in enumerate(group["transforms_by_capture"]):
            if count is not None:
                combined["transforms_by_capture"][i] += count
    return dict(groups=result, shader_combinations=list(combos.values()), meaning=(
        "Input order. Only complete native triangle captures contribute. Null indicates insufficient evidence. "
        "Each group shares shader families and triangle reference counts. A transform can cover multiple "
        "objects and one object can use multiple transforms. Counts refer to submitted transforms only."))



def summarize(texts):
    frames = []
    groups = {}
    missing = 0
    captures = 0
    for text in texts:
        if len(text.encode("utf-8")) > LIMIT:
            raise ValueError("Trace exceeds 8 MiB")
        rows = [json.loads(line) for line in text.splitlines() if line.strip()]
        if not rows or rows[0].get("schema") not in {"rmgxr-inspector-1", "rmgxr-inspector-2"}:
            raise ValueError("Unknown inspector schema")
        frame = rows[0]["frame"]
        metadata, outcomes = {}, {}
        for row in rows[1:]:
            if "draw" not in row:
                continue
            if row.get("frame", frame) != frame:
                raise ValueError("Mixed frame identities")
            table = outcomes if row.get("kind") == "route-outcome" else metadata
            if row["draw"] in table:
                raise ValueError("Duplicate draw identity")
            table[row["draw"]] = row
        captures += 1
        for draw, row in metadata.items():
            family = row.get("shader_family")
            if family is None:
                missing += 1
                continue
            if family.get("schema") != 1 or not re.fullmatch(r"sf1-[0-9a-f]{1,16}", family.get("id", "")):
                raise ValueError("Invalid shader family schema/key")
            if family.get("routing_authority") is not False:
                raise ValueError("Family metadata must not authorize routing")
            evidence = tuple(family.get(x) for x in ("kind", "target", "source", "position"))
            if any(not isinstance(x, str) for x in evidence):
                raise ValueError("Incomplete shader family evidence")
            group = groups.setdefault(family["id"], dict(evidence=evidence, draws=0, captures=set(), routes=Counter(), missing_outcomes=0, asymmetric_eyes=0))
            if group["evidence"] != evidence:
                raise ValueError("Conflicting evidence for one family key")
            group["draws"] += 1
            group["captures"].add(captures)
            outcome = outcomes.get(draw)
            if outcome is None:
                group["missing_outcomes"] += 1
                continue
            counts = outcome["callback_counts"]
            route = tuple(name for name in ("source", "left_eye", "right_eye", "hud", "other") if counts.get(name, 0) > 0)
            group["routes"]["+".join(route) or "none"] += 1
            group["asymmetric_eyes"] += (counts.get("left_eye", 0) > 0) != (counts.get("right_eye", 0) > 0)
        frames.append(model_groups(rows, metadata))
    result = []
    for key, group in sorted(groups.items()):
        result.append(dict(id=key, kind=group["evidence"][0], target=group["evidence"][1], source=group["evidence"][2], position=group["evidence"][3], draws=group["draws"], captures=len(group["captures"]), routes=dict(sorted(group["routes"].items())), route_variation=len(group["routes"]) > 1, missing_outcomes=group["missing_outcomes"], asymmetric_eyes=group["asymmetric_eyes"]))
    return dict(schema="xrmg64-family-report-1", captures=captures, missing_family_metadata=missing, families=result, model_groups=summarize_models(frames), meaning="Structural evidence only. Route variation can be valid context; callbacks do not prove pixel visibility. No ROM/material inheritance or automatic profile edits.")

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("traces", nargs="+", type=Path)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    if len(args.traces) > 64:
        parser.error("At most 64 captures per report")
    try:
        texts = []
        for path in args.traces:
            if path.stat().st_size > LIMIT:
                raise ValueError("Trace exceeds 8 MiB")
            texts.append(path.read_text(encoding="utf-8"))
        result = json.dumps(summarize(texts), indent=2) + "\n"
        if args.output:
            args.output.write_text(result, encoding="utf-8")
        else:
            print(result, end="")
    except (ValueError, KeyError, TypeError) as error:
        parser.error(str(error))
