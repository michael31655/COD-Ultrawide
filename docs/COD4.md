# Call of Duty 4 Modern Warfare (2007) campaign handoff

**In release 0.5.2, December 29, 2026:** patcher 1.4 (`A6142497`) with the FOV slider. The player confirmed that missions load, that the menu smoke covers the screen (COD4-3) and that FOV works. F12 in a mission (COD4-2) is still open. The installer was rebuilt after that for its window, `ddraw.dll` stayed the same.

**Patcher 1.4, December 29, 2026.** New in 1.4: the menu smoke covers the whole screen, see [the menu smoke](#the-menu-smoke). Confirmed by the player on December 29, 2026. **The crash fix of 1.3 is confirmed by the player on December 29, 2026.** It sets the "large address aware" mark in the header of `iw3sp.exe` (byte `0x10E`, from `03` to `23`), so that the game may use 4 GB instead of 2 GB. **Update patch** brings any older patch to it, **Restore original** gives the original file back. The movie fix of 1.1 is confirmed and unchanged. Never release 1.2.

**Released in 0.5.1, confirmed by the player on December 26, 2026:** movies in 16:9 with black sides, through a new `ddraw.dll`. See [movie builds](CUTSCENES.md#movie-builds-of-december-26-2026-afternoon).

**Confirmed working in game. The player did not specify the resolution or exact build.**

**Still open:** a full playthrough, which the player plans to do at some point. They do not recall any HUD issues and will check again then. The game was reinstalled on December 26, 2026, with the original `iw3sp.exe`. The current patcher is in its folder and had not been applied when this was written. The logged run with the current patch was about 2 minutes and closed normally. The EXE patch stays the method for this game. See [EXE patch or DLL](../HANDOFF.md#exe-patch-or-dll).

[Game profile](../games/COD4/COD4-Ultrawide.cs) / [Shared behavior and release steps](../HANDOFF.md)

Place `COD4-Ultrawide-patcher.exe` beside `iw3sp.exe`. The game must be closed before changes. The automatic backup is `iw3sp.exe.bak`. Keep the older `iw3sp.exe.ultrawide.bak` if present. When the new backup is absent, the next change copies the verified original to the new name and preserves the old file.

## Known issues

Reported by the player on December 26 and 27, 2026, at 5120 x 1440. Screenshots are named by date and time and are in Steam's folder for app 7940. An item leaves this list only when the player has seen the fix work.

| Id | Problem | State |
| --- | --- | --- |
| COD4-1 | **Crash when a mission loads**, with patcher 1.2: `Create2DTexture( sas_ct_bodies_sp_col, 2048, 1024, 0, 827611204 ) failed: 8007000e = Ran out of memory`. No screenshot. Log `COD-Ultrawide-COD4.log` of December 26, 5:00 PM: last line is `killhouse_load`. | Patcher 1.3. The player started it on December 29, 2026, 12:56 AM. The log says "The game may use 4095 MB", loads `killhouse` and goes on, 2,059 MB stay free, and Windows recorded no crash. **Confirmed by the player that afternoon: "cod 4 works now".** |
| COD4-2 | F12 inside a mission stops the game with a memory error (seen with patcher 1.1). | The log shows that the fix in 1.2 never applied: "Work memory not recognized (first use at 0). Unchanged." **Still open in 1.3,** which only writes down what a fix needs. |
| COD4-3 | **Main menu:** a black element moves to the left across the menu items, reported by the player on December 29, 2026. Its right edge stands at pixel 343, 282 and 186 of 5120 in Steam screenshots `20261229005727_1`, `005728_1` and `005730_1`. A faint upright seam moves to the right at the same time. | Built into 1.4, not seen in the game. See [the menu smoke](#the-menu-smoke). |

**Findings on COD4-1, December 28, 2026.** From the logs of Windows, Steam and the mod. The cause is very likely, not proven:

- The game may use only 2 GB of address space in total. `iw3sp.exe` lacks the "large address aware" mark that `iw4sp.exe`, `iw5sp.exe`, `BlackOps.exe` and `t6sp.exe` have. `CoDWaW.exe` lacks it too. Textures at 5120 x 1440 with 4x antialiasing share that space.
- Mod 1.2 made it worse: it kept 64 MB reserved instead of 10 MB, although its F12 change did not apply.
- It is not only 1.2. At 3:21 PM on December 26, with patcher 1.1, the game ended with `c0000005` at offset `0x18E9A4`, seconds after its autosave. With 1.2, a mission loaded at 4:57 PM and the next start failed at 5:00 PM.
- **1.3 does this:** the 64 MB are out, the mark is set, and the free address space is in the log.
- **Checked outside the game:** a stand-in program could reserve 59 blocks of 32 MB without the mark and 123 with it. The patcher passes every update and restore path on copies (`ptest.ps1`, `test-backup.ps1`).
- **Not known:** whether Steam's wrapper in the EXE accepts the changed header. It accepts the changed ratio. If the game does not start, click **Restore original** and go back to the 1.1 patcher in `bin/archive/before-f12-2026-12-26`. Do not work around the wrapper.
- **After the next start, read the log:** "The game may use 4095 MB" means that the mark works. "Free" lines show each new low. "Address noted" and "size noted" lines are what a real F12 fix needs (COD4-2). They change nothing.

### The menu smoke

Two smoke layers drift behind the menu, `animbg_fogscroll` to the left and `animbg_fogscrollthin` to the right. The menus stand unprotected in `zone/english/ui.ff`. Each layer is 1708 units wide and slides by 854, half its width, because the picture holds the same smoke twice. That always covers 854 units, a 16:9 screen. 32:9 needs 1706.7, so an end of each layer comes into view. A drawing made from these numbers and the game's pictures matches the player's screenshot, with the black edge and the seam.

**The fix (`games/COD4/movies/smoke.h`)** changes only numbers in the loaded menus: both layers are 3416 x 960 units, slide by 1708 and take twice as long, so they drift at the old speed. There are 14 such layers, two in each of seven menus. The smoke looks twice as large and softer. Adding more layers of the old size would keep it finer, but means new objects in the game's lists. The layers are found by their numbers in the game's memory, and the mod looks again when a menu was loaded anew. Log line: "Menu smoke: 14 layers now cover the screen".

`tests/test-smoke.py` builds the layers from the installed game, runs the real code on them and checks every quarter second of 400 seconds: no gap, no jump, old speed, 140 numbers changed and nothing else.

**Left as it is:** the middle 16:9 painting has a faint hard edge on both sides, because the painting itself is 16:9.

## Steam reference

| Property | Value |
| --- | --- |
| Steam app / build | 7940 / 2737681 |
| File size | 3,035,136 bytes |
| File offset in `.rdata` | `0x2C7E14` |
| Stock to 32:9 | `39 8E E3 3F` to `39 8E 63 40` |
| Original SHA-256 | `7AEC4E2E3FA9ED188809D09FC08149C9024F6208E2F296149FFD0FC90757A2ED` |
| 32:9 SHA-256 | `5A640E6FA29CAE513941937ABA3BFEA00DD5E872C20335FAF112AD69D6232F2D` |

[Scanner.cs](../shared/Scanner.cs) checks the hash of the original or saved backup for either game's tested size, then requires the scanner to agree on the offset. It requires a 32-bit x86 PE, game and aspect-setting markers and one aligned 16:9 float in initialized non-executable data with 4:3 and 16:10 within 512 bytes. COD4 additionally rejects dense ratio tables. For other sizes require the single-player executable name marker. Reject a match at the Steam offset or with the last raw section ending at the Steam file size, since a length change could otherwise skip hash validation. The regression suites cover appended data, missing single-player markers and older patches. For an ambiguous older patch with a matching backup, allow restoration only. Disable further patching after restoration. Other scanner matches show an unverified-version warning. A scanner match alone cannot authenticate a build.

Keep the synthetic checks for ambiguous files, appended bytes and modified files. The original Steam file passed earlier tests. The latest release checks used simulated files for this game because the Steam original was unavailable. Rerun the two real-file commands below when the original is available.

## Reproduce the checks

Run from the project root in PowerShell 7. Supply a clean original or its verified backup. Omit `-UseRelease` to test a fresh build. The tests work on disposable copies.

```powershell
.\build.ps1 -Game COD4
$stock = 'C:\path\to\iw3sp.exe'
pwsh -NoProfile -File tests/test-steam.ps1 -Game COD4 -OriginalFile $stock -UseRelease
pwsh -NoProfile -File tests/test-backup.ps1 -Game COD4 -OriginalFile $stock -UseRelease -Preview
# Synthetic input only
pwsh -NoProfile -File tests/test-scanner.ps1 -COD4 -Menu -UseRelease
```

## Notes on the code

- **`first` and `last` in `movies/ddraw.c`** are encrypted code bytes as stored in the EXE, at `0x401000` and `0x65C000`. Both must have changed before anything is written, because Steam's startup makes its own checks first.
- **`SLOT_...`** are places in the game's import table: `SLOT_ALLOC` is `VirtualAlloc`, the others are functions of the Bink movie library. `VARS` is the part of `.data` that is not stored in the EXE.
- **`RATIO`** is only read here. The patcher sets it in the EXE, unlike in World at War, where the mod file does it.
- **`CodUltrawide` in `ddraw.c`** holds no ratio. The patcher only uses it to recognize its own file.
- **`movies/forward.h`:** each stub jumps to Windows with the caller's stack untouched, so no argument lists are needed. The numbers in `STUB` must follow the order of `names`.
- **`IsRatioTable` in `COD4-Ultrawide.cs`:** a table of closely spaced ratios can hold 4:3, 16:10 and 16:9 without controlling the picture. Such a table is refused even when it is the only match.
