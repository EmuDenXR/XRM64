# XR regression suite

Run from the repository root in Windows MSYS2 UCRT64 with the
[Windows build dependencies](../../docs/BUILD-WINDOWS.md), including Pillow.
The suite uses generated inputs, numerical capture data and temporary test
directories. It does not launch games, start a headset session or publish files.

## Before a release

`Tools/Release/finish_preview.py` checks the source snapshot and portable
files, then runs the full suite against the staged Windows folder. It must
receive a fresh passing release report for the current version before writing
the Windows ZIP, dependency ZIP or checksums. A previous pass, a CI-only run,
a missing test, a build failure or a timeout cannot satisfy the check.

To rehearse the full check independently, use a fresh portable stage and a
Windows desktop session with a working OpenGL driver. Keep saves, caches,
captures, texture packs and personal configuration outside the staging area.

```sh
version=$(tr -d '\r\n' < VERSION)
python -B Tests/XR/suite.py --package "Build/Release/Package-staging/XRM64-$version-Windows-x64"
```

The full run includes the CPU checks, extended rotation angles, GPU tests,
offscreen Qt interactions, the staged input and graphics plugins, and an
updater rehearsal using a disposable installation. The updater checks locked
files, custom profiles, settings, saves, save states and texture preservation.

## Continuous integration

Source review runs two parallel Windows jobs on pull requests, pushes to
`main` and `codex/**`, version tags and manual runs.

The first job checks CPU policies, synthetic camera transitions, capture
analysis, offscreen Qt, the packaging guard and the publication audit.

```sh
python -B Tests/XR/suite.py --ci --jobs 3
```

The second job installs `mingw-w64-ucrt-x86_64-mesa` in its UCRT64 environment
and runs every `*_gpu` fixture, including the extended rotation angles.

```sh
python -B Tests/XR/run.py --mesa-ci "$(cygpath -m "$MINGW_PREFIX/bin/opengl32.dll")" --keep-going --jobs 3
```

The first graphics case verifies llvmpipe and a desktop OpenGL 4.5 or newer
compatibility context. The runner records the renderer and version in the
job log and fails on missing, duplicate or failed cases. Mesa runs the
shaders and pixel checks on the CPU. Physical GPU drivers, performance and
headset behavior still need local testing. The full release check remains
mandatory when finalizing the Windows package.
Publishing an archive outside the packaging tools bypasses the local gate.

## Find a failure

Read `Tests/XR/results/release/summary.json` or `Tests/XR/results/ci/summary.json`.
Each step lists its log. The matching `fixtures.json` records C++ results,
build errors and individual test output. A failed run exits nonzero.
Use one suite per checkout. To isolate a failure, run a smaller selection.

```sh
python -B Tests/XR/run.py --only yoshi_item_depth,screen_object_history
python -B Tests/XR/run.py --gpu --rotation-regression --only hud_interleave_gpu,raster_menu_gpu
python -B Tests/XR/test_camera_sweeps.py
```

| Reported issue | Primary checks |
| --- | --- |
| Yoshi fruit, eggs, scene depth and HUD separation after a transition or zoom | `yoshi_item_depth`, `screen_object_*`, `shared_raster`, `native_depth_domain_gpu`, `hud_interleave_gpu` |
| Tabletop drift, yaw, scene cuts, doors and controls after rotating the world | `scene_camera_lock`, `fixed_world_input`, `test_camera_sweeps.py`, `run_quest_input_dll.py` |
| Paper Mario dialogue, menus, hammer flicker, actor visibility and sky alignment | `mixed_reality`, `scene_camera_lock`, `resident_raster`, `paper_*_gpu`, `paper/test_actor_scan.cpp` |
| Quest menus, linked resize, parallax, Field and Battle layouts | `quest_resize`, `quest_world_grab`, `quest_resize_panel_gpu`, `run_vr_settings.py` |
| Normal Camera, profile isolation, live settings and shortcuts | `live_mode`, `run_vr_settings.py`, `run_inspector_dialog.py`, `run_live_shortcut.py`, `Tests/UI/run.py` |
| Resizing, screen edges, stereo window, Flat and Desktop SBS | `desktop_destination`, `stereo_window_gpu`, `cold_flat_vr_gpu`, `standalone_sbs_gpu`, `raster_menu_gpu` |
| Independent emulator and display timing | `async_cadence`, `frame_exchange`, `frame_cadence`, `frame_wait`, `native_pair_gpu` |
| Texture packs, game changes, input and updates | `run_hires_availability.py`, `run_quest_input_dll.py`, `run_portable_update.py` |

Yoshi replays the measured drawing bounds and depth of 16 frames with three
HUD histories. The previous HUD contamination is simulated. The camera sweeps
exercise production code with synthetic poses keyed by 1,272 Paper Mario
entry IDs and 30 Super Mario 64 stage IDs. Timing checks use logical ticks.
They cannot certify game completion, actual headset FPS or visual comfort.
Use the [Paper Mario](paper/README.md) and [SM64](sm64/README.md) tools for
separate local gameplay sweeps with your own game data.

## Preserve a fix

Reduce a failure to the smallest numerical or synthetic case that fails on
the old code and passes on the fix. Include a nearby case that must remain
unchanged. Keep ROMs, player files and raw captures out of source control.
Register each top-level `test_*.cpp` in `run.py` or give it an explicit
specialized runner in `suite.py`. Use the `_gpu` suffix for graphics tests.
Register standalone Python checks in the appropriate suite group. Re-run the
full check before packaging.
