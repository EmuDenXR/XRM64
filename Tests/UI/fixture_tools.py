"""UCRT64 compiler and isolated runtime for the standalone UI and XR fixtures."""
from pathlib import Path
import os
import re
import shlex
import shutil
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parents[2]


def tool(name):
    found = shutil.which(name)
    if not found:
        raise SystemExit(f"Run from MSYS2 UCRT64 with {name} on PATH.")
    return Path(found).resolve()


def qt_tool(name):
    path = tool("g++").parents[1] / "share/qt6/bin" / (name + ".exe")
    if not path.is_file():
        raise SystemExit(f"Missing {path}. Install mingw-w64-ucrt-x86_64-qt6-base.")
    return path


def qt_flags(*modules):
    flags = subprocess.check_output(
        [tool("pkg-config"), "--cflags", "--libs", "Qt6Widgets", *modules],
        encoding="utf-8", timeout=30)
    # Some pkg-config installations return /d/... paths to native g++.
    return [re.sub(r"^(-[IL])/([A-Za-z])/", r"\1\2:/", flag)
            for flag in shlex.split(flags)]


def compile_test(*args):
    subprocess.run([tool("g++"), *args], check=True, cwd=ROOT, timeout=240)


def run_fixture(exe, *args, package=None, extra_env=None, scratch=False):
    # Only pass the Windows essentials. In particular, keep local XR switches,
    # Qt themes, saved preferences and CI credentials out of fixture processes.
    windows = Path(os.environ["SystemRoot"])
    env = {name: os.environ[name] for name in (
        "SystemRoot", "WINDIR", "COMSPEC", "NUMBER_OF_PROCESSORS",
        "PROCESSOR_ARCHITECTURE") if name in os.environ}
    with tempfile.TemporaryDirectory(prefix="xrm64-") as temp:
        for name in ("HOME", "USERPROFILE", "APPDATA", "LOCALAPPDATA", "TEMP", "TMP"):
            env[name] = temp
        if package is None:
            prefix = tool("g++").parents[1]
            dll_dirs = [prefix / "bin"]
            env["QT_PLUGIN_PATH"] = str(prefix / "share/qt6/plugins")
        else:
            # Resolve dependencies from the staged distribution, never a
            # developer's MSYS2 libraries. Do not start the emulator.
            dll_dirs = [package, package / "Plugin/GFX"]
        env["PATH"] = os.pathsep.join(map(str, [*dll_dirs, windows / "System32", windows]))
        env["QT_QPA_PLATFORM"] = "offscreen"
        env.update(extra_env or {})
        # The UI screenshots use paths relative to the checkout. The DLL
        # fixtures write only temporary synthetic data and keep no caches.
        subprocess.run([exe, *args], check=True, env=env, timeout=45,
                       cwd=temp if scratch or package is not None else ROOT)
