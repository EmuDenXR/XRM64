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

## XR checks before distribution

Run `python -B Tests/XR/suite.py --ci` to check a Windows source checkout.
GitHub Actions runs a second job for the OpenGL tests using Mesa llvmpipe.
See [Continuous integration](../Tests/XR/README.md#continuous-integration)
to reproduce those software-rendered checks.
The [XR regression suite](../Tests/XR/README.md) also runs automatically from
`Tools/Release/finish_preview.py` before the Windows and dependency ZIPs are
created. That full run requires a fresh portable stage, Qt and a working
OpenGL driver. Keep the stage separate from playable installations.
