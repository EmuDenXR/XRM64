# XRM64 0.2.0

## Smoother headset playback

Open **XRM64.exe** as usual. Asynchronous presentation is now on by default in **Native VR and mixed reality**. The emulator runs on its own clock while OpenXR receives the latest complete stereo pair. This helps prevent the game from slowing to half the headset refresh rate when the runtime falls behind.

In a Super Mario 64 test with Virtual Desktop at 90 Hz, the emulation clock averaged about 60 video interrupts per second. Games keep their original animation rates. Results vary by game, hardware and runtime.

## Camera controls

- **Follow game camera (yaw only)** keeps left and right turns while filtering pitch and roll. Find it in **VR Settings → World**.
- **Lock camera rotation** now handles more camera turns while following the player.
- **Super Mario 64** has improved framing in steep views and during dialogue. Tabletop remains experimental.

## How to update

**Already on 0.1.2?** With automatic updates enabled in **Settings → Interface**, launch XRM64 and let the update finish before starting a game. Your saves, settings and custom Shader Hunter profiles stay in place.

**New installation?** Download **XRM64-0.2.0-Windows-x64.zip**, extract the entire folder and run **XRM64.exe**. Games are not included.

[Quick Start](../QUICK-START.md)
