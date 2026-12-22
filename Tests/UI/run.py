"""Qt UI compatibility and per-game widget checks from MSYS2 UCRT64."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from fixture_tools import ROOT, compile_test, qt_flags, run_fixture

out = ROOT / "Tests/UI/results"
out.mkdir(exist_ok=True)
flags = qt_flags()
for test in (ROOT / "Tests/UI/test_xr_presentation.cpp",
             ROOT / "Tests/XR/test_banjo_fix_widget.cpp"):
    exe = out / (test.stem + ".exe")
    compile_test("-std=c++17", "-I" + str(ROOT / "Source"),
                 "-I" + str(ROOT / "Source/RMG"), test, *flags, "-o", exe)
    run_fixture(exe)
