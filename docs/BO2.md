# Black Ops II (2012) campaign handoff

**Released and confirmed in game at 5120 x 1440. The player is playing the full campaign now.** The download is build 4, since December 25, 2026.

This page holds the state. How the mod works, its log and every test build are in the [test build notes](../games/BO2/NOTES.md).

## Current state

| | |
| --- | --- |
| Released file | `games/BO2/BO2-Ultrawide-patcher.exe`, SHA-256 `46498A64...`. The window still says "test", and the file details say "Not yet checked in game." |
| Method | Adds `faultrep.dll` beside `t6sp.exe`, which stays original. It changes stored numbers only, no game code. |
| Player's PC | Build 4 installed since about 10:15 PM Eastern on December 25, 2026. ReShade is there as `dxgi.dll` and loads together with the mod. |
| Log | `COD-Ultrawide-BO2.log` in the game folder, overwritten at each start |
| Source | [games/BO2](../games/BO2) |

**Confirmed by the player on December 25, 2026:** the game works, loading a save works, the checkpoint reloads after a death without a crash, the HUD and menus look good, and "cutscenes are fixed and playing in their original aspect ratio".

**Still open:**

- The mission title at the bottom left. It "appears to be fixed" since build 3, and has not been reported on with build 4.
- Movies that play during a mission. They have a similar fix that nobody has seen working.
- The rest of the campaign, other screen sizes, and **Windowed (Fullscreen)**. In the logged session the game saw the full 5120 x 1440.

**Closed:** the crosshair shook when aiming on the river barge. The player puts it down to playing at about 120 frames per second and asked to leave it. The cause is not proven, and the mod is very unlikely to be involved.

## If something goes wrong

1. Read the log and the exit code in Steam's `logs/gameprocess_log.txt`. See [reading the log](../games/BO2/NOTES.md#reading-the-log).
2. If the game refuses to start or closes itself, stop there. Do not work around the protection.
3. To go back, click **Remove mod**, or close the game and delete `faultrep.dll`.

Older builds are in `bin/archive/BO2-DLL-build2` and `games/BO2/archive` on the player's PC.

## Steam reference

| Property | Value |
| --- | --- |
| Steam app / build | 202970 / 26246181 |
| File size | 11,127,288 bytes |
| 16:9 value | File offset `0x724C60` in `.rdata`, VA `0xB26A60` |
| Stock to 32:9 | `39 8E E3 3F` to `39 8E 63 40` |
| Original SHA-256 | `6ECB35C2EBA856A63F70F2DB110A42F0BCCAF3B87A7A5FFF6AC39628321B9858` |

The numbers right after 16:9 are 16:10 and 4:3. Leave the binary profiles, `t6mp.exe` and `t6zm.exe` alone.

## Retired EXE patcher

Do not use or offer it. An older patcher with the same file name, SHA-256 `CAEEA585...`, edited the value above in `t6sp.exe`. It was never tested in the game and left the release page on December 25, 2026. Steam is likely to refuse its edited EXE, because the file has the same protected layout as [World at War](WaW.md#launch-failure).

- **People who used it:** **Install mod** in the current patcher puts the original EXE back first. The backup is `t6sp.exe.bak`, or `t6sp.exe.original-26246181.bak` from older versions. An EXE edited to 32:9 has SHA-256 `5FF916B773EA91255ADD2D21B0F9BCB2A69A8219DD7D6C2B8B331FD96818D291`.
- **Its source** is the [game profile](../experiments/BO2-EXE-patcher/BO2-Ultrawide.cs) with [SingleOffset.cs](../shared/SingleOffset.cs). `build.ps1 -Game BO2` still builds it, not the released mod.
- **Its tests**, on copies, in PowerShell 7. Do not add `-UseRelease`, because the released file is the mod.

```powershell
.\build.ps1 -Game BO2
$stock = 'C:\path\to\t6sp.exe'
pwsh -NoProfile -File tests/test-steam.ps1 -Game BO2 -OriginalFile $stock
pwsh -NoProfile -File tests/test-backup.ps1 -Game BO2 -OriginalFile $stock -Preview
```

## Notes on the code

- **`work`:** write the ratio first and log afterwards. The renderer reads it soon after unpacking. `timeBeginPeriod(1)` is needed, or `Sleep(1)` can take 16 ms.
- **How `look` knows things:** the start screen by its fog, -1440, -360, 1440, 360. The credits as the last part of the HUD, next to its black background. A movie with color or alpha 0 is hidden, because Strike Force shows its own screen.
- **Keep searching for mission movies:** the scripts set the size of some a second time, and the ending keeps one loading screen open for minutes and plays one movie after another in it.
- **`ReportCoreHang`** has undocumented arguments, so the stub hands the stack over untouched. Do not turn it into a normal function.
- **`build.ps1`** embeds `mod/faultrep.dll`, so run `mod/build.ps1` first after a change. It also replaces exact texts from `shared/Menu.cs` and stops if one of them has changed there.
