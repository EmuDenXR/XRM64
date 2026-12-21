# Paper Mario US tabletop scene sweep

These local Windows diagnostics run the emulation core, HLE RSP and GLideN64 against a fixed simulated head and two 320 × 240 eyes. The worker selects **Tabletop Interactive Camera** (5). It does not open the user's save, modify the cartridge, run the updater, connect to a headset or change a game profile. Use your own unmodified big-endian US revision 0 image. Keep game data, snapshots, generated DLLs, private captures and test folders outside the repository.

## Build and run

Use the repository root and a UCRT64 environment with C++17, SDL3, OpenXR headers, Python and Pillow. The optional draw observer uses object files from a completed, matching Release build made with MSYS Makefiles. Rebuild it when changing renderer code. Only use trusted packages, builds and workers.

```bash
P=Tests/XR/paper
G=Source/3rdParty/mupen64plus-video-GLideN64/src/Graphics/OpenGLContext
mkdir -p "$LAB"
g++ -std=c++17 -O2 -I Source/3rdParty/mupen64plus-core/src/api -I "$G" "$P/worker.cpp" -o "$LAB/worker.exe" -lSDL3 -lopengl32
g++ -std=c++17 -O2 -I "$G" "$P/test_actor_scan.cpp" -o "$LAB/actors.exe"
"$LAB/actors.exe"
python -B "$P/test_report.py"
python -B "$P/probe.py" "$BUILD" "$LAB/instrumented"
python -B "$P/sweep.py" --worker "$LAB/worker.exe" --package "$PACKAGE" --rom "$ROM" --probe "$LAB/instrumented/probe.dll" --jobs 4 --out "$LAB/base"
```

- Default coverage is one selected entry per map with a separate check for Mario's house opening. Add `--remaining` in a new output directory for alternate entries, or `--every-entry` in a fresh directory for a single complete pass. There are 1,272 selected entries in 411 non-debug maps. Add `--debug-maps` only to include internal tests.
- Use `--cases kkj_13-e0 kmr_11-e0 iwa_10-e0 --ticks 670` for longer scripted shots. Use `--maps kmr_02 kmr_20 intro` to sample selected maps. `--partner` enables a Goombario test fixture. Certain scripts require a partner and automatically use this fixture. The opening assumes a fresh game.
- For matched camera comparisons, omit `--probe` in both runs. Create sibling directories with identical arguments except for the output path and `--normal` on the second run. Then run `python -B "$P/compare.py" "$LAB/interactive" "$LAB/normal"`. Differences in the sampled game state stop pairing from that point on.
- To compare two builds, run the same worker and inputs on both, using `--every-entry --ticks 238` and each build's matching probe. Run `python -B "$P/regression.py" "$LAB/before" "$LAB/after" --expect 1272`. See regression.csv and regression.json in the second folder. Any difference in the observed route or stereo cadence marks that pair incomplete. Inspect the separate counts for each build and repeat uncertain cases. The tool exits with 2 for incomplete comparisons, 1 for new concerns and 0 for a clean comparison.
- For a visual check, repeat the affected cases on both production plugins with `--ticks 670` and no probe. Run `python -B "$P/compare.py" "$LAB/film-before" "$LAB/film-after" --update` to create cinematic-comparison.html. The paired views use identical control samples up to each capture.
- For reproducible comparisons, pass `--seed-from "$LAB/before"` to the second sweep. Use a trusted local run. When a pair diverges, repeat the affected entries with the same worker and settings and this option in a fresh output directory. Append `--replay-after "$LAB/retry"` to the regression command. To replay the earlier build from the later checkpoint use `--replay-before` instead. The comparison verifies matching binaries, checkpoint and case settings and retains the original measurements in the JSON report.
- Use `python -B "$P/report.py" "$LAB/base"` to recompute an interactive report. To combine sibling directories run `python -B "$P/combine.py" "$LAB/base" "$LAB/other" "$LAB/retries"`. The parent receives report.html, results.csv, results.json and coverage.json. A corrected story fixture replaces older data for that entrance. Otherwise review has priority over stable, limited and unreached attempts. All attempts remain in their source directories.
- Exit status 0 means no flagged samples, 1 includes review or limited cases, and 2 includes missing measurements. Other failures such as Python exceptions or an incomplete run must be checked separately. A worker exit of 4 is an early transition. No frames are borrowed from the next room.

## Coverage and interpretation

The worker creates a disposable startup checkpoint by playing a new file with simulated inputs. It verifies the ROM revision, restores that checkpoint independently and sets area, map, entrance and story progress in volatile guest memory during EnterWorld. Map scripts determine the actual scene. The worker checks world mode, destination IDs and collision filename or the loaded map's entry table. It samples the sequence until the requested duration or first exit. Movement starts after control returns. The companion and story settings do not reconstruct inventory or every preceding event. A direct spawn cannot recreate every door approach, side quest, battle, party composition or cutscene. See [catalog notes](maps_notes.md).

Only fresh stereo samples contribute to scoring. Locked gameplay needs 24 samples, 20 game units of displacement, a detailed stereo pair and no legacy timeout lock for a stable verdict. The reference may move at most one game unit and rotate 0.15 degrees within one period of play. A new reference is permitted only when the renderer logs a cutaway and the trace shows an unlocked scripted interval. The first 18 controllable samples allow settling. A scripted span of at least six samples with 50 units of camera movement or 3 degrees of turn under a lock triggers review. The renderer also logs the input state at the exact moment of acquisition. A scripted acquisition triggers review even without motion. In the opening the room camera must stay free, the cut inside must happen, and both mailbox waiting positions must suppress sprite and shadow draws.

NPC positions, flags, height, game-camera projection and movement are diagnostic clues. The observer records eligible material draws, whether they were suppressed, and potential stereo frustum coverage. It neither changes visibility nor measures final pixels after depth testing. Matching by position can confuse nearby actors. An actor alert can mean either possible leakage or excessive hiding. Inspect higher floors and basements before changing the filter. A non-alert is limited to recognized materials, the sampled camera and that part of the script. The pink background is the MR key.

## Per-run evidence

- run.json contains binary fingerprints, options and selected routes. finished.json verifies completion and the private checkpoint hash.
- frames.csv records player, game target, script and input state, stereo serial freshness, lock publication, current and reference view matrices, and sampled image detail.
- actors.csv tracks NPC slot lifetimes. draws.csv holds suspicious or hidden sprite and shadow groups. worker.log includes room-lock events. Raw image readbacks are converted to local RGB PNGs.
- This is a functional test. Do not use its speed as a headset performance measurement.
