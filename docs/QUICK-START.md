# Quick Start

1. Extract the Windows ZIP and open **XRM64.exe**.
2. Select **Start ROM** to open a game or **Add game folder** to browse your library.
3. For headset play, connect your headset to the PC and start its OpenXR runtime. Go to **VR Settings → Display** and choose a **Play mode**.

XRM64 checks for updates when it opens. When an update is available, it shows
the download and restarts after installation. Choose **Later** to skip it for
this session or change the automatic update setting under **Settings → Interface**.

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

Open **XRM64.exe** normally. In Native VR and mixed reality, XRM64 sends completed stereo images to OpenXR independently of the emulation clock. If the headset runs at 90 Hz, a game can still run at its original speed even when the runtime temporarily accepts fewer frames. The number of distinct images depends on the game and your hardware.

In **VR Settings → World**, select **Follow game camera (yaw only)** to keep left and right turns while filtering camera tilt and roll. **Lock camera rotation** also removes those turns. Camera tracking varies by game and scene. Tabletop is experimental.

## Quest Touch and scene placement

In **VR Settings → Controllers**, enable **Use Quest Touch controllers for game input (global)**. Quest Touch controls Player 1 in OpenXR even if **Input Device** is set to **None**. For a game-specific mapping, enable **Use custom Quest controls for this game** in that game's VR settings.

Hold both stick clicks to enter scene editing. Press **Y** to select All, World, HUD or Background. Use the sticks to move the selection and both grips to rotate or resize it. **X** resets the selection, **A** keeps the changes, and **B** undoes the edit.

Use **Save to per-game settings** to keep the layout for that game. **Reset All** restores the World, HUD and Background defaults.

## Mixed reality

In **VR Settings → Mixed Reality**, choose **3D game world in your room** or **Floating game screen in your room**. Turn on **VR Passthrough** in Virtual Desktop and match its key color to **Passthrough key color** in XRM64. The default is magenta (255, 0, 255).

## Shader Hunter

Go to **VR Settings → Shader Hunter**. In **Find & adjust**, select an item, enable **Preview changes** and choose Hide, Flash or Color under **Preview effect**. To keep a change, choose an **Action** and click **Save for this game**. Manage saved rules in **Game profiles**.

## Troubleshooting

For a rendering report, include your app version, display mode and a screenshot. **VR Settings → Troubleshooting** lets you capture a rendering issue or enable the **F8** capture shortcut.
