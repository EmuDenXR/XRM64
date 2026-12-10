"""Export audited source only; no runtime binaries, user data or installation."""
import argparse
import hashlib
import json
from pathlib import Path
import zipfile
from audit_publication import audit, ROOT

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--preview", action="store_true", help="Export the preview source without unused precompiled vendor binaries")
    args = parser.parse_args()
    destination = args.output.resolve()
    allowed = (ROOT/"Build/Release").resolve()
    if not destination.is_relative_to(allowed) or destination.suffix.lower() != ".zip":
        parser.error("Output must be a .zip inside ignored Build/Release")
    if destination.exists():
        parser.error("Output already exists; choose a new filename")
    report = audit(history=True)
    if not report["ok"]:
        raise SystemExit("Publication audit failed; no archive created")
    if args.preview:
        report['manifest'] = [item for item in report['manifest']
            if Path(item['path']).suffix.lower() not in {'.dll', '.lib', '.a', '.so', '.dylib', '.zip'}
            and not item['path'].startswith('docs/inspector/')
            and item['path'] not in {
                'docs/HANDOFF.md',
                'docs/release/ACCEPTED-WINDOWS-BASELINE.json',
                'docs/release/ALPHA-GATE.md',
                'docs/release/FIRST-PREVIEW-PLAN.md',
                'docs/release/REVIEW-20261113.md',
                'docs/release/TOP50-TEST-QUEUE.json',
            }]
        report['files'] = len(report['manifest'])
    destination.parent.mkdir(parents=True, exist_ok=True)
    try:
        with zipfile.ZipFile(destination, "x", compression=zipfile.ZIP_DEFLATED, compresslevel=6) as archive:
            for item in report["manifest"]:
                data = (ROOT/item["path"]).read_bytes()
                if hashlib.sha256(data).hexdigest() != item["sha256"]:
                    raise ValueError("Source changed during export")
                info = zipfile.ZipInfo("XRM64-source/"+item["path"], (2026, 1, 1, 0, 0, 0))
                info.compress_type = zipfile.ZIP_DEFLATED
                # Retain script execute bits where provided by the local checkout.
                info.external_attr = ((0o100755 if (ROOT/item["path"]).stat().st_mode & 0o111 else 0o100644) << 16)
                archive.writestr(info, data)
            info = zipfile.ZipInfo("XRM64-source/SOURCE-MANIFEST.json", (2026, 1, 1, 0, 0, 0))
            info.compress_type = zipfile.ZIP_DEFLATED
            archive.writestr(info, json.dumps(report["manifest"], indent=2)+"\n")
        digest = hashlib.sha256(destination.read_bytes()).hexdigest()
        destination.with_suffix(".zip.sha256").write_text(digest+"  "+destination.name+"\n", encoding="utf-8")
        print(json.dumps(dict(archive=str(destination), sha256=digest, files=report["files"], kind="source-only, not a playable distribution")))
    except BaseException:
        destination.unlink(missing_ok=True)
        raise
