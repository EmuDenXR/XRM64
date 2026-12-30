# Build the Windows preview

Build on Windows x64 using MSYS2 UCRT64. OpenXR modes need a PC VR runtime.

## Dependencies

Update MSYS2 and install these packages from its **UCRT64** terminal.

```sh
pacman -S --needed git make mingw-w64-ucrt-x86_64-toolchain \
  mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-pkgconf \
  mingw-w64-ucrt-x86_64-python mingw-w64-ucrt-x86_64-python-pillow \
  mingw-w64-ucrt-x86_64-nasm \
  mingw-w64-ucrt-x86_64-qt6-base mingw-w64-ucrt-x86_64-qt6-svg \
  mingw-w64-ucrt-x86_64-qt6-websockets mingw-w64-ucrt-x86_64-sdl3 \
  mingw-w64-ucrt-x86_64-openxr-sdk mingw-w64-ucrt-x86_64-libusb \
  mingw-w64-ucrt-x86_64-hidapi mingw-w64-ucrt-x86_64-speexdsp \
  mingw-w64-ucrt-x86_64-libsamplerate mingw-w64-ucrt-x86_64-minizip \
  mingw-w64-ucrt-x86_64-freetype mingw-w64-ucrt-x86_64-libpng \
  mingw-w64-ucrt-x86_64-zlib mingw-w64-ucrt-x86_64-vulkan-headers \
  mingw-w64-ucrt-x86_64-vulkan-loader
```

The source tree includes the third-party component sources and their notices.
There are no Git submodules to initialize. The Windows preview omits the
optional Vosk voice module and its model.

## Build

From the source root in UCRT64, run:

```sh
bash Tools/Release/build-preview.sh
```

The script stages the binaries in `Build/Release/Windows-stage/Bin/Release`.
Set `XRM64_RELEASE_BUILD_DIR` to a short, unused path if Windows reports path
length errors. Set `RMGXR_JOBS=4` to limit build parallelism.

The Windows ZIP adds the Qt runtime, portable configuration marker and license
notices. The dependency source archive contains the corresponding dependency
sources and package build recipes.

## Frame pacing and triangle batching

Direct stereo sessions recover up to 50 ms after a short rendering stall
at normal speed. Long stalls still reset the schedule. No frames are skipped.
Set `RMG_XR_FRAME_PACING=0` before launching to compare the original limiter.
The Conker microcode also batches compatible smooth, depth-writing TRI4
commands by default. Set `RMG_XR_CONKER_TRI4=0` to compare draw counts with
the same save state. Other microcodes keep their own command decoding.
All games share a single native visibility decision per triangle.

## Native stereo rendering

On Windows, native direct-eye rendering reuses the eye targets within a
graphics task and caches exact lens and eye matrix products. The renderer
checks both eye poses, lens, offsets and arithmetic controls on a cache hit.
It still observes the game camera on each draw. Source reads, target changes
and task boundaries flush any pending framebuffer restore.

In Native VR a compatible indexed mesh can draw both eyes in one instanced
call. Each eye keeps its own projection, colour and depth. The path requires
non-threaded OpenGL, direct state access (OpenGL 4.5 or ARB_direct_state_access)
and ARB_shader_viewport_layer_array. The two extra colour and depth layers
use about 118 MiB at 2688 x 2880 per eye. A full colour copy to both host
eyes can cost more than the draw calls saved in a light scene. The renderer
waits for two consecutive frames with 24 eligible batches (48 at 2 million
pixels per eye, 96 at 6 million) or one frame with twice that count.
A mixed frame with 64 or more stereo draw pairs retains the 24-batch
threshold regardless of resolution. This accounts for sustained draws
that cannot themselves be instanced. The eligible count is still required.
After 12 consecutive frames below one third of the threshold it stops the
copies, keeping the allocation for reuse. Changes take effect on a new
host frame, so the depth buffer never switches halfway through a frame.
Tooie US retains immediate activation. A host frame that starts in two-pass
mode stays there. Mixed reality, the stereo window, active inspection and
unsupported hardware use ordinary passes. Special draws retain their
per-eye ordering and can share the same depth buffers as instanced draws.

Renderer flags are sampled once per frame. Direct eye and HUD handles
expire at task boundaries. With draw reuse enabled, each rendering thread
can retain up to 64 TMEM spans of 128 to 4096 bytes. Reusing a texture CRC
requires the same seed, length and every byte of the tile. Both halves of
RGBA32 textures are checked separately. Palette, mip level and texture
parameters still participate in the final key.

For local comparisons, set these before starting XRM64.

- RMG_XR_SINGLE_PASS=0 keeps both eye passes.
- RMG_XR_STATE_CACHE=0 disables the native binding and HUD target caches.
- RMG_XR_DRAW_REUSE=0 disables target reuse, TMEM reuse and instanced draws.
- RMG_XR_MATRIX_REUSE=0 bypasses projection and world-pair product reuse.

The old RMG_XR_TOOIE_LAYERED and RMG_XR_TOOIE_STATE_CACHE controls affect
only Tooie US. RMG_XR_SINGLE_PASS takes precedence. Look for
'Native stereo instanced eye drawing active' to confirm an actual draw.
Compare identical inputs, both eyes and their depth after scene changes.

