# Quick Start

1. Extract the Windows ZIP and open **XRM64.exe**.
2. Select **Start ROM** to open a game or **Add game folder** to browse your library.
3. For headset play, connect your headset to the PC and start its OpenXR runtime. Go to **VR Settings → Display** and choose a **Play mode**.

**Upgrading the official 0.2.4 portable installation** — Close XRM64 and
place [Upgrade-XRM64-0.2.4.exe](https://github.com/EmuDenXR/XRM64/releases/download/v0.2.5/Upgrade-XRM64-0.2.4.exe)
beside the old XRM64.exe. Run the upgrade tool once. The old built-in
checker skips this release because it cannot ask before downloading.
Keep a backup of your folder before upgrading.

Starting with 0.2.5, XRM64 can check for updates when it opens. If an update is available, review
the version and download size. Choose **Download and install** to download
the update and restart XRM64. **Later**, Esc and closing the prompt leave the
update undownloaded. You can check again from **Help → Check For Updates**.
Manage startup checks under **Settings → Interface**.

| Play mode | What you see |
| --- | --- |
| **Flat (no headset)** | Normal desktop view |
| **Theater screen (2D)** | A flat screen inside the headset |
| **Native VR (OpenXR)** | Head-tracked 3D. Enable **Play inside a 3D window** for a stereoscopic screen. |
| **Standalone SBS (no OpenXR)** | Side-by-side desktop output. In Virtual Desktop, select **Half-SBS**. |

In **Native VR**, use **VR Settings → Display → VR resolution scale** to adjust
the number of pixels rendered per eye. **100%** uses the OpenXR runtime's
recommended resolution. Restart the game after changing the scale. To keep the
scale for one game, use **Save to per-game settings**.

During play, press **Tab** to switch between VR and Flat. To fetch box art, use **Download covers** in the library.

### Headset timing and camera movement

Supported US versions of **Banjo-Kazooie** and **Banjo-Tooie** default to a
**60 FPS target**. If audio crackles or the game stutters in demanding scenes,
try **Adaptive 60 FPS**. Choose **Original** for the game's original timing.
Change the target under **VR Settings → Culling & Fixes → Frame rate** on
Windows or **Performance → Game FPS fix** in the headset.
Some scenes keep their original timing even with the 60 FPS target selected.

Open **XRM64.exe** normally. In Native VR and mixed reality, XRM64 sends completed stereo images to OpenXR independently of the emulation clock. If the headset runs at 90 Hz, a game can still run at its original speed even when the runtime temporarily accepts fewer frames. The number of distinct images depends on the game and your hardware.

In **VR Settings → World**, select **Follow game camera (yaw only)** to keep left and right turns while filtering camera tilt and roll. **Lock camera rotation** also removes those turns. Camera tracking varies by game and scene. Both experimental Tabletop modes are available globally and in each game profile. Choosing one turns off the OpenXR 3D window.

- **Interactive Camera** waits for a steady 3D view, then holds the scene in place. It can reframe after a camera cut or when the action moves out of view. Paper Mario (US) also uses the game's room events. In some games only the viewing direction can be stabilized. A slow doorway pan can be missed, or a sudden turn can look like a cut.
- **All Still Camera** keeps the original angle and position even through menus. Select **Normal Camera** and return to Tabletop to pick a new view.

Start in a playable 3D scene. If the game supplies no reliable camera, its own view continues. Use **Room fixed** for the HUD and background to keep them in place when you move your head.

## Quest Touch and scene placement

In **VR Settings → Controllers**, enable **Use Quest Touch controllers for game input (global)**. Quest Touch controls Player 1 in OpenXR even if **Input Device** is set to **None**. For a game-specific mapping, enable **Use custom Quest controls for this game** in that game's VR settings.

Hold both stick clicks to enter scene editing. **ALL LINKED** starts enabled. Use one grip to move the scene or both grips to rotate and resize it around the midpoint between your hands. The world, room-fixed HUD and backdrop stay together. Head-locked panels still follow your head.

Release both grips and tap the **left trigger** on All to switch between linked and separate resizing for this session. Press **Y** to select World, HUD, Background or All. Use the sticks to move the selection. **X** resets the selection, **A** keeps the changes, and **B** undoes the edit.

Use **Save to per-game settings** to keep the layout for that game. **Reset All** restores the World, HUD and Background defaults.

### Quick VR settings on Quest

In Native VR, hold both stick clicks until the scene editor appears, release them, then squeeze the **right trigger**. Use **X / Y** for the previous or next tab. Move the **left stick** up or down to select a row and left or right to change it. Center the stick between changes.

| Tab | Controls |
| --- | --- |
| Mixed Reality | Choose Native VR, 3D world in room or Floating screen. **Game sky** controls the scenery separately in Native VR and 3D MR. Floating screen shows the complete source image. |
| Display | Toggle the OpenXR 3D window and adjust stereo depth. |
| World | Change the camera, scale and position. Choosing a camera leaves the 3D window. Choose Interactive or All Still for Tabletop. |
| HUD | Set the anchor, size, offsets and distance. |
| Background | Set scrolling parallax speed, extra copies per side, anchor and placement. For a misplaced sky, set **Game sky** to **Shown** and use **Reset placement**. This leaves the world and HUD in place. |

Press **A** on a setting to keep the changes for this session. **B** undoes changes since opening the menu or last saving. Gameplay controls resume after you release the buttons.

To keep changes across launches, move **up once from the first row of any tab** and press **A**. Wait for the saved message. Use **A** or **B** to close, or **A** to retry if saving failed.

- **Save Game Settings** (**Save Field Settings** in Paper Mario US) enables the current game's independent VR profile. It saves the menu settings and World, HUD and Background layout.
- **Save Battle Settings** appears automatically during a Paper Mario (US) battle. It saves that fight layout and the menu settings for subsequent battles without changing Field settings. Older battle layouts still work. They inherit the Field menu settings until you save Battle settings separately.
- The game keeps running. When the scene changes, the menu switches to the new scene and discards any unconfirmed menu preview. The Virtual Desktop passthrough key color stays global.

## Mixed reality

In **VR Settings → Mixed Reality**, choose **3D game world in your room** or **Floating game screen in your room**. Turn on **VR Passthrough** in Virtual Desktop and match its key color to **Passthrough key color** in XRM64. The default is magenta (255, 0, 255).

## Shader Hunter

Go to **VR Settings → Shader Hunter**. In **Find & adjust**, select an item, enable **Preview changes** and choose Hide, Flash or Color under **Preview effect**. To keep a change, choose an **Action** and click **Save for this game**. Manage saved rules in **Game profiles**.

## Troubleshooting

For a rendering report, include your app version, display mode and a screenshot. **VR Settings → Troubleshooting** lets you capture a rendering issue or enable the **F8** capture shortcut.
