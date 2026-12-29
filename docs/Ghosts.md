# Ghosts (2013) campaign handoff

**In release 0.5.2, December 29, 2026,** installer replaced the same day to add the [FOV slider](FOV.md), which is not confirmed in this game. Installer `7C1D5F87`. Patcher 1.5. Movies and the water effect were confirmed with 1.3. 1.4 only adds the quit fix. With the [quit fix](../HANDOFF.md#notes-on-the-shared-code) the player started and closed the game once on December 29, 2026 at 3:47 PM Eastern, exit code 0.

**Confirmed in game at 5120 x 1440. The player finished the full campaign on December 27, 2026 with patcher 1.1, and the movie fix works.** Some bugs remain, see [known issues](#known-issues).

**Patcher 1.3 (`EA278D48`), December 29, 2026, in the game folder. The water effect (Ghosts-3) is confirmed by the player on December 29, 2026, the rest is not seen.** The same version was first built as `FE58260F` and rebuilt with the shared code of Advanced Warfare 1.3. All its tests passed again. It should fix the main menu picture, the water boxes, the helmet and the dark box at the beach, see [Ghosts-1, 3, 4 and 5](#pictures-made-for-169-patcher-13). Installed copies show **Update patch**.

**Patcher 1.1, December 26, 2026, confirmed, not released yet:** it also adds `hid.dll`, which gives the intro and the movies between missions black sides. **Update patch** adds it to an older patch, **Restore original** removes both. The EXE edit is the same as before. The log is `COD-Ultrawide-Ghosts.log`. Restore before multiplayer, because that program would load the file too, although it does nothing there. Method, movie list and open questions are in [CUTSCENES.md](CUTSCENES.md). Source is in [games/Ghosts/movies](../games/Ghosts/movies).

The EXE patch stays the method for this game. See [EXE patch or DLL](../HANDOFF.md#exe-patch-or-dll).

[Game profile](../games/Ghosts/Ghosts-Ultrawide.cs) / [Shared behavior and release steps](../HANDOFF.md)

Place `Ghosts-Ultrawide-patcher.exe` beside `iw6sp64_ship.exe`. The game must be closed before changes. The automatic backup is `iw6sp64_ship.exe.bak`. Keep the older `iw6sp64_ship.exe.original-24723416.bak` if present. When the new backup is absent, the next change copies the verified original to the new name and preserves the old file.

The [shared one-offset implementation](../shared/SingleOffset.cs) defaults to 32:9. Keep multiplayer and player profiles untouched.

| Property | Value |
| --- | --- |
| Campaign | Steam app 209160, build 24723416, x64 |
| File size | 13,016,568 bytes |
| Original SHA-256 | `E9F62F2B780D2DCE8180F4B5FD9F0022E10C9F2596CC8066128C21169B74F110` |
| 32:9 SHA-256 | `FCA02545D2A117ECF61C7AFA475363299805A01DD0BB2F162F40E354A07E308B` |
| Candidate aspect ratio | File offset `0x6C27C0` in `.rdata`, VA `0x1406C43C0` |
| Stock to 32:9 | `39 8E E3 3F` to `39 8E 63 40` |

The signed campaign file contains one exact 16:9 single matching the [WSGF Ghosts report](https://www.wsgf.org/dr/call-duty-ghosts). That report describes a 21:9 fix. Never search and replace all matches in a newer build. Verify the layout, original hash and exact outputs independently before supporting it.

The 26 real-file checks exercise direct 32:9, all five presets, backup, rejection of unknown changes, missing and corrupt files, stale state, decoys and exact restore. The 19 menu checks also cover blocked backup paths and preservation across switch, restore and reapply. The installed file was only read.

[test-ghosts.ps1](../games/Ghosts/test-ghosts.ps1) defines `GHOSTS_TEST` as well as `GHOSTS` for 18 synthetic checks using an 8 KiB non-executable sample. Its offset and hash are unrelated to Steam. Never distribute the synthetic tool.

For future builds, compare Auto and Wide 16:9 at the same checkpoint and record the preset, resolution and HUD behavior.

## Known issues

Reported by the player on December 26 and 27, 2026, at 5120 x 1440. Screenshots are named by date and time and are in Steam's folder for app 209160. An item leaves this list only when the player has seen the fix work.

**Full playthrough finished on December 27, 2026, with patcher 1.1.** Intro and loading movies play in the right shape. The player counts this game as cutscenes fixed.

| Id | Problem | Picture |
| --- | --- | --- |
| Ghosts-1 | Main menu background may be a little stretched. The player is not sure. In the picture the mask looks too wide. | `20261227115648` |
| Ghosts-2 | **ReShade needs a bigger stack.** It warns that the EXE reserves 755,360 bytes and needs at least 1 MB, and the picture is broken, with blinding white light. The player set the stack reserve in the EXE to 2 MB with a script and played the whole campaign that way without a crash. The normal **Apply patch** button should do this, with no extra button. See the details below. | `20261227124519` |
| Ghosts-3 | A 16:9 box with a water effect in the middle of the screen: when the flood sweeps the player away, for a moment at each crouch into the water in that mission, and at the end when the glass breaks behind Rorke. The first time it also spins. | `20261227150129`, `20261227150547`, `20261227190809` |
| Ghosts-4 | Space missions: the inside of the helmet looks stretched at the sides, probably a part that was never meant to be seen. | `20261227185303`, `20261227190056`, `20261227190100` |
| Ghosts-5 | Ending on the beach: a dark box in the middle, meant as heavy vignetting, when Rorke comes up from behind. | `20261227191232` |

**Ghosts-2, solved in patcher 1.2 (`B97BC21C`), December 28, 2026, in the game folder:** the normal **Apply patch** sets the stack to 2 MB, and older installs get **Update patch**. The EXE it makes is byte for byte the one the player used for the whole campaign, with ReShade. It recognizes that EXE and both backups: a file counts as the original when only our two edits differ. `hid.dll` is unchanged. Test: `experiments/movie-fix-tests/ghosts-stack.ps1 <game folder> <work folder>`, 14 checks, and `hid.ps1`. Patcher 1.1 is in `bin/archive/ghosts-1.1`.

### Pictures made for 16:9, patcher 1.3

**Built and tested outside the game only.** `hid.dll` now also runs [shared/scene.rs](../shared/scene.rs). It changes data in memory after the game has loaded it, no game code and no file. The table of names and sizes is in [hid.rs](../games/Ghosts/movies/hid.rs).

| Id | Cause | Fix |
| --- | --- | --- |
| Ghosts-1 | The picture `background_start` is a 1280 x 720 painting, stretched over the whole screen. So the mask was exactly twice too wide. `frontend_cam_art_1` to `_4` replace it as the story goes on. | The game gets a wider copy, made on the graphics card: the painting at the right in its real shape, and to its left the mirrored first fifth of it, drawn out, which is only dark fog. No black bars and no edge. |
| Ghosts-3 | Flat pictures a few units in front of the eye, for example 10 x 6.5 half size at 11.5 units. That covers a 16:9 view only. | Width and height times 2 at 32:9. They turn with the view, so both. **The water is confirmed by the player on December 29, 2026.** |
| Ghosts-4 | The helmet model ends 1.9 to 2.3 units ahead of the eye. Behind that ring are large smeared faces that 16:9 never shows. A drawing of the real model gives the same picture as the screenshot. | The model's root moves back by 0.74 units at 32:9, nothing at 21:9. **The least certain one:** it is not known whether the game uses this number for a model in the player's hands. If not, nothing changes. |
| Ghosts-5 | The same as Ghosts-3, effect `end_tunnel_vision`. | Only the width, so the dark edge follows the screen. |

- Also widened, never reported: the glass and frost of the space helmets, and the views of the snake camera, the dog camera and the torpedo.
- **Test:** `tests/scene64.sh <hid.dll> <scene.bin> <painting> <work folder> <ratio>` runs the real file against the game's own effects and painting, 13 checks at 32:9, 21:9 and 16:9, all passed. `private-notes/tools/blob.py` makes `scene.bin` from the game's level files.
- **After the next start, read the log.** Expected: "Screen found.", "Menu painting made wider.", one line for each widened part, "Space helmet moved back by 0.74".
- If the game closes or looks wrong, use patcher 1.2 from `bin/archive/ghosts-1.2`.
- **How the numbers were found:** the level files (`.ff`) are plain, not encrypted. `private-notes/tools` reads them. Only numbers were taken from them.

**Ghosts-2, details:** the field is the 8-byte `SizeOfStackReserve` in the 64-bit optional header, at PE offset + 24 + 72. The script wrote 2,097,152 there. It copied the EXE to `iw6sp64_ship.exe.bak` first, **so that backup holds an EXE with our ratio edit, not the original**. The original is `iw6sp64_ship.exe.original-24723416.bak`. The patcher must recognize the player's current EXE and both backups.

## Reproduce the checks

Run from the project root in PowerShell 7. Supply a clean original or its verified backup. Omit `-UseRelease` to test a fresh build. The tests work on disposable copies.

```powershell
.\build.ps1 -Game Ghosts
$stock = 'C:\path\to\iw6sp64_ship.exe'
pwsh -NoProfile -File tests/test-steam.ps1 -Game Ghosts -OriginalFile $stock -UseRelease
pwsh -NoProfile -File tests/test-backup.ps1 -Game Ghosts -OriginalFile $stock -UseRelease -Preview
# Synthetic input only
pwsh -NoProfile -File games/Ghosts/test-ghosts.ps1
```

## Notes on the code

- **`vfx_scrnfx_tocam_blastdust_m` in `EFFECTS`** is not changed. It is there because every level has it, so it shows where the game keeps its list of effects. Do not remove it as unused.
- **`EXTRA`, the space helmet:** the 8 bytes at `+8` of the model record are bone counts 1 and 1, two surfaces and the scale 1.0. The pointer at `+88` leads to the root bone: four floats of rotation, three of place, one of weight. The mod writes the second place number, at `+20`, as a negative value.
- **Helmet formula in `change_extra`:** 0.849 is half the width of a 16:9 view one unit ahead of the eye. The ring of the helmet is 2.35 units ahead and 2.74 to each side. The helmet moves back until the wider view ends at the ring.
- **Mod file tag:** `COD-ULTRAWIDE-GHOSTS-MOVIES` is 28 bytes with its zero, not 20 as in the other games. The ratio follows right after it.
