# Black Ops (2010) campaign handoff

**In release 0.5.2, December 29, 2026,** installer replaced the same day to add the [FOV slider](FOV.md), which is not confirmed in this game. Installer `A1AF3B77`. Mod 1.4, installer 2.4. The "Press Any Key" screen is confirmed. A couple of movies have very bright white sides.

**Mod 1.3, confirmed by the player on December 29, 2026 (1.2 from release 0.5.1 did not work):** the "Press Any Key" screen in 16:9 with black sides. See [movie builds](CUTSCENES.md#movie-builds-of-december-26-2026-afternoon).

**Confirmed working in game on Steam build 87954. The patcher installs a mod file and leaves `BlackOps.exe` original.**

[Game profile](../games/BO1/BO1-Ultrawide.cs) / [Mod file source](../games/BO1/ratio) / [Prompt analysis](BO1-popups.md) / [Shared behavior and release steps](../HANDOFF.md)

Place `BO1-Ultrawide-patcher.exe` beside `BlackOps.exe`. The game must be closed before changes. **Install mod** adds `XINPUT1_3.dll` and **Remove mod** deletes it. No backup is made, because no existing file changes.

**Switching from the older patcher:** the patcher released before this one edited one number in `BlackOps.exe`. The new patcher recognizes that edit. **Install mod** puts the original EXE back and checks its full hash before adding the mod. It does not need the `.bak` file and leaves it in place. The older patcher is in Git history at `fe193b0`.

## In-game results (December 24 and 25, 2026)

| Build | Result |
| --- | --- |
| Older EXE patch, ratio only | The player reported that it works, then that the compass and the cutscene skip prompt were slightly cut off and some pop-up text sat a bit right of center |
| EXE edit with a HUD margin, never released | The HUD looked better, but the game closed itself when the player died. Steam logged exit code `0x8000DEAD`, which belongs to the game's copy protection |
| Mod file, current | The player died in the same place and the game kept running. The run lasted 3.5 minutes and Steam logged exit code 0. During the full playthrough, on December 25, the player reported that the whole HUD works well so far. They then finished the campaign with no mod problems |

- **First run:** the mod log shows that the ratio was set and the HUD edges were moved in by 36 pixels at 5120 x 1440, and moved again after each reset by the game. The settings file had `r_mode "5120x1440"`, `r_aspectRatio "auto"` and `r_fullscreen "0"`.
- **Same mod file:** the DLL inside the released patcher is exactly the one tested, SHA-256 `31E16A32BCA28E7229E566C5B0F3374A45004C647A6E40C1DD1A59586810CCE8` before the ratio is written. Its log and version details still say "test build". Only the patcher's wording changed after the test.
- **Pop-up text:** the player reported on December 25 that the text that sat off-center before is fixed with this mod.
- **Longer play:** Steam logged a session of 4 hours 34 minutes on the night of December 24, which ended with exit code 0.
- **Full campaign finished:** the player reported on December 25 that they finished the whole game. Steam logged three long sessions from the evening of December 24, 4 hours 34 minutes, 4 hours 6 minutes and 2 hours 8 minutes. All ended with exit code 0. The mod log from the last one shows the 32:9 ratio and the HUD margin in use until the game closed.
- **No mod problems:** asked whether anything else looked wrong, the player named only the black characters below. The white cutscene bars they reported earlier stay noted under [Cutscenes](#cutscenes).
- **Not a mod problem:** characters turned black in the "Victor Charlie" tunnels. This matches an old bug in the game that Steam players reported in 2013, without this mod. Turning off the ReShade effects did not change it. The player does not want it worked on.
- **Not checked:** exclusive fullscreen, a connected controller and the Steam overlay.

## Known issues

Reported by the player on December 26 and 27, 2026, at 5120 x 1440. Screenshots are named by date and time and are in Steam's folder for app 42700. An item leaves this list only when the player has seen the fix work.

| Id | Problem | State |
| --- | --- | --- |
| BO1-1 | "Press Any Key" screen stretched, also with mod 1.2. Picture `20261226144823`. | **Fixed with mod 1.3, confirmed by the player on December 29, 2026.** See below. |
| BO1-2 | A couple of movies have very bright white sides. | Open. Black Ops II has the same, see [BO2-3](BO2.md#known-issues). |

**BO1-1, mod 1.3 in patcher 2.3 (`AB1254E3`), December 28, 2026:** confirmed by the player on December 29, 2026. The check now runs on the mod's own thread every 50 ms, writes every item of the menu to the log, and after 6 seconds searches memory if the menu is not in the usual list. Test: `experiments/movie-fix-tests/lock.sh <work folder>`, with the menu data of both game files and with a menu that is not in the list. All pass, and all 51 installer checks. Mod 1.2 and patcher 2.2 are in `bin/archive/bo1-mod-1.2`. **If the screen is still stretched,** read the "Start screen" lines in `COD-Ultrawide-BO1.log`.

## "Press Any Key" screen

- **What it is:** the menu `main_lockout` in `frontend.ff`, with a newer copy in `patch.ff` that has the same layout. Four items: logo, legal line, fog, "Press Any Key". The menu's own picture fills the whole screen.
- **Mod 1.1, December 26, 2026: did not work.** The player still saw the stretched picture, and the log has no "Start screen" line. **Cause, from the code:** the fog has a motion formula, and the function at `0x8469A0` writes its new x position into the item every frame. The mod only accepted the starting position, -107, so it never recognized the menu.
- **Mod 1.2, patcher 2.2.0.0 (SHA-256 `64E81376`), built the same afternoon, not yet seen in the game:** compares the unmoved copy of each position (at `+0x1C`), removes the motion formula, and writes to the log why it did not act. Passed outside the game with the menu data of both `frontend.ff` and `patch.ff` and the fog already moved. The older 1.1 source and patcher are in `bin/archive/bo1-mod-1.1/`.
- **Mod 1.2 did not work either.** The player had clicked **Update mod**, and the log of that start shows version 1.2 loaded, but no "Start screen" line of any kind. **Cause, from the log and the code at `0x434C30`:** the check ran only when the game calls `XInputGetState`. Without a controller the game counts down between two calls, so the first call comes before the renderer runs, and the next one much later. That is why the logs only ever say "watch" and never "frame". The menu itself was never looked at, so it is still open whether its data in the game is as in the files.
- **If it still fails:** read the "Start screen" lines in `COD-Ultrawide-BO1.log` first.

## How the mod works

| Part | Detail |
| --- | --- |
| File | `XINPUT1_3.dll`, 32-bit. The game imports ordinals 2, 3 and 4 from it. It is not a Windows KnownDLL, so the game folder is searched first. Other tools that use this name, such as x360ce, cannot be installed at the same time. |
| Controllers | All 11 XInput functions are passed to the copy in Windows, loaded by full path on first use. |
| Ratio | The float at VA `0xB613CC` (16:9) is replaced while the DLL loads, before the game's first instruction. The page is made read-only again. |
| HUD | The 16 edge floats of the placement record at `0xC78DA0` are moved in by 2.5% of the screen height, 36 pixels at 1440. |
| Log | `COD-Ultrawide-BO1.log` in the game folder, overwritten at each start. `The game closed.` can be missing after a normal exit, so use Steam's exit code instead. |

The compass, ammo, menus, off-screen waypoint arrows and script text such as "Hold SPACE to skip" use this record. Full-screen drawing uses the record at `0xC78E18`, which is never changed. Version text, console, FPS text and sign-in lines use other records and stay at the screen edge.

**Trigger:** the game calls `XInputGetState` once a frame on its main thread while its window is in front, but only while a controller answers. Without one it asks again after a long countdown. A second check runs every 8 ms for loading screens and other times. After a level load one frame can show the old position.

**Guard:** nothing is written unless the renderer is running, `0xC78E18` fits the current screen size and every field that is not an edge is identical in both records. The game swaps other records in for a moment while drawing, and this check skips them. Edges are corrected whatever they hold, so a write that crosses a resolution change is put right on the next call. If nothing has been moved 10 seconds after the renderer starts, the log lists both records.

**Other programs:** the DLL checks the EXE's base address, time stamp and image size. In anything else, including multiplayer, it only passes calls on.

## Cutscenes

Cutscene fixes are [needed for 1.0](POLISH-PASS.md) since December 26, 2026. The method found so far is in the [cutscene notes](CUTSCENES.md). The player reported this on December 25, 2026, during the full playthrough with the mod at 32:9:

- **Already right:** some cutscenes play at their native shape without stretching.
- **White bars:** in a couple of those so far, not all, the empty areas beside the picture are extremely bright white instead of black. The player called them blinding.
- **Not known yet:** which missions or movies show the white bars, and what draws them. The player does not remember which missions they were. Whether they also appear without the mod has not been checked.

A fix should make those bars black and leave the cutscenes that already look right alone.

## Limits

- **No code edits.** The mod changes stored numbers only. If the game closes itself with `0x8000DEAD`, stop and do not work around the copy protection.
- **Other players' copies (likely, unconfirmed):** the EXE is a Steam CEG build, and CEG can produce a different EXE for each Steam account. If it does here, the full-file hash check would reject those copies as an unknown version. All testing so far used one player's copy. If someone reports that error, compare their EXE before changing the check.
- **Off-center prompts:** the player reported on December 25, 2026 that the pop-up text they saw off-center before is fixed with the mod. The [earlier file analysis](BO1-popups.md) also lists a few Hue City prompts that may sit far to the left. Whether those look wrong in the game has not been reported.
- **No borderless mode:** the EXE has no `r_noborder` setting, its windowed style (`0x10C80000`) includes a title bar, and it has no DPI manifest. The player decided on December 24, 2026 not to add borderless. Do not start it unless they ask again.

## File details

| Property | Value |
| --- | --- |
| Steam | App 42700, build 87954, 32-bit game, 8,101,944 bytes |
| Signed original SHA-256 | `5F7E83FA34090B0162C70EF8689452EAEE7F2225E83DF62703E9202EE3209549` |
| Older 32:9 patch SHA-256 | `1A3654C75A959D1E30881348CD68952ADEFCAE6DE258DEB1A96DD4B7E3169437` |
| Renderer float | File offset `0x7603CC`, VA `0xB613CC`, stock `39 8E E3 3F`, 32:9 `39 8E 63 40` |

The `r_aspectRatio` selector has four entries. Auto selects the 16:9 branch for ultrawide modes when the derived height for a width of 16 is below 10. Wide 16:9 selects that branch directly. Both reach the same load at file offset `0x2B5D95`. Standard and Wide 16:10 load separate values. Verify all references again before accepting another build. Never scan and replace all matches.

## Reproduce the checks

Supply a clean original or its verified backup. The tests work on copies and show no window. Both run in Windows PowerShell 5.1 or PowerShell 7.

```powershell
.\build.ps1 -Game BO1
$stock = 'C:\path\to\BlackOps.exe'
powershell -NoProfile -File tests/test-bo1.ps1 -OriginalFile $stock -UseRelease
powershell -NoProfile -File games/BO1/test/test-mod.ps1 -Stock $stock
```

- [test-bo1.ps1](../tests/test-bo1.ps1) runs 51 checks of the patcher: all five presets, switching from older patches, removal, unknown EXEs, foreign or damaged mod files, locked files and every screen.
- [test-mod.ps1](../games/BO1/test/test-mod.ps1) runs the DLL in a stand-in program with the game's memory layout and its real HUD function. No game startup, Steam or graphics code runs. It needs MSYS2 `mingw64` GCC and Python. All 39 checks passed.
- [ratio/build.ps1](../games/BO1/ratio/build.ps1) rebuilds the DLL with the same compiler. Repeat builds are identical. A changed DLL needs a new test in the game.

## Notes on the code

- **Never release the HUD patch in `tests/test-bo1.ps1`.** `Set-OldPatch -Hud` rebuilds the old edit of `BlackOps.exe` that made the game close itself. It exists only to test that the installer can undo it.
- **HUD record at `0xC78DA0`, 30 floats:** 6 to 13 are the edges in HUD units and 20 to 27 the edges in pixels, each as left, top, right, bottom, twice. The game never fills 18 and 19.
- **`0x481F70`** is the game's own function that fills the record, at startup, on level load and after a display change. It reads the renderer flag `0x2B10C98`, width and height `0x2EE7514` and `0x2EE7518`, the ratio `0x2EE752C` and the pixel shape `0x2EE7530`. `test/standin.c` calls it.
- **Precision:** Direct3D 9 sets floating point to 24 bits. Test any change to the HUD arithmetic in that mode too, as `standin.c` does.
- **`ratio/forward.h`:** every wrapper needs the function's real argument list. With a wrong one the stack breaks when Windows has no copy of the DLL.
- **Placement record (`HUD`, `FULL`), more fields:** 4 and 5 are HUD units per pixel, 16 and 17 the picture size in pixels. The game puts the edges exactly on the screen border and lays the compass out 10 units past the right one, which is why it was cut off without the margin.
- **`XInputGetState`** is called once a frame only while a controller answers. Without one the game counts down a long time between two calls. Nothing may depend on this call alone, which is why `watch` runs every 8 ms.
- **`MENUS`, `0xC84B8C`:** the loaded menus, 850 places of 400 bytes. A menu's list of items is at `+0x188`. The `Window` layout is what the game's window painter at `0x840CE0` reads. `home` is the place from the menu file, which nothing moves. `rect` is rewritten every frame when the item has a `motion` formula.
- **`fix_start_menu`** runs on our own thread while the game draws, so the order of its writes matters:
  - Every single write must leave something that can be drawn. The list is shifted from the back, so that no item is missing in between, and `menu->picture` is cleared last.
  - The formula is swapped for an empty one (`no_motion`) and not set to 0, because the game reads that address again after it has checked it.
  - The game can move the item once more during the change, so `rect[0]` is checked again on later passes.
- **`xinput1_3.def`:** the numbers must match the Windows file, because the game imports by number. Number 1 there is Windows' own `DllMain`, so `Unused1` fills that place.
- **`EditedAt` and `EditedStock` in `BO1-Ultrawide.cs`** are file offsets and original code bytes in `ScrPlace_SetupViewport` (`0x4B8880`), changed by the retired HUD test. They are only used to put such a file back. Never write anything else there.
