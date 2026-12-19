"""Inspect and load portable DLLs without starting the emulator or a game."""
import ctypes
import json
import os
from pathlib import Path
import sys
from prepare_portable import (
    PACKAGE, RELEASE, UCRT, imports, sha, COMPATIBILITY_PROFILE_DIR,
    COMPATIBILITY_PROFILE_SOURCES,
)
from audit_publication import path_issue, secret_findings

package = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else PACKAGE
assert (package / 'portable.txt').is_file()
assert (package / 'interface-preview.txt').is_file(), 'Missing VR sidebar and library UI marker'
assert (package / 'XRM64.exe').is_file()
assert not any(package.glob('*.cmd')), 'Portable preview launches from XRM64.exe'
assert not any((package / name).exists() for name in ('RMG.exe', 'XRMG64.exe')), 'Obsolete executable name in package'
assert (package / 'plugins/iconengines/qsvgicon.dll').is_file(), 'SVG theme icon engine is required'
assert not (package / 'Config').exists(), 'Do not distribute user configuration'
assert not (package / 'Save').exists(), 'Do not distribute saves'
assert not (package / 'libvosk.dll').exists()
profile_dir = package / COMPATIBILITY_PROFILE_DIR
expected_profiles = {p.name: p for p in COMPATIBILITY_PROFILE_SOURCES}
assert {p.name for p in profile_dir.iterdir()} == set(expected_profiles), 'Unexpected portable Hunter profiles'
for name, source in expected_profiles.items():
    assert sha(profile_dir / name) == sha(source), name
files = sorted(p for p in package.rglob('*') if p.is_file())
binaries = [p for p in files if p.suffix.lower() in {'.exe', '.dll'}]
names = {p.name.lower() for p in binaries}
for path in files:
    relative = path.relative_to(package).as_posix()
    assert not path_issue(relative), relative
    assert path.suffix.lower() not in {'.a', '.dmp', '.log'}, relative
    if path.suffix.lower() not in {'.exe', '.dll'}:
        assert not list(secret_findings(path.read_bytes())), relative
    else:
        # Binary parsers contain PEM delimiters as code constants. Check exact
        # provenance instead of mistaking those constants for private keys.
        original = (UCRT / 'share/qt6' / relative if relative.startswith('plugins/')
                    else UCRT / 'bin' / path.name)
        if not original.exists():
            original = RELEASE / 'Windows-stage/Bin/Release' / relative
        assert original.is_file() and sha(path) == sha(original), relative
for binary in binaries:
    for name in imports(binary):
        assert name.lower() in names or name.lower().startswith(('api-ms-', 'ext-ms-')) or (
            Path(os.environ['SystemRoot']) / 'System32' / name).is_file(), (binary.name, name)
os.environ['PATH'] = str(Path(os.environ['SystemRoot']) / 'System32')
kernel = ctypes.WinDLL('kernel32', use_last_error=True)
kernel.LoadLibraryExW.argtypes = [ctypes.c_wchar_p, ctypes.c_void_p, ctypes.c_uint32]
kernel.LoadLibraryExW.restype = ctypes.c_void_p
kernel.GetModuleFileNameW.argtypes = [ctypes.c_void_p, ctypes.c_wchar_p, ctypes.c_uint32]
kernel.GetProcAddress.argtypes = [ctypes.c_void_p, ctypes.c_char_p]
kernel.GetProcAddress.restype = ctypes.c_void_p
handles = {}
with os.add_dll_directory(str(package)):
    for binary in binaries:
        if binary.suffix.lower() != '.dll':
            continue
        handle = kernel.LoadLibraryExW(str(binary), None, 0x1100)
        assert handle, (binary.name, ctypes.get_last_error())
        handles[binary.name.lower()] = handle
        buffer = ctypes.create_unicode_buffer(32768)
        assert kernel.GetModuleFileNameW(handle, buffer, len(buffer))
        assert Path(buffer.value).resolve().is_relative_to(package), buffer.value
    core = handles['mupen64plus.dll']
    for name in ['CoreStartup', 'CoreShutdown', 'CoreAttachPlugin', 'CoreDoCommand']:
        assert kernel.GetProcAddress(core, name.encode()), name
    renderer = handles['mupen64plus-video-gliden64.dll']
    assert kernel.GetProcAddress(renderer, b'RMGXR_NativeStereo_SetDirectEyeBridge')
report = dict(files=len(files), binaries=len(binaries), loaded_dlls=len(handles),
              imports_resolved=True, portable_marker=True, emulator_started=False,
              manifest=[dict(path=p.relative_to(package).as_posix(), bytes=p.stat().st_size,
                             sha256=sha(p)) for p in files])
(RELEASE / 'portable-verification.json').write_text(json.dumps(report, indent=2)+'\n', encoding='utf-8')
print(json.dumps({k: v for k, v in report.items() if k != 'manifest'}))
