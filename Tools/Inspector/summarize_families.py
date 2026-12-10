"""Compare structural shader families across source captures. Never creates routing rules."""
import argparse
import json
import re
from collections import Counter
from pathlib import Path

LIMIT = 8 * 1024 * 1024

def summarize(texts):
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
    result = []
    for key, group in sorted(groups.items()):
        result.append(dict(id=key, kind=group["evidence"][0], target=group["evidence"][1], source=group["evidence"][2], position=group["evidence"][3], draws=group["draws"], captures=len(group["captures"]), routes=dict(sorted(group["routes"].items())), route_variation=len(group["routes"]) > 1, missing_outcomes=group["missing_outcomes"], asymmetric_eyes=group["asymmetric_eyes"]))
    return dict(schema="xrmg64-family-report-1", captures=captures, missing_family_metadata=missing, families=result, meaning="Structural evidence only. Route variation can be valid context; callbacks do not prove pixel visibility. No ROM/material inheritance or automatic profile edits.")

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
