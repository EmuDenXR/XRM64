# XRM64 0.2.2

## Yoshi’s Story

Fruit, eggs and other items now keep their scene depth more reliably after camera transitions and zoom changes. The fix keeps gameplay objects separate from the HUD.

## Depth rendering

XRM64 now checks how the OpenGL driver reads 24-bit depth when the graphics context opens. This keeps objects close to a surface from appearing on the wrong side of it on affected drivers.

## XR regression checks

Windows packages now go through automated checks for stereo depth, camera transitions, HUD placement, Quest controls and portable updates. The graphics suite includes 288 depth comparisons.

## Donkey Kong 64

- Stabilizes recurring in-game camera resets in Normal and Yaw-only VR modes for recognized retail cartridges; tested on the USA version. Set `XRM64_DK64_CAMERA_LOOP_FIX=0` to disable the correction when diagnosing a camera issue.
- Adds an opt-in **Expand loaded map visibility (experimental)** game fix for the exact USA retail ROM. It expands already-loaded terrain during Adventure gameplay only; it does not force new map chunks to load, modify the ROM, or change cutscene and actor visibility. Some water, foliage and props can still cull. Restart the game after changing the option.

## Install or update

**Updating from 0.2.1?** Once 0.2.2 is published, enable automatic updates in **Settings → Interface** and restart XRM64. Let the update finish before launching a game.

**New installation?** Extract the entire **XRM64-0.2.2-Windows-x64.zip** archive into a writable folder and run **XRM64.exe**. Games and texture packs are not included.

[Quick Start](../QUICK-START.md) · [Discord](https://discord.gg/z6cstvDZxF)
