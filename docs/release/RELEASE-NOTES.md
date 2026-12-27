# XRM64 0.2.4

## Smoother VR and a steadier DK64 camera

- **Conker's Bad Fur Day** groups compatible triangles into fewer draw calls, reducing CPU work in busy scenes.
- **Direct stereo** can now catch up after short rendering stalls at normal speed. This applies across games, including DK64. The emulator keeps the original frame sequence.
- **Donkey Kong 64** fixes a recurring camera jump in the opening sequence with a fresh installation. The bundled graphics profile now reads depth back to the game only when aiming or taking a Banana Fairy photo, including underwater.

## Banjo-Kazooie and Banjo-Tooie

Supported versions now have a **Disable culling** control under **Edit game VR profile → VR → Culling & Fixes**. Try **Adaptive** first. It keeps more objects and scenery in view and limits the extra drawing in busy areas. **Enabled** uses a fixed extended range and can cost more performance. **Disabled** keeps the original behavior.

Restart the game after changing the setting. Some objects still depend on room loading, scripted events or the game's drawing limits.

## Install or update

**Updating from 0.2.3?** Enable automatic updates in **Settings → Interface** and restart XRM64. Let the update finish before launching a game.

**New installation?** Extract the entire **XRM64-0.2.4-Windows-x64.zip** archive into a writable folder and run **XRM64.exe**. A Windows PC is required. Games and texture packs are not included.

[Quick Start](https://github.com/EmuDenXR/XRM64/blob/v0.2.4/docs/QUICK-START.md) · [Discord](https://discord.gg/z6cstvDZxF)
