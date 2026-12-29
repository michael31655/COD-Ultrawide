# Black Ops (2010) campaign handoff

**Released in 0.5.1, not yet seen in the game:** the "Press Any Key" screen in 16:9 with black sides. See [movie builds](CUTSCENES.md#movie-builds-of-december-26-2026-afternoon).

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

## How the mod works

| Part | Detail |
| --- | --- |
| File | `XINPUT1_3.dll`, 32-bit. The game imports ordinals 2, 3 and 4 from it. It is not a Windows KnownDLL, so the game folder is searched first. Other tools that use this name, such as x360ce, cannot be installed at the same time. |
| Controllers | All 11 XInput functions are passed to the copy in Windows, loaded by full path on first use. |
| Ratio | The float at VA `0xB613CC` (16:9) is replaced while the DLL loads, before the game's first instruction. The page is made read-only again. |
| HUD | The 16 edge floats of the placement record at `0xC78DA0` are moved in by 2.5% of the screen height, 36 pixels at 1440. |
| Log | `COD-Ultrawide-BO1.log` in the game folder, overwritten at each start. `The game closed.` can be missing after a normal exit, so use Steam's exit code instead. |

The compass, ammo, menus, off-screen waypoint arrows and script text such as "Hold SPACE to skip" use this record. Full-screen drawing uses the record at `0xC78E18`, which is never changed. Version text, console, FPS text and sign-in lines use other records and stay at the screen edge.

**Trigger:** the game calls `XInputGetState` once a frame on its main thread while its window is in front, with or without a controller. A second check runs every 8 ms for loading screens and other times. After a level load one frame can show the old position.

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
- **`xinput1_3.def`:** the numbers must match the Windows file, because the game imports by number. Number 1 there is Windows' own `DllMain`, so `Unused1` fills that place.
