# SM64 camera lock sweep

This opt-in Windows test runs all 30 playable stage entries with the local US retail game, including the 15 courses, castle areas, secret levels and boss arenas. Supply your own unmodified big-endian US image. The runner checks the image size and MD5 before boot. Neither a ROM nor a save file belongs in this folder.

## Run

Use an MSYS2 UCRT64 shell from the repository root with Python, GCC, SDL3 and OpenXR headers installed. Set ROM to the local .z64 file and PACKAGE to a trusted XRM64 portable directory with the direct-eye ABI supported by this checkout. The test loads code from that package.

```bash
mkdir -p Build/SM64
g++ -std=c++17 -O2 -I Source/3rdParty/mupen64plus-core/src/api \
  -I Source/3rdParty/mupen64plus-video-GLideN64/src/Graphics/OpenGLContext \
  Tests/XR/sm64/worker.cpp -o Build/SM64/worker.exe -lSDL3 -lopengl32
python -B Tests/XR/sm64/test_report.py
python -B Tests/XR/sm64/sweep.py --rom "$ROM" --package "$PACKAGE" \
  --worker Build/SM64/worker.exe --jobs 2
```

The default `--lock full` checks Lock Camera Position and Rotation. Use `--lock rotation` for Lock Camera Rotation or `--lock yaw` for Follow game camera (yaw only). Use a separate output folder for each run. The report labels the selected mode and `run.json` records it.

Use `--stages 9 24` for Bob-omb Battlefield and Whomp's Fortress only. To specify a new output folder, pass `--out PATH`. Otherwise each run gets a timestamped directory beside the worker. Rebuild the worker after changing its source, the eye bridge, or the supported renderer ABI.

Open `report.html` in the run directory. Filters and metrics work offline. The same directory contains `results.csv`, `results.json` and `run.json` with flags and binary hashes. For each decimal stage ID compare `locked/ID/frames.csv` and `normal/ID/frames.csv`. Recompute the report offline with `python -B Tests/XR/sm64/report.py PATH`.

A successful full check exits 0. A detected lock or image discrepancy exits 1. An incomplete measurement exits 2. Invalid input, a crash or a timeout must be investigated before calling a stage stable.

## What runs

* Each worker loads the portable core, HLE RSP and GLideN64. It uses private config, shader cache and save directories and an emulated controller. It does not open the user's saves, write the game image, launch a headset session or start the updater.
* Two independent boots use identical stick, jump and C-button sequences. The eye bridge supplies native camera projection and MR mode 1. The selected lock (rotation 1, full 2 or yaw 4) is compared with normal camera (0). A stationary virtual head drives 320 × 240 OpenGL targets with 64 mm IPD.
* The US debug selector is enabled in volatile RDRAM after signature checks. The stage ID is set in the debug menu before pressing Start. The runner waits for a matching level, live Mario object, active area and player action. It advances Bowser dialogue before sampling. The level map follows the bundled US cheats and [SM64 level definitions](https://github.com/n64decomp/sm64/blob/master/levels/level_defines.h). See also the [stage selector](https://github.com/n64decomp/sm64/blob/master/src/menu/title_screen.c).
* One entry path per stage is sampled. The first 80 video interrupts allow spawning. The next 260 include sideways movement in both directions, forward movement, jumps and camera turns. Only fresh stereo gameplay in area 1 counts. Warmup, repeated video interrupts, other areas and nonzero play modes are excluded.
* Each comparison matches level, act, area, Mario action and position, game camera focus, position and roll, course and input. The worker computes a 64-bit fingerprint over each eye's RGB data. It keeps numeric measurements only. Matching both eyes during motion with no published camera lock is evidence of normal-camera output.
* A stable result requires at least 60 samples, 50 game units of Mario displacement, camera translation of 10 units and view direction change of 1 degree. At least 90 percent of samples must pair with nonblank controls. Both runs must show changing images and distinct eyes in at least half of the pairs. Both eyes must differ from normal in at least 90 percent of valid pairs.
* The renderer's current rigid pose must agree with the independent game camera within 2 game units and 0.1 degrees of forward direction. Full and rotation locks must publish the same reference throughout. A gap in published input may precede the visible loss by a frame.
* In yaw mode the second matrix is the corrected view used for steering. The camera must turn horizontally by at least one degree. The test allows 0.1 degrees each for heading error, pitch variation and absolute roll. Lakitu's focus must stay within two game units of its original view-space position. An approximate Mario torso point 80 units above his position must stay inside both virtual eye fields of view whenever it did so in the original view. This check cannot detect occlusion.

The sweep tests entry routes from the debug menu. It does not visit every act, star, interior, warp, checkpoint or camera transition. It measures the camera basis and rendered differences, not absolute motion of every object, tracking latency, physical controllers or the headset compositor. These runs are diagnostics and are unsuitable for FPS benchmarks.

## Raw rows

Each row contains VI, sample tick, stage ID, act, area, Mario action, play mode, three Mario position components, stereo serial, pair count, and the renderer lock flag. These are followed by the current and reference 4×4 matrices in column-major order, game camera focus and position, roll, course, button word, then the RGB fingerprint and color edge count for each eye. This format matches the 58-field parser in report.py.
