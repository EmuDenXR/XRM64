"""Fail-closed source publication audit. Never prints matching secret values."""
from __future__ import annotations
import argparse
import hashlib
import json
from pathlib import Path, PurePosixPath
import re
import subprocess
import zipfile

ROOT = Path(__file__).resolve().parents[2]
DENIED_SUFFIXES = {'.z64', '.n64', '.v64', '.rom', '.sav', '.sra', '.eep', '.mpk', '.hts', '.htc', '.apk', '.aab', '.dmp', '.pem', '.key'}
DENIED_PARTS = {'rendertraces', 'crashdumps', 'diagnostics', 'roms', 'saves', 'texture_dump', 'hires_texture'}
SECRETS = (
    ('github-token', re.compile(rb'\bgh[pousr]_[A-Za-z0-9]{36,255}\b')),
    ('github-fine-token', re.compile(rb'\bgithub_pat_[A-Za-z0-9_]{50,255}\b')),
    ('private-key', re.compile(rb'-----BEGIN (?:RSA |EC |OPENSSH |DSA )?PRIVATE KEY-----')),
    ('aws-key', re.compile(rb'\b(?:AKIA|ASIA)[A-Z0-9]{16}\b')),
    ('api-secret', re.compile(rb'\bsk-(?:proj-|svcacct-)?[A-Za-z0-9_-]{40,255}\b')),
)

def git(*args: str, data: bytes | None = None) -> bytes:
    return subprocess.run(['git', *args], cwd=ROOT, input=data, stdout=subprocess.PIPE,
                          stderr=subprocess.PIPE, check=True).stdout

def path_issue(name: str) -> str | None:
    p = PurePosixPath(name)
    parts = {part.lower() for part in p.parts}
    if p.is_absolute() or '..' in p.parts:
        return 'unsafe-path'
    if p.suffix.lower() in DENIED_SUFFIXES or re.search(r'\.st[0-9]+$', p.name, re.I):
        return 'user-state-or-generated-artifact'
    if parts & DENIED_PARTS or name.lower().startswith('tests/xr/results/'):
        return 'private-runtime-data'
    if p.name.lower() == '.env' or p.name.lower().startswith('.env.'):
        return 'environment-file'
    return None

def secret_findings(data: bytes):
    for label, pattern in SECRETS:
        if pattern.search(data):
            yield label  # Never echo data, line contents, or token fragments.

def audit(history: bool = False):
    candidates = sorted(set(git('ls-files', '-z', '--cached', '--others', '--exclude-standard').decode('utf-8').split('\0')) - {''})
    findings, manifest, vendor = [], [], []
    for name in candidates:
        p = ROOT / name
        if not p.exists():
            continue  # A staged/development deletion is not exported.
        problem = path_issue(name)
        if problem:
            findings.append(dict(path=name, rule=problem, scope='working-tree'))
        if p.is_symlink() or not p.resolve().is_relative_to(ROOT.resolve()):
            findings.append(dict(path=name, rule='symlink-or-external-source', scope='working-tree'))
            continue
        if not p.is_file():
            findings.append(dict(path=name, rule='not-regular-file', scope='working-tree'))
            continue
        data = p.read_bytes()
        for rule in secret_findings(data):
            findings.append(dict(path=name, rule=rule, scope='working-tree'))
        if p.suffix.lower() == '.zip':
            try:
                with zipfile.ZipFile(p) as archive:
                    members = archive.infolist()
                    if len(members) > 100000 or sum(x.file_size for x in members) > 512*1024*1024:
                        findings.append(dict(path=name, rule='archive-size-limit', scope='working-tree'))
                    for member in members:
                        if path_issue(member.filename):
                            findings.append(dict(path=name, member=member.filename, rule='archive-private-payload', scope='working-tree'))
            except zipfile.BadZipFile:
                findings.append(dict(path=name, rule='invalid-archive', scope='working-tree'))
        if p.suffix.lower() in {'.dll', '.lib', '.a', '.so', '.dylib', '.zip'}:
            if name.startswith('Source/3rdParty/'):
                vendor.append(dict(path=name, bytes=len(data)))
            else:
                findings.append(dict(path=name, rule='unreviewed-binary', scope='working-tree'))
        manifest.append(dict(path=name, bytes=len(data), sha256=hashlib.sha256(data).hexdigest()))
    history_count = 0
    if history:
        objects = {}
        for line in git('rev-list', '--objects', '--all').decode('utf-8').splitlines():
            sha, _, name = line.partition(' ')
            if name:
                objects[sha] = name
        check = git('cat-file', '--batch-check=%(objectname) %(objecttype) %(objectsize)', data=('\n'.join(objects)+'\n').encode())
        blobs = [(sha, int(size)) for sha, kind, size in map(str.split, check.decode().splitlines()) if kind == 'blob']
        process = subprocess.Popen(['git', 'cat-file', '--batch'], cwd=ROOT,
                                   stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
        try:
            for sha, size in blobs:
                name = objects[sha]
                issue = path_issue(name)
                if issue:
                    findings.append(dict(path=name, object=sha, rule=issue, scope='git-history'))
                process.stdin.write((sha+'\n').encode()); process.stdin.flush()
                header = process.stdout.readline().decode().split()
                if len(header) != 3 or header[0] != sha or header[1] != 'blob' or int(header[2]) != size:
                    raise ValueError('Unexpected git batch response')
                data = process.stdout.read(size)
                if len(data) != size or process.stdout.read(1) != b'\n':
                    raise ValueError('Truncated git object')
                for rule in secret_findings(data):
                    findings.append(dict(path=name, object=sha, rule=rule, scope='git-history'))
                history_count += 1
        finally:
            process.stdin.close(); process.stdout.close(); process.wait(timeout=10)
    required = ['LICENSE', 'README.md', 'docs/SOURCE-IMPORT.json']
    for name in required:
        if not (ROOT/name).is_file():
            findings.append(dict(path=name, rule='missing-source-provenance', scope='working-tree'))
    return dict(schema='xrmg64-publication-audit-1', ok=not findings, files=len(manifest),
                bytes=sum(x['bytes'] for x in manifest), history_blobs=history_count,
                findings=findings, reviewed_vendor_dependencies=vendor, manifest=manifest,
                limitations='Pattern/path audit, not proof of absence of every secret or a license opinion. Vendor dependencies retain original notices.')

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--history', action='store_true')
    parser.add_argument('--output', type=Path)
    args = parser.parse_args()
    result = audit(args.history)
    if args.output:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_bytes((json.dumps(result, indent=2)+'\n').encode())
    summary = {k: v for k, v in result.items() if k not in {'manifest', 'reviewed_vendor_dependencies', 'findings'}}
    summary['finding_count'] = len(result['findings'])
    summary['findings_first_20'] = result['findings'][:20]
    print(json.dumps(summary, indent=2))
    raise SystemExit(0 if result['ok'] else 1)
