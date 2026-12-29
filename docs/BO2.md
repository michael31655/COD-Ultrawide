# Black Ops II (2012) campaign handoff

**In release 0.5.2, December 29, 2026:** `55076082`. Installer 1.2, mod build 6. Build 5 was seen by the player, start screen confirmed. Build 6 only adds the quit fix. With the [quit fix](../HANDOFF.md#notes-on-the-shared-code) the player started and closed the game once on December 29, 2026 at 3:44 PM Eastern, exit code 0.

**Released and confirmed in game at 5120 x 1440. The player finished the full campaign on December 27, 2026.** Some bugs remain, see [known issues](#known-issues). **Patcher 1.1 (build 5) with fixes for all four known issues is in the game folder. The player confirmed the black sides on the start screen (BO2-1) on December 29, 2026. The other three have not been seen.**

This page holds the state. How the mod works, its log and every test build are in the [test build notes](../games/BO2/NOTES.md).

## Current state

| | |
| --- | --- |
| Released file | `games/BO2/BO2-Ultrawide-patcher.exe` 1.2, SHA-256 `55076082...`, mod file build 6 `142C073C...`. Also in the player's game folder. |
| Method | Adds `faultrep.dll` beside `t6sp.exe`, which stays original. It changes stored numbers only, no game code. Build 5 also paints both sides black beside a 16:9 picture, just before a frame is shown. |
| Player's PC | Build 4 still installed until they click Update mod, installed since about 10:15 PM Eastern on December 25, 2026. ReShade is there as `dxgi.dll` and loads together with the mod. |
| Log | `COD-Ultrawide-BO2.log` in the game folder, overwritten at each start |
| Source | [games/BO2](../games/BO2) |

**Confirmed by the player on December 25, 2026:** the game works, loading a save works, the checkpoint reloads after a death without a crash, the HUD and menus look good, and "cutscenes are fixed and playing in their original aspect ratio".

**Still open:**

- The mission title at the bottom left. It "appears to be fixed" since build 3, and has not been reported on with build 4.
- Movies that play during a mission. They have a similar fix that nobody has seen working.
- Other screen sizes, and **Windowed (Fullscreen)**. In the logged session the game saw the full 5120 x 1440.

**Closed:** the crosshair shook when aiming on the river barge. The player puts it down to playing at about 120 frames per second and asked to leave it. The cause is not proven, and the mod is very unlikely to be involved.

## Known issues

Reported by the player on December 26 and 27, 2026, at 5120 x 1440. Screenshots are named by date and time and are in Steam's folder for app 202970. An item leaves this list only when the player has seen the fix work.

**Full playthrough finished on December 27, 2026, with build 4.** The player called it excellent. What is left is polish, nothing stops progress.

**Build 5 addresses all four, tested outside the game only.**

| Id | Problem | Picture | Cause and fix in build 5 |
| --- | --- | --- | --- |
| BO2-1 | "Press start" screen: the picture is 16:9, and the loaded level shows at both sides. Needs black sides. | `20261226173831` | The `LockOutMenu` script uses fixed 1280 x 720 pictures. While it is open, both sides are painted black. **Confirmed by the player on December 29, 2026.** |
| BO2-2 | A HUD layer in 16:9: a slightly tinted box in the middle 2560 pixels. Only in the modern-day missions, not in the ones set in the past. It should reach the edges without looking stretched. | `20261226174129` | The visor script gives its top and bottom picture a fixed width of 1320, while the left and right ones already sit at the screen edges. Top and bottom now reach the edges too. The thin curves get flatter and longer. |
| BO2-3 | White sides instead of black beside a movie, right before the mission Karma. A second movie began with white sides, and they turned black part way through. | `20261226212013`, `20261227091755`, `20261227091759` | The white is the game's own fade at the end of a mission, behind the movie. Both sides are painted black as long as a movie is open. The line that says how to skip moves next to the picture, inside the 16:9 part. |
| BO2-4 | Ending: the scenes at the grave are 16:9, but the credit cards in between are stretched. The final credits are stretched too. | `20261227113320` | The game draws the credits and their picture into one element over the whole screen. That element gets the middle 16:9 part. **The least certain fix:** the code that draws it cannot be read, so it may not follow the element. The log names it, "Credits found". |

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
- **Its source** is the [game profile](../games/BO2/BO2-Ultrawide.cs) with [SingleOffset.cs](../shared/SingleOffset.cs). `build.ps1 -Game BO2` still builds it, not the released mod.
- **Its tests**, on copies, in PowerShell 7. Do not add `-UseRelease`, because the released file is the mod.

```powershell
.\build.ps1 -Game BO2
$stock = 'C:\path\to\t6sp.exe'
pwsh -NoProfile -File tests/test-steam.ps1 -Game BO2 -OriginalFile $stock
pwsh -NoProfile -File tests/test-backup.ps1 -Game BO2 -OriginalFile $stock -Preview
```

## Notes on the code

- **`screen.h`, black sides:** the game keeps the address of its Direct3D 11 swap chain in its own data. `take_screen` gives that one object a private copy of its function table with only `Present` (entry 8) changed. Never change the shared table: ReShade and the Steam overlay use it too.
  - `table` starts one entry before the first function, because that entry belongs to the table. `SLOTS` is 64, since the newest swap chain has 41 functions.
  - The functions can lie in Windows' `dxgi.dll` or in ReShade's. `is_screen` accepts both.
  - The game makes a new swap chain when some video settings change, so `watch_screen` checks once a second.
- **`work`:** write the ratio first and log afterwards. The renderer reads it soon after unpacking. `timeBeginPeriod(1)` is needed, or `Sleep(1)` can take 16 ms.
- **More parts of an element, in numbers of 4 bytes:** 0 material (its first number points to the name), 18 to 21 color and alpha, 56 kind of drawing (`DRAW_IMAGE` is a picture), 58 and 59 the saved states. A moving or fading element is rebuilt from the saved states, so change those too.
- **How `look` knows things:** the start screen by its fog, -1440, -360, 1440, 360. The credits as the last part of the HUD, next to its black background. A movie with color or alpha 0 is hidden, because Strike Force shows its own screen.
- **Keep searching for mission movies:** the scripts set the size of some a second time, and the ending keeps one loading screen open for minutes and plays one movie after another in it.
- **`ReportCoreHang`** has undocumented arguments, so the stub hands the stack over untouched. Do not turn it into a normal function.
- **`build.ps1`** embeds `mod/faultrep.dll`, so run `mod/build.ps1` first after a change.