## Banjo-Tooie visibility

At fixed 60 FPS in Spiral Mountain, Enabled still uses wide camera
planes. A short burst at the house retains the extra 11/8 range.
After ten consecutive over-budget graphics tasks, or when excessive
load trips the existing safety guard, further admitted tasks use the
game's own draw distance for the rest of that visit. This keeps the
terrain, traversal and near-model fixes available without repeatedly
requesting the same oversized list. Distant objects can disappear sooner.
The original hard stop and cooldown still apply. A new state load resets
the distance choice. Check for `fixed-dense` in
`RMG_XR_BANJO_VISIBILITY_LOG` while the Basic Movements list is open.

## Development builds with experimental frame interpolation

For a separate development build, pass `-DXRM64_DEV_INTERPOLATION=ON` to
CMake and build the GUI and RMG-Core together. The desktop and headset
controls are available for the supported US revisions of Banjo-Kazooie and
Banjo-Tooie. Use async Native VR to test them. Motion may look unstable.
The release script explicitly switches this option off, even in a reused
build directory. Public builds ignore any saved interpolation rate and
preserve it for the next development session.

## Banjo-Tooie dialogue at fixed 60 FPS

For the US 1.0 game, select fixed 60 FPS and enable the Tooie scenes fix.
In offline play, choose Basic Movements in
Spiral Mountain. The detailed overlay should show `Dialogue` while the
game requests two VIs per update. Each VI runs a new world draw. The
message manager and text widgets keep the original two-VI clock. The
game continues to schedule audio at its original rate.

Test both automatic page changes and pressing A. The game can return
to a one-VI wait in the middle of a line, at which point the dialogue
override switches off. Unknown code signatures retain native timing.
The override is removed from saved RAM. Adaptive mode, the opening
movie rooms and recorded input retain their existing timing paths.
Run `Tests/XR/run.py --only bt_dialogue,bt_demo,bt_scenes` to check the
clock, live toggles, widget relocation and save-state cleanup.

## Shader preparation and colour-copy timing

The native stereo probe rebuilds validated combiner keys from the game's
`.keys` file using the current shader source. It skips saved program
binaries. Shader storage must be enabled. Set `RMG_XR_NATIVE_SHADER_WARMUP=0`
for a comparison run with the same keys. Debug messages report the total
startup preparation time and each cache miss with its key, frame and CPU
construction time. Use `RMG_XR_SHADER_LOG` to append individual miss lines
to a separate file. A full warm-up can mean no miss file is created.

For an aggregate trace, set `RMG_XR_PERF_LOG` to a writable file. Each
60-frame report averages costs per frame. A missing bucket means no
recorded calls. The `color_copy` time for automatic RDRAM colour copies
includes the persistent-buffer `color_read` and `color_wait` times, so
do not sum them. These are CPU intervals and can include driver waits.
Shader construction time excludes deferred work on first GPU use.

## Separate Banjo-Tooie readback experiment

Set `RMG_XR_TOOIE_BUFFERED_COLOR=1` in the launching process to test
Spiral Mountain in the US game with Native VR, 60 FPS
and Disable Culling set to Enabled. Keep the default synchronous colour
copy setting. Close the emulator and launch it without the variable to
return to the normal path.

The experiment runs on non-threaded OpenGL with persistent buffer storage.
Only full player-scene colour copies from the two verified surfaces qualify.
The CPU may see the previous use of the same surface, two swaps earlier.
The headset still gets the current render. Check screen effects and pause
transitions when comparing builds. This option is off by default and does
not change saved settings.

## XR checks before distribution

Run `python -B Tests/XR/suite.py --ci` to check a Windows source checkout.
GitHub Actions runs a second job for the OpenGL tests using Mesa llvmpipe.
See [Continuous integration](../Tests/XR/README.md#continuous-integration)
to reproduce those software-rendered checks.
The [XR regression suite](../Tests/XR/README.md) also runs automatically from
`Tools/Release/finish_preview.py` before the Windows and dependency ZIPs are
created. That full run requires a fresh portable stage, Qt and a working
OpenGL driver. Keep the stage separate from playable installations.

## Windows update packages

Publish only the `XRM64-<version>-Windows-x64-Portable.zip` asset for Windows.
Its inner directory stays `XRM64-<version>-Windows-x64`. Publishing the older
ZIP name would trigger downloads on clients that lack the consent prompt.

To rebuild the optional 0.2.4 migration tool in UCRT64, set OLD to an
extracted official 0.2.4 portable directory and run from the source root.

    g++ -std=c++20 -Os -s -mwindows -ISource Tools/Release/upgrade_024.cpp Source/RMG/UserInterface/PortableUpdate.cpp "$OLD/libRMG-Core.dll" $(pkg-config --cflags --libs Qt6Widgets Qt6Network) -o Upgrade-XRM64-0.2.4.exe

The tool uses the existing installation's Qt and core libraries. It checks
the version and executable, reads official v0.2.5 metadata, then uses the
same confirmation, SHA-256 verification and installation code as 0.2.5.
