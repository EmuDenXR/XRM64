"""Prepare an isolated portable preview and its dependency/source inventory."""
from __future__ import annotations
import argparse
import concurrent.futures
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import zipfile

ROOT = Path(__file__).resolve().parents[2]
RELEASE = ROOT / 'Build/Release'
VERSION = (ROOT / 'VERSION').read_text(encoding='utf-8').strip()
PACKAGE = RELEASE / ('Package-staging/XRM64-'+VERSION+'-Windows-x64')
MSYS = Path('C:/msys64')
UCRT = MSYS / 'ucrt64'
OBJDUMP = UCRT / 'bin/objdump.exe'

COMPATIBILITY_PROFILE_DIR = Path('Data/RMG-XR/HunterProfiles')
COMPATIBILITY_PROFILE_SOURCES = (
    ROOT / 'Tools/Trials/Profiles/GAUNTLET_LEGENDS.rmgxr-hunter.csv',
    ROOT / 'profiles/hunter/Killer_Instinct_Gold.rmgxr-hunter.csv',
    ROOT / 'profiles/hunter/MORTAL_KOMBAT_4.rmgxr-hunter.csv',
)
SOURCES = RELEASE / 'DependencySources'

def sha(path):
    with Path(path).open('rb') as f:
        return hashlib.file_digest(f, 'sha256').hexdigest()

def write_json(path, value):
    path.write_text(json.dumps(value, indent=2) + '\n', encoding='utf-8')

def metadata(path):
    data = path.read_text(encoding='utf-8')
    return {key: value.strip().splitlines() for key, value in
            re.findall(r'%([^%]+)%\n(.*?)(?=\n%|\Z)', data, re.S)}

def package_database():
    packages, owners = {}, {}
    for directory in (MSYS / 'var/lib/pacman/local').iterdir():
        if not directory.is_dir() or not (directory / 'desc').exists():
            continue
        meta = metadata(directory / 'desc')
        name = meta['NAME'][0]
        if not name.startswith('mingw-w64-ucrt-x86_64-'):
            continue
        meta['files'] = (directory / 'files').read_text(encoding='utf-8').splitlines()
        packages[name] = meta
        for filename in meta['files']:
            owners[filename.casefold()] = name
    return packages, owners

