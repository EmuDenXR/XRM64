"""Compile and run Qt UI compatibility checks from MSYS2 UCRT64."""
from pathlib import Path
import os, shlex, shutil, subprocess
root = Path(__file__).resolve().parents[2]
compiler = shutil.which("g++")
if not compiler:
    raise SystemExit("Run in MSYS2 UCRT64 with g++ on PATH.")
out = root / "Tests/UI/results"
out.mkdir(exist_ok=True)
flags = shlex.split(subprocess.check_output(
    ["pkg-config", "--cflags", "--libs", "Qt6Widgets"], text=True))
exe = out / "test_xr_presentation.exe"
subprocess.run([compiler, "-std=c++17", "-I" + str(root / "Source/RMG"),
                str(root / "Tests/UI/test_xr_presentation.cpp"), *flags,
                "-o", str(exe)], check=True)
subprocess.run([str(exe)], check=True,
               env=dict(os.environ, QT_QPA_PLATFORM="offscreen"))
