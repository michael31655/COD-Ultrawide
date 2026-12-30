# WaW: World at War (2008)

Builds, hashes and what the player confirmed: `docs/TODO.md`. Evidence words: `AGENTS.md`.

## Identity
- EXE `CoDWaW.exe`, Steam app 10090, build 252004, 5,902,336 bytes, 32-bit, stamp `0x4AEA1F46`, image `0x4B11000`. Starts in Steam's `.bind` wrapper, code encrypted on disk.
- Stock SHA-256 `732900D158982C33E3121F0B86D22230BE79839BBCBFE3BDFC1238F408A7D64D`. With the old 32:9 EXE edit `BFA44D0497DC5BAD57C86693B07B93A0CCAC15BD085F0DC3CC136DC6E2548B91`.
- Mod: `faultrep.dll` beside the EXE, which stays original; no backup. Log `COD-Ultrawide-WaW.log`. Any other EXE, `CoDWaWmp.exe` included, is left alone.
- ReShade is `d3d9.dll` in this game. SEEN working together with the mod 2026-12-25. The patcher never touches that file, and never replaces or removes a `faultrep.dll` from another mod.

## Method
- `CoDWaW.exe` imports only `ReportFault` from `faultrep.dll`; the call is forwarded to the Windows copy. The player approved a DLL on the condition that it does not conflict with ReShade.
- A thread waits until the first and last code bytes (`0x401000`, `0x7EA9BF`) differ from those stored in the EXE: Steam's startup has finished its checks and unpacked. It gives up after two minutes. Then it needs the exact stock 16:9 bytes at VA `0x8AFAC0` (file `0x4AFAC0`, `.rdata`, `39 8E E3 3F`, 32:9 `39 8E 63 40`) and writes the ratio. The game has no setting wider than 16:9.
- The same DLL does movies (`shared/movies.h`), FOV (`fov.h`), menu parts (`menus.h`) and borderless.
- SEEN at 5120 x 1440: picture, intro movies and cutscenes met so far in 16:9 with black sides, FOV 105 (90-second run of the released file, clean log, exit code 0), F12 works ("No issues with f12", the player did not say where). The player does not recall HUD issues and will check in a full playthrough. No separate notes on aiming.

