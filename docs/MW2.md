# MW2: Modern Warfare 2 (2009)

Builds, hashes and what the player confirmed: `docs/TODO.md`. Evidence words: `AGENTS.md`.

## Identity
- EXE `iw4sp.exe`, Steam app 10180, build 25374375, x64, 4,480,056 bytes. Not encrypted. Settings `players/config.cfg`.
- Stock SHA-256 `2F8C9CFDA1B8C0FB308FD9719577154E8222FC7654F5E8F1BF54579BCA69D805`. At 32:9: ratio only `B541A95A469C727173C8F7BFAF3ED6AD630D6650D33EB5EF9429ADA14C0BA7E6`; ratio, movies, edges, own FOV (0.8.0) `41CC847EF2867CE8E63EBDAAD6E19C8A37DF77C8A2EE9AD4C65A7E8038515ACD`.
- Only `iw4sp.exe` changes: no mod file, no log, no multiplayer risk. Backup `iw4sp.exe.bak`; keep an older `iw4sp.exe.original-25374375.bak`.

## Method
- **Ratio:** one float at file `0x384088`, `39 8E E3 3F` to `39 8E 63 40`. The game already rendered 5120 x 1440 with `r_aspectRatio "auto"`, but its selector picked the 16:9 constant. A generic widescreen utility had failed. The reference to `0x384088` stands beside the 4:3 and 16:10 branches.
- **Movies:** 14 places in the function at `0x14000B830`. **Edges:** five edits, below. **FOV:** one address and one number (`Fov.cs`), counts from the next mission.
- SEEN: full campaign finished without issues (2026-12-24; size and preset not stated; ratio edit only, the movie, edge and FOV edits came later), intro movies and the cutscenes met since in 16:9 with black sides (2026-12-26).

## Never
- **Only the `iw4sp.exe` beside the installer may be changed**, and opening the window never modifies anything. (The first prototype wrote to a fixed path; it is retired and kept out of Git.)
- Never replace every copy of the ratio: the second one, file `0x3661D0` (`0x140367BD0` in memory), is in a numeric table and the movie edits read it as the true 16:9.

## Open issues
None in the bug report.
- **Hard edges where 16:9 ends** (CODE, 2026-12-29): fix built, TESTED, not SEEN; the public 0.5.2 still has them. Look at the main menu, a pop-up, the mission list, the Javelin once, Contingency with the gas mask: no straight edge, locks, icons and text at their usual place and shape.
- **FOV slider** not SEEN. The player's copy was set to 105 on 2026-12-29, not started since.
- Other menus not looked at.

## Hard edges at 16:9
The player wants usable information to stay in place and only the hard edge blended out or stretched; they approved the work for Javelin and gas mask, the menu parts had the same edge.

| Part | Name in the game | With the fix |
| --- | --- | --- |
| Javelin frame | `hud_javelin_bg` | Frame, locks, icons stay; its outer edge goes on to both screen edges |
| Gas mask (Contingency, elevator scene in No Russian) | `gasmask...` | Stretched over the whole screen |
| Dark layer behind pop-ups | `white`, 854 x 480 | Covers the whole screen |
| Main menu painting | `mw2_...image` | Keeps its shape, moves to the right edge; the rest is its left side, mirrored and drawn out |
| Main menu smoke | `mw2_...`, 1708 wide | Repeated once on each side |
| Mission list pictures | `anim...` | Picture stays, its sides go on to the edges |

- One function draws every menu and HUD window, from `0x14025BF80`. Its border color code is written shorter, kinds 1, 3 and 5 share one call; the new code uses the freed room and the zeros at the end of the code section (file `0x31A5B4`). It looks only at pictures at least 853 wide and 480 high and compares the first four letters of the name. All sizes follow the real screen width.
- TESTED: the game's own function on 1,460 cases with and without the fix: 64 differ, all from the table. At 16:9 the picture is the original. Before and after pictures were drawn from the game's images.
- **Left alone:** snow, frost, blood, grain, fades, sandstorm cover the whole screen. The gunship sights' black lines end at 16:9 but are part of the crosshair. Dirt splashes are 4096 wide, loose drops, no line.

