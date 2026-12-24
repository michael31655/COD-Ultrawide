# Black Ops (2010) campaign handoff

**Confirmed working in game on Steam build 87954. The game runs with the edited EXE.**

A DLL build that leaves `BlackOps.exe` original and moves the HUD in from the screen edges is waiting for the player's test. See [experiments/BO1-DLL-test](../experiments/BO1-DLL-test/README.md) and the [test plan](../HANDOFF.md#resume-here-december-24-2026). The rest of this page describes the published EXE patcher.

[Game profile](../games/BO1/BO1-Ultrawide.cs) / [Shared behavior and release steps](../HANDOFF.md)

Place `BO1-Ultrawide-patcher.exe` beside `BlackOps.exe`. The game must be closed before changes. The automatic backup is `BlackOps.exe.bak`. Keep the older `BlackOps.exe.original-87954.bak` if present. When the new backup is absent, the next change copies the verified original to the new name and preserves the old file.

Use the [shared one-offset implementation](../shared/SingleOffset.cs). The current build still says Experimental in its title and menu. Remove that at the next rebuild, along with the title check in [test-backup.ps1](../tests/test-backup.ps1).

## In-game result (December 24, 2026)

The player reported that the patch works. They later reported three HUD faults: the compass and the cutscene skip prompt are slightly cut off at the screen edge, and some pop-up text sits a bit right of center. They gave no separate notes on aiming, menus or cutscenes.

| Item | State |
| --- | --- |
| Patcher tested | SHA-256 `FA25B45B9A12B029E7C79E52EC08DF8DE62DCB51EDC695E8B5E14C447C50BC26`, the same file as the v1.0.0 download |
| Game EXE after that test | Matched the 32:9 SHA-256 below, with the verified original in `BlackOps.exe.bak`. The HUD test build was applied later. See the [maintainer handoff](../HANDOFF.md#resume-here-december-24-2026) for the current state. |
| Saved settings | `r_mode "5120x1440"`, `r_aspectRatio "auto"`, `r_fullscreen "1"` in `players/config.cfg` |

- **Steam protection:** there is no `.bind` wrapper and the code is readable on disk. The EXE is a Steam CEG build: its debug path contains `CoDSteam_CEG_bin` and Steam's app manifest lists it under `checkguid`. The ratio edit did not stop the game from working.
- **HUD edit retired:** a separate test build moved the HUD by changing program code. The HUD looked better, but the game closed itself with exit code `0x8000DEAD` when the player died. A later read-only check found the likely cause: loading a save runs a check that covers the code this build changed. The regular patch passes that check. Do not publish the HUD build or repeat a code edit.
- **Other players' copies (likely, unconfirmed):** CEG can produce a different EXE for each Steam account. If it does here, the full-file hash check would reject those copies as an unknown version. All testing so far used one player's copy. If someone reports that error, compare their EXE before changing the check.
- **No borderless mode:** the confirmed test used fullscreen. The EXE has no `r_noborder` setting, its windowed style (`0x10C80000`) includes a title bar, and it has no DPI manifest, so Windows display scaling would also limit the window size. The player decided on December 24, 2026 not to add borderless. Do not start it unless they ask again.

## File details

| Property | Value |
| --- | --- |
| Steam | App 42700, build 87954, 32-bit game, 8,101,944 bytes |
| Signed original SHA-256 | `5F7E83FA34090B0162C70EF8689452EAEE7F2225E83DF62703E9202EE3209549` |
| 32:9 SHA-256 | `1A3654C75A959D1E30881348CD68952ADEFCAE6DE258DEB1A96DD4B7E3169437` |
| Renderer float | File offset `0x7603CC`, VA `0xB613CC`, stock `39 8E E3 3F`, 32:9 `39 8E 63 40` |
| Backup | `BlackOps.exe.bak` |

The `r_aspectRatio` selector has four entries. Auto selects the 16:9 branch for ultrawide modes when the derived height for a width of 16 is below 10. Wide 16:9 selects that branch directly. Both reach the same load at file offset `0x2B5D95`. Standard and Wide 16:10 load separate values. Verify all references again before accepting another build. Never scan and replace all matches.

The file must match the full stock hash after normalizing a recognized preset in memory. The backup must match the stock hash as stored. The tool reads `players/config.cfg` for a supported `r_mode` if available. No config was present when the player first applied the patch, so the initial selection was 32:9.

[test-single.ps1](../tests/test-single.ps1) with `-BO1` runs the shared suite with an independent Black Ops profile. The 27 checks include all five exact outputs, backup preservation, restoration, an MP decoy and rejection of modified or incompatible files. A separate menu test on a copy applied 3440 x 1440, switched to 5120 x 1440 and restored the signed original byte for byte.

Still to record when the player mentions them: aiming, menus, cutscenes and a full campaign playthrough. The aspect patch does not add missing resolutions. Restore the backup if the game will not start.

## Reproduce the checks

Run from the project root in PowerShell 7. Supply a clean original or its verified backup. Omit `-UseRelease` to test a fresh build. The tests work on disposable copies.

```powershell
.\build.ps1 -Game BO1
$stock = 'C:\path\to\BlackOps.exe'
pwsh -NoProfile -File tests/test-single.ps1 -BO1 -OriginalFile $stock -UseRelease
pwsh -NoProfile -File tests/test-backup.ps1 -Game BO1 -OriginalFile $stock -UseRelease -Preview
```