## Never
- **Never edit `CoDWaW.exe`:** with the 32:9 edit Steam shows `Application load error 3:0000065432` and the game does not start; with the original it does (confirmed 2026-12-24). PCGamingWiki lists error 3 as a tampered file ([Steam DRM notes](https://www.pcgamingwiki.com/wiki/User:Cyanic/Steam_DRM)); [another project](https://github.com/arastella625/DAORework/pull/14) got the same code from editing a wrapped EXE, and removing the edit cured it. Do not strip the wrapper or defeat its check.
- The wrapper alone does not block edits: `iw5sp.exe` (MW3) starts in `.bind` too, but its code is not encrypted and it runs with our edit. `t6sp.exe` (BO2) has this game's layout: an edited one would probably fail too, but that was never tried. `iw6sp64_ship.exe` (Ghosts) and `BlackOps.exe` have no `.bind`.
- Methods tried: **Play** button that starts the game and writes its memory: rejected by the player, never confirmed (`bin/archive/LivePatch.cs`). Mod named `d3d9.dll`: ReShade needs that name (`bin/archive/d3d9-ratio`).
- No F12 fix here: the one in patcher 1.2 never applied ("Work memory not recognized") and only took memory; F12 works without it.
- The EXE lacks the "large address aware" mark (2 GB limit), as COD4's did.

## Open issues
Player's screenshots: Steam folder of app 10090.

| Id | Symptom | Cause and fix | Confirms it |
| --- | --- | --- | --- |
| WaW-2 | Hard lines where 16:9 ends: menu smoke, black bars of the objectives and pause screen, dark layer behind pop-ups (CODE, never reported by the player) | Below. TESTED, not SEEN | Main menu for a minute: smoke covers the screen. Objectives screen in a mission: bars reach both edges. No new hitches |

Not checked: full campaign, HUD, menus, later movies. If the game starts but stays stretched, the write probably came after the renderer read the ratio. If it does not start, remove `faultrep.dll` and record the exact error.

## Hard lines in the menus
`menus.h` looks through memory every 2 seconds or slower (at most a twentieth of the time, below normal priority) and changes numbers in loaded menus. Text, buttons and paintings stay.

| Part | Files | Was | Now |
| --- | --- | --- | --- |
| Smoke `animbg_fogscrollthin`, 12 layers | `ui.ff` 8, `patch.ff` 4 | 1708 x 480, moves 854 in 50 s: one side always bare at 32:9 | 3416 x 960, moves 1708 in 100 s, same speed (COD4's method) |
| Black bars `menu_black_line`, top and bottom | `common.ff` (objectives and pause screen, menu `objectiveinfo`), Zombies patch files, `ui.ff`, `patch.ff` | 854 wide | 1000 wider on both sides, same height |
| Dark layer behind pop-ups, 0.275 | `ui.ff`, `patch.ff` | 854 wide | 1000 wider on both sides |

Already fine (CODE): every overlay of the mission scripts (blood, grain, fades) covers the screen; no mission menu has a 16:9 frame; sniper scopes are round with black sides; menu paintings end in black.

## Movies
Method: `docs/CUTSCENES.md`. 1280 x 720. Launch: `Treyarch`. 15 loading movies from `mak_load` to `ber3b_load`, `intro_pac_load` before the first, `outro_load` after the last. No others. The settings on the PC have all 15 missions unlocked. Live scenes that lock the view: `pby_fly`, `sniper`.

## FOV
`games/WaW/ratio/fov.h`, as COD4's (`docs/COD4.md`, FOV: only 65 is replaced, mark 0.002, saves). SEEN to work. Differences:
- Record, `0x5C` bytes: name 0, text 4, flags 8, type `0xA`, modified `0xB`, now `0x10`, waiting `0x20`, own value `0x30`, least `0x50`, most `0x54`, next `0x58` (from public sources). Eight settings are checked together, all whole steps of `0x5C` apart; ten misses: raw numbers in the log, stopped for good.
- **Zombies and co-op use the campaign EXE:** the mod keeps 65 there (`zombiemode`, `onlinegame`, `systemlink`, map name `nazi_zombie...`); if these cannot be read it refuses everywhere. TESTED in a stand-in only. Open: start Zombies once, the view must be as without the mod.
- After a scripted view 65 must stand still for 150 ms. Scripts: `mak` opening goes to 30 and 22 and back; `_collectibles_game.gsc` 85. `_banzai.gsc` 307 uses `cg_fov` to decide if the player can see a charging enemy, so a higher FOV counts a wider part (CODE).
- Each search reads about 70 MB, every 2 s until found (10 minutes, then every 5 s).
- Rejected: `config.cfg` (a script writes 65 when the player connects), `cg_fovScale` (scopes).

## Code facts
- `SLOT_...` in `faultrep.c`: places in the import table, all Bink: `SLOT_CLOSE` `0x7EB418`, `SLOT_RECTS` `0x7EB41C`, `SLOT_REGISTER` `0x7EB424`, `SLOT_OPEN` `0x7EB42C`, `SLOT_INFO` `0x7EB434`, `SLOT_DOFRAME` `0x7EB444`. `VARS`: the part of `.data` not stored in the EXE.
- `shared/RatioFile.cs` embeds the DLL, stores ratio and FOV after the `COD-ULTRAWIDE-WAW` tag, handles install, detection, removal. **Install mod**, **Change ratio** (another preset), **Remove mod**. If an older patch edited the EXE, the left button reads **Restore original**, and either button first restores it from `CoDWaW.exe.bak` or `CoDWaW.exe.ultrawide.bak`.
- Files of other sizes use the scanner and an EXE edit (`docs/SHARED-CODE.md`); another size with a `.bind` section is refused.

## Build, test, log
- After a change in `faultrep.c`, its headers, `shared/movies.h` or `shared/borderless.h`: `games/WaW/ratio/build.ps1`, then `.\build.ps1 -Game WaW`.
- `tests/test-menus.py [game] [faultrep.dll] [--borderless]`: parts from the installed game, real code; the second argument loads the finished DLL in a stand-in.
- `tests/test-steam.ps1 -Game WaW -OriginalFile <stock>`, `tests/test-backup.ps1 -Game WaW -OriginalFile <stock> -Preview`, synthetic `tests/test-scanner.ps1 -Menu`. Add `-UseRelease` for the file in `games/WaW`. Last: 67 window, 33 real-file, 31 synthetic checks.

Log: `World at War ratio, movies and field of view, version ...`. `The game did not start up. Nothing was changed.` = never unpacked in two minutes. `The ratio could not be set.` = no stock bytes there. `Movie ...` per movie. `Menus: ... smoke layers and ... black bars or shades now cover the screen, search took ... ms`. `Field of view setting found at ...`; `not the expected structure` or `the names are not where they should be. Unchanged.` = FOV off.