## Movies
Launch: `IW_logo`, `legal`. `intro_credits_load` after New Game, then 19 from `trainer_load` to `ending_load`. Check: `estate_fade`, `boneyard_fade`. Leave alone: `gulag_securitycam`, `afcaves_countdown_hires`. The mission scripts looked at always leave some looking around: no fully locked live scene.
- They always filled the width. The edits swap the reads of the screen size (`0x14000B867`, `0x14000B88C`). The multiplication at `0x14000B8A9` uses the untouched 16:9 at `0x140367BD0` instead of the pixel shape (`0x141053740`), the division at `0x14000B8BC` the pixel shape instead of the patched ratio. They also swap where x and y, width and height are stored.

## FOV
`cg_fov` counts on a 4:3 picture (`0x140266CF0`). Read by static analysis, 2026-12-29.
- **Edit:** the instruction that loads the default 65 (operand at file `0xA6597`, `75 3C 28 00` to `F1 19 00 00`) points to our own number in filler bytes at file `0xA7F8C` (float; stock `CC CC CC CC`). Both or neither. **Not the stored 65 itself** (file `0x329410`): `vehHelicopterMaxSpeedVertical` reads it too.
- **Why not `config.cfg`:** `cg_fov` (registered at `0x1400A7180`, 1 to 160, flags `0x44`) is cheat protected and "belongs to the saved game": the file's line is refused or reset. **Not `cg_fovScale`:** `_load.gsc` sets it to 1 at each mission, and it would scale aiming, turrets and missile view. **Not a higher minimum:** it would also refuse the scripts' 26, 30, 45 and 55.
- **Expected in the game:** new mission or restart: our number. Death or checkpoint: the number in that save. Aiming, turrets (55, 35), remote missile (15): own numbers, so the step from hip to sight is bigger. Mouse at the hip 1.71 times as fast at 95.
- **Scripts that set 65, after which it stays 65 until the next mission:** `cliffhanger` (climbing 78), `roadkill`, `invasion` and `contingency` (drone 26), `favela_escape`, `gulag`, `af_chase`; `boneyard` 80 (jeep), museum 45, `airport` uses `cg_fovscale`. Idea, not built: scale `cg_fov` in the view function (`0x1400BC1E0`), which would also cover those and old saves, but needs added code and also widens the scripted zooms and the jeep ride.
- Older installers refuse a file with an FOV as unknown.

## Code facts
- `MovieEdits`, `EdgeEdits`: file offset, original bytes, new bytes. Address = file offset + `0x140000000` + `0xC00` in the code section, + `0x1A00` in `.rdata` (the ratio, the stored 65). They are separate lists because `HasEdits` refuses a file with only part of a list changed: a 0.5.2 patch counts as "movies yes, edges no" and gets **Update patch**.
- Scripts that build and print the lines, for MW2 and MW3: `experiments/edges-mw2-mw3/edges.py` (edges; `cmp.py mw2|mw3` runs the drawing function on copies in memory and lists every difference; `shots.py` draws pictures, needs unpacked game files, not kept) and `experiments/movie-fix-tests/mv.py` (movies, with the instruction behind each line, also runs the edited functions).
- New preset: keep recognizing installed values, update the independent ratios and index expectations in `tests/test-single.ps1`. `test-single.ps1` finds `EdgeEdits` by the pattern described in `docs/MW3.md` and has its own copy of the movie lines (`$movies`): change both. The two 21:9 modes reduce to 64:27 and 43:18.
- New Steam build: work on a clean copy, verify build, size, hash and the ratio reference anew, use separate fixtures, keep rejecting unknown files and restoring old ones.

## Build and test
- `.\build.ps1 -Game MW2`, then with a clean original or its verified backup `tests/test-single.ps1 -OriginalFile <iw4sp.exe> [-UseRelease]` and `tests/test-backup.ps1 -Game MW2 -OriginalFile <iw4sp.exe> [-UseRelease] -Preview`.
- Covered: only the file beside the installer changes (decoy folder), settings preference, all five outputs, backup kept, legacy hash, stale state, restore, corrupt or missing backup, unknown changes.
- Comparing in the game: a repeatable viewpoint at 5120 x 1440 against 16:9; proportions, side view, aiming, menus, HUD, movies. Note what was seen apart from file tests, close the game after.
