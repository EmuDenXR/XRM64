# XRM64

**Nintendo 64 emulation in VR and mixed reality.**

XRM64 is an independent fork of Rosalie’s Mupen GUI. Proudly vibe coded.

[Join the Discord](https://discord.gg/z6cstvDZxF)

https://github.com/user-attachments/assets/ee7cffdd-1030-4500-aebd-4667bdc5f89b

## Windows preview

- Play in native VR with head tracking, on a 2D theater screen or in a stereoscopic 3D window.
- Run the game and headset on independent clocks in Native VR and mixed reality. Asynchronous presentation is enabled by default.
- Choose **Follow game camera (yaw only)** under **VR Settings → World** to follow turns while keeping the horizon level.
- Use standalone side-by-side (SBS) output on the desktop without OpenXR.
- Try **Tabletop: Interactive Camera** to hold the scene steady and reframe when the view changes. **All Still Camera** keeps one fixed view.
- Move, rotate and resize the world, room-fixed HUD and backdrop together with Quest Touch. Open quick settings in the headset to adjust the camera and save layouts per game.
- Use Shader Hunter to hide or adjust individual visual elements.

Extract the Windows ZIP and open **XRM64.exe**. You can manage startup update checks in **Settings → Interface**. This build asks before downloading an update. The built-in 0.2.4 checker skips this package. Use the [one-time 0.2.4 upgrade tool](https://github.com/EmuDenXR/XRM64/releases/tag/v0.2.5) to review the download first.

Headset modes use a PC OpenXR runtime. Mixed reality uses Virtual Desktop passthrough. Tabletop mode is experimental. Compatibility varies by game and scene.

No games are included. Bring your own game files.

[Releases](https://github.com/EmuDenXR/XRM64/releases) · [Quick Start](docs/QUICK-START.md) · [Compatibility](docs/release/COMPATIBILITY.md) · [Build from source](docs/BUILD-WINDOWS.md)

## Report a problem

Include the app version, game, display mode and steps to reproduce the issue. Add a screenshot if useful.

## Credits

Built on **Rosalie's Mupen GUI, Mupen64Plus and GLideN64**. XRM64 is unaffiliated with Nintendo and Meta.

[License](LICENSE) · [Third-party credits and notices](docs/release/THIRD-PARTY.md)
