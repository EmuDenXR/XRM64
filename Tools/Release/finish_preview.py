"""Create local release ZIPs and verify their source/binary correspondence."""
import hashlib
import json
import os
from pathlib import Path
import subprocess
import shutil
import sys
import zipfile
from prepare_portable import ROOT, RELEASE, PACKAGE, SOURCES, VERSION, UCRT, sha, write_json

def archive_tree(directory, output, stored=False):
    if output.exists():
        raise RuntimeError(f'Archive already exists: {output.name}')
    with zipfile.ZipFile(output, 'x', compression=zipfile.ZIP_STORED if stored else zipfile.ZIP_DEFLATED,
                         compresslevel=None if stored else 6) as archive:
        for path in sorted(directory.rglob('*')):
            if path.is_file():
                assert not path.name.endswith('.partial'), path
                info=zipfile.ZipInfo(directory.name+'/'+path.relative_to(directory).as_posix(),(2026,1,1,0,0,0))
                info.compress_type=zipfile.ZIP_STORED if stored else zipfile.ZIP_DEFLATED
                info.external_attr=0o100644<<16
                with path.open('rb') as source,archive.open(info,'w') as target:
                    shutil.copyfileobj(source,target)
    with zipfile.ZipFile(output) as archive:
        assert archive.testzip() is None

def run_release_tests():
    # Each package must pass a fresh full run. A CPU-only CI report or a
    # previous successful checkout cannot authorize creation of the ZIPs.
    script = ROOT / 'Tests/XR/suite.py'
    summary = script.parent / 'results/release/summary.json'
    summary.unlink(missing_ok=True)
    env = dict(os.environ, PATH=str(UCRT / 'bin') + os.pathsep + os.environ.get('PATH', ''),
               PYTHONUTF8='1')
    subprocess.run([sys.executable, '-B', str(script), '--package', str(PACKAGE)],
                   cwd=ROOT, env=env, check=True)
    report = json.loads(summary.read_text(encoding='utf-8'))
    if (report.get('profile') != 'release' or report.get('version') != VERSION or
            report.get('passed') is not True or not report.get('fixtures') or
            not report.get('steps') or any(s.get('passed') is not True for s in report['steps'])):
        raise RuntimeError('Full XR regression checks did not pass for this release')
    return report


def package_archives():
    xr = run_release_tests()
    binary_zip = RELEASE / f'XRM64-{VERSION}-Windows-x64-Portable.zip'
    deps_zip = RELEASE / f'XRM64-{VERSION}-Dependency-Sources.zip'
    archive_tree(PACKAGE, binary_zip)
    archive_tree(SOURCES, deps_zip, stored=True)
    return binary_zip, deps_zip, xr


if __name__ == '__main__':
    if not __debug__:
        raise RuntimeError('Release verification requires Python assertions')
    source_zip = RELEASE / f'XRM64-{VERSION}-Source.zip'
    assert source_zip.is_file()
    with zipfile.ZipFile(source_zip) as archive:
        assert archive.testzip() is None
        manifest = json.loads(archive.read('XRM64-source/SOURCE-MANIFEST.json'))
        for item in manifest:
            assert sha(ROOT / item['path']) == item['sha256'], f"Source drift: {item['path']}"
            assert hashlib.sha256(archive.read('XRM64-source/' + item['path'])).hexdigest() == item['sha256']
        assert not any(Path(n).suffix.lower() in {'.dll', '.lib', '.a', '.so', '.zip'} for n in archive.namelist())
    sources = json.loads((SOURCES / 'SOURCES.json').read_text(encoding='utf-8'))
    for record in sources:
        assert sha(SOURCES / record['file']) == record['sha256']
    subprocess.run([sys.executable, str(ROOT / 'Tools/Release/verify_portable.py')], check=True)
    subprocess.run([sys.executable, str(ROOT / 'Tools/Release/verify_icons.py')], check=True)
    binary_zip, deps_zip, xr = package_archives()
    artifacts = [dict(file=p.name, bytes=p.stat().st_size, sha256=sha(p)) for p in [binary_zip, source_zip, deps_zip]]
    (RELEASE / 'SHA256SUMS.txt').write_text(''.join(f"{a['sha256']}  {a['file']}\n" for a in artifacts), encoding='utf-8')
    report = dict(version=VERSION,published=False, support_button=False, source_files=len(manifest),
                  dependency_source_archives=len(sources), source_snapshot_matches=True,
                  binary_source='Fresh build from this source tree; see Tools/Release/build-preview.sh',
                  checks='Archive CRC, source inventory hashes, binary provenance, DLL import/load closure and full XR regression suite',
                  xr_regression=xr,
                  headset_test='Not run on this separately packaged build', artifacts=artifacts)
    write_json(RELEASE / f'XRM64-{VERSION}-package-report.json', report)
    print(json.dumps(report, indent=2))
