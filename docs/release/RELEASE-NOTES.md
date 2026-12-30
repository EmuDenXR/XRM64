# XRM64 0.2.5

## Windows downloads

**[Download XRM64 0.2.5 for Windows x64](https://github.com/EmuDenXR/XRM64/releases/download/v0.2.5/XRM64-0.2.5-Windows-x64-Portable.zip)** · [Quick Start](https://github.com/EmuDenXR/XRM64/blob/v0.2.5/docs/QUICK-START.md) · [Discord](https://discord.gg/z6cstvDZxF)

**Already using the official 0.2.4 portable build?** Close XRM64. Save the [one-time upgrade tool](https://github.com/EmuDenXR/XRM64/releases/download/v0.2.5/Upgrade-XRM64-0.2.4.exe) next to your existing **XRM64.exe** and run the tool. It checks the release details and asks before downloading the ZIP. Choose **Download and install** to keep your settings, saves and game profiles and restart in 0.2.5. **Later** leaves the installation untouched.

The built-in 0.2.4 checker cannot ask before downloading, so it skips this package. Starting with 0.2.5, the confirmation is built into XRM64 for future updates.

**New installation or another version?** Extract the full portable ZIP into a new writable folder and run **XRM64.exe**. Keep your old folder as a backup. A Windows PC is required. Games and texture packs are not included.

## What's new

- **Native VR performance** — Compatible scenes can draw both eyes in one pass. Reusing draw state, matrix calculations and verified texture data reduces repeated work in busy scenes. The renderer switches to separate eye passes where needed.
- **Banjo-Kazooie and Banjo-Tooie** — Supported US versions target 60 FPS by default. Choose **Adaptive 60 FPS** for demanding areas or **Original** for original timing. Some scenes keep their original timing. These modes run without frame interpolation.
- **Banjo-Tooie** — The puzzle hand stays visible across Jiggywiggy's boards in Native VR. This update also improves sky alignment when scaling the world and reduces rendering overhead in Spiral Mountain.
- **Desktop and headset controls** — Performance settings now reflect the loaded game in both menus. Supported Donkey Kong 64 and Banjo versions can change culling live. Choose **Adaptive** to limit extra work in busy areas.
- **Shader Hunter** — Editing depth, size and offsets is more reliable while live draws refresh.

Performance depends on the scene, PC and headset. Tabletop remains experimental.