def imports(path):
    result = subprocess.run([str(OBJDUMP), '-p', str(path)], check=True,
                            stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    return re.findall(r'DLL Name:\s*(\S+)', result.stdout.decode('utf-8', 'replace'))

def install_compatibility_profiles(package):
    directory = Path(package) / COMPATIBILITY_PROFILE_DIR
    directory.mkdir(parents=True, exist_ok=True)
    for source in COMPATIBILITY_PROFILE_SOURCES:
        content = source.read_bytes()
        try:
            with (directory / source.name).open('xb') as destination:
                destination.write(content)
        except FileExistsError:
            # Preserve an existing profile, including an explicit disabled version.
            continue


def stage():
    fresh = RELEASE / 'Windows-stage/Bin/Release'
    if PACKAGE.exists():
        raise RuntimeError('Package directory exists; use a fresh output, never merge with user data')
    assert (fresh / 'XRM64.exe').is_file(), 'Build/install the preview first'
    shutil.copytree(fresh, PACKAGE, ignore=shutil.ignore_patterns('*.a', '*.dmp', '*.log', 'XRMG64.exe', 'RMG.exe'))
    (PACKAGE / 'portable.txt').write_text('', encoding='utf-8')
    (PACKAGE / 'interface-preview.txt').write_text('', encoding='utf-8')
    install_compatibility_profiles(PACKAGE)
    # Qt runtime-loaded plugins, in addition to the recursively discovered DLLs.
    plugins = ['platforms/qwindows.dll', 'styles/qmodernwindowsstyle.dll',
               'iconengines/qsvgicon.dll',
               'imageformats/qico.dll', 'imageformats/qjpeg.dll',
               'imageformats/qsvg.dll', 'tls/qschannelbackend.dll']
    for name in plugins:
        dst = PACKAGE / 'plugins' / name
        dst.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(UCRT / 'share/qt6/plugins' / name, dst)
    (PACKAGE / 'qt.conf').write_text('[Paths]\nPlugins=plugins\n', encoding='utf-8')
    packages, owners = package_database()
    copied, system, package_names = {}, set(), set()
    queue = list(PACKAGE.rglob('*.dll')) + [PACKAGE / 'XRM64.exe']
    scanned = set()
    while queue:
        binary = queue.pop()
        if binary in scanned:
            continue
        scanned.add(binary)
        for name in imports(binary):
            # Prefer shipped module names over system or toolchain copies.
            if any(p.name.casefold() == name.casefold() for p in PACKAGE.rglob('*.dll')):
                continue
            candidate = UCRT / 'bin' / name
            if candidate.is_file():
                target = PACKAGE / name
                shutil.copy2(candidate, target)
                queue.append(target)
                copied[name] = str(candidate.relative_to(MSYS)).replace('\\', '/')
            elif name.lower().startswith(('api-ms-', 'ext-ms-')) or (Path(os.environ['SystemRoot']) / 'System32' / name).is_file():
                system.add(name)
            else:
                raise RuntimeError(f'Unresolved import: {name} from {binary.name}')
    for binary in PACKAGE.rglob('*.dll'):
        relative = str(binary.relative_to(PACKAGE)).replace('\\', '/')
        upstream_path = ('ucrt64/share/qt6/' + relative if relative.startswith('plugins/')
                         else 'ucrt64/bin/' + binary.name)
        owner = owners.get(upstream_path.casefold())
        if owner:
            package_names.add(owner)
    inventory = []
    licenses = PACKAGE / 'licenses'
    licenses.mkdir(exist_ok=True)
    shutil.copy2(ROOT / 'LICENSE', licenses / 'GPL-3.0.txt')
    for name in sorted(package_names):
        meta = packages[name]
        copied_notices = 0
        for filename in meta['files']:
            if ('/share/licenses/' in filename or Path(filename).name.lower() in {'license', 'copying', 'copyright'}) and (MSYS / filename).is_file():
                tail = filename.split('/share/licenses/', 1)[1] if '/share/licenses/' in filename else filename.split('/share/', 1)[-1]
                target = licenses / 'runtime' / tail
                target.parent.mkdir(parents=True, exist_ok=True)
                shutil.copy2(MSYS / filename, target)
                copied_notices += 1
        source_name = f"{meta['BASE'][0]}-{meta['VERSION'][0]}.src.tar.zst"
        inventory.append(dict(package=name, version=meta['VERSION'][0],
            base=meta['BASE'][0], license=meta.get('LICENSE', []),
            source='https://repo.msys2.org/mingw/sources/' + source_name,
            notice_files=copied_notices))
    for path in (ROOT / 'Source/3rdParty').rglob('*'):
        if not path.is_file() or not re.match(r'^(licen[cs]e|copying|copyright|notice|gpl|lgpl)(\.|-|$|s$)', path.name, re.I):
            continue
        relative = path.relative_to(ROOT)
        if 'vosk-api' in relative.parts or 'mupen64plus-video-angrylion-plus' in relative.parts:
            continue  # Not built or distributed in this preview.
        target = licenses / relative
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(path, target)
    shutil.copy2(ROOT / 'Data/font-LICENSE.txt', licenses / 'FreeSans.txt')
    shutil.copy2(ROOT / 'Artwork/RMG.svg', licenses / 'RMG-icon-source.svg')
    for path in (ROOT / 'Artwork').glob('*NOTICE*'):
        shutil.copy2(path, licenses / path.name)
    for path in (ROOT / 'Artwork').glob('*LICENSE*'):
        shutil.copy2(path, licenses / path.name)
    (PACKAGE / 'START-HERE.txt').write_text(
        f'XRM64 {VERSION}\n\nExtract the entire ZIP, then open XRM64.exe.\n'
        'Connect your PC headset runtime for VR. Use Start ROM to open your game.\n'
        'VR settings contains display modes, controls and per-game settings.\n'
        'During play, Tab switches between VR and the normal desktop view.\n'
        'SBS works without OpenXR. MR uses Virtual Desktop passthrough.\n'
        'ROMs are not included. Use game files you are legally entitled to use.\n\n'
        'Independent project; not affiliated with or endorsed by Nintendo or Meta.\n'
        'Built on RMG, Mupen64Plus and GLideN64. See licenses and SOURCE.txt.\n',
        encoding='utf-8')
    shutil.copy2(ROOT / 'docs/release/SOURCE.txt', PACKAGE / 'SOURCE.txt')
    shutil.copy2(ROOT / 'docs/QUICK-START.md', PACKAGE / 'QUICK-START.md')
    shutil.copy2(ROOT / 'docs/release/COMPATIBILITY.md', PACKAGE / 'COMPATIBILITY.md')
    notes=(ROOT / 'docs/release/RELEASE-NOTES.md').read_text(encoding='utf-8')
    (PACKAGE / 'RELEASE-NOTES.md').write_text(notes.replace('../QUICK-START.md','QUICK-START.md'),encoding='utf-8')
    write_json(RELEASE / 'runtime-inventory.json', dict(packages=inventory,
               system_imports=sorted(system), dependency_copies=copied))
    write_json(licenses / 'RUNTIME-PACKAGES.json', inventory)
    print(f'Staged {len(scanned)} binaries; {len(inventory)} runtime packages', flush=True)

def download(url, target):
    if target.is_file() and target.stat().st_size:
        return
    target.parent.mkdir(parents=True, exist_ok=True)
    partial = target.with_name(target.name + '.partial')
    subprocess.run(['C:/Windows/System32/curl.exe', '--fail', '--location', '--silent', '--show-error',
                    '--connect-timeout', '20', '--max-time', '300', '--retry', '2',
                    url, '--output', str(partial)], check=True)
    assert partial.stat().st_size > 100
    partial.replace(target)

def fetch():
    inventory = json.loads((RELEASE / 'runtime-inventory.json').read_text(encoding='utf-8'))
    urls = sorted({p['source'] for p in inventory['packages']})
    packages, _ = package_database()
    support = []
    for name in ['mingw-w64-ucrt-x86_64-crt', 'mingw-w64-ucrt-x86_64-headers']:
        meta = packages[name]
        url = f"https://repo.msys2.org/mingw/sources/{meta['BASE'][0]}-{meta['VERSION'][0]}.src.tar.zst"
        urls.append(url)
        support.append(dict(package=name, version=meta['VERSION'][0], source=url))
        for filename in meta['files']:
            if '/share/licenses/' in filename and (MSYS / filename).is_file():
                target = PACKAGE / 'licenses/runtime' / filename.split('/share/licenses/', 1)[1]
                target.parent.mkdir(parents=True, exist_ok=True)
                shutil.copy2(MSYS / filename, target)
    write_json(PACKAGE / 'licenses/BUILD-SUPPORT-PACKAGES.json', support)
    urls += ['https://ftpmirror.gnu.org/freefont/freefont-src-20120503.tar.gz',
             'https://ftpmirror.gnu.org/freefont/freefont-ttf-20120503.zip']
    with concurrent.futures.ThreadPoolExecutor(max_workers=4) as pool:
        futures = {pool.submit(download, url, SOURCES / url.rsplit('/', 1)[1]): url for url in urls}
        for future in concurrent.futures.as_completed(futures):
            future.result()
            print('Retrieved ' + futures[future].rsplit('/', 1)[1], flush=True)
    with zipfile.ZipFile(SOURCES / 'freefont-ttf-20120503.zip') as archive:
        name = next(n for n in archive.namelist() if n.endswith('/FreeSans.ttf'))
        assert hashlib.sha256(archive.read(name)).hexdigest() == sha(ROOT / 'Data/font.ttf'), 'Bundled font is not the upstream version'
    records = [dict(file=url.rsplit('/', 1)[1], url=url,
                    sha256=sha(SOURCES / url.rsplit('/', 1)[1])) for url in urls]
    write_json(SOURCES / 'SOURCES.json', records)
    print('Dependency sources retrieved; bundled FreeSans matches upstream exactly', flush=True)

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('action', choices=['stage', 'fetch'])
    args = parser.parse_args()
    globals()[args.action]()
