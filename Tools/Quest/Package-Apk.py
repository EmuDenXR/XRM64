"""Package native Quest alpha. No ROM, save, texture pack or signing key enters APK."""
from pathlib import Path
import sys, zipfile, shutil
repo=Path(__file__).resolve().parents[2]
build=Path(sys.argv[1]); tools=Path(sys.argv[2]); package=Path(sys.argv[3])
libs=[build/x for x in ('libxrmg64-quest.so','libmupen64plus-core.so','libmupen64plus-rsp-hle.so','libxrmg64-input.so','libxrmg64-audio.so')]
libs += [build/'glide/plugin/Release/libmupen64plus-video-GLideN64.so',tools/'deps/openxr-loader/jni/arm64-v8a/libopenxr_loader.so',tools/'sdk/ndk/28.2.13676358/toolchains/llvm/prebuilt/windows-x86_64/sysroot/usr/lib/aarch64-linux-android/libc++_shared.so']
with zipfile.ZipFile(package,'a',compression=zipfile.ZIP_STORED) as z:
 for p in libs:
  if not p.is_file():raise SystemExit(f'Missing native library: {p}')
  z.write(p,'lib/arm64-v8a/'+p.name)
 z.write(repo/'Source/3rdParty/mupen64plus-core/data/mupen64plus.ini','assets/mupen64plus.ini')
 z.write(repo/'Source/3rdParty/mupen64plus-video-GLideN64/ini/GLideN64.custom.ini','assets/GLideN64.custom.ini')
 for name in ('COPYING','LICENSE','LICENSE.txt'):
  if (repo/name).is_file():z.write(repo/name,'assets/licenses/XRMG64-'+name)
 # Keep all existing vendored engine license notices accessible in the APK.
 for component in ('mupen64plus-core','mupen64plus-rsp-hle','mupen64plus-video-GLideN64'):
  for p in (repo/'Source/3rdParty'/component).iterdir():
   if p.is_file() and p.name.lower().startswith(('copying','license')):z.write(p,'assets/licenses/'+component+'-'+p.name)
 names=z.namelist()
 if any(n.lower().endswith(('.z64','.n64','.v64','.eep','.sra','.fla','.mpk','.hts','.htc')) for n in names):raise SystemExit('User content in package')
print(f'Native APK payload: {len(libs)} ARM64 libraries; no ROM bundled')
