# COD Ultrawide: rules and map for agents

Mods and installers that run 13 Call of Duty campaigns at 21:9 and 32:9. "The player" is the project's owner and runs every in-game test, only at 5120 x 1440 (16:9 is the middle 2560). Single-player only. These docs are written for agents: keep them short and exact.

## Read for the job
Always: this file and `docs/TODO.md` (state of every game, open tasks). Then only what the job needs:

| Job | Read |
| --- | --- |
| A game | `docs/<ID>.md`: COD1, UO (with COD1), COD2, COD4, WaW, MW2, BO1, MW3, BO2, Ghosts, AW, BO3, IW |
| Code in `shared/`, a new mod file, backups | `docs/SHARED-CODE.md` |
| Movies and cutscenes | `docs/CUTSCENES.md` |
| FOV slider, installer window | `docs/FOV.md` |
| Borderless fullscreen | `docs/BORDERLESS.md` |
| Remasters MW2CR and MWR (out of the project, 32:9 by themselves) | `docs/MW2CR.md`, `docs/MWR.md` |
| Push, release, README or release notes; anything private | `private-notes/README.md` first (player's PC only) |

A game file has: Identity, Method, Never, Open issues, Code facts, Build/test/log. Read its **Never** part before proposing anything.

## Evidence words
- **SEEN**: the player reported it from the game. Only this makes something confirmed.
- **TESTED**: checked outside the game (copies, stand-in programs).
- **LOG**: numbers from the mod's log of a real session, looks not reported.
- **CODE**: read in game files, scripts or code.
- **GUESS**: say so.

## Never
1. Never start, stop or attach to a game, Steam or a patcher in a game folder. Never write in a game folder while that game runs. Leave saves, ReShade files and other mods alone.
2. Never strip, unpack, dump, defeat or hide from a game's protection. If a game refuses to start or closes itself only with a mod, stop and say so.
3. Never edit code in `BlackOps.exe`, on disk or in memory: it closes itself with `0x8000DEAD`.
4. Never unpack or edit the EXEs of COD1, UO and COD2: Steam ownership check.
5. Never name a mod file `dxgi.dll`: ReShade uses it.
6. No code comments, also not in scripts, tests or generated code. The reason goes in the game file. Exceptions: `#requires`, `#!`, `#include`, `#define`, a docstring printed as help, third-party license notices. Where a compiler reads a comment, use code (`__attribute__((fallthrough));`).
7. No hotkeys or toggles in released builds: the player hit F9 by accident, so a fix is simply always on. Private builds only.
8. No commit, push, publish or upload unless the player asks for it. Never put the player's name or email in a web request. No game files, game scripts, official mod tool files, private paths or account numbers in the repository. No code from decompiled games.
9. No multiplayer or ban warning in the installer window (player's decision). The README and release page carry it, where people see it before they download, for every game whose mod could load online: COD4, BO1, BO2, Ghosts, AW, BO3, IW.
10. Never delete what you did not create. Stop only processes you started. Give full paths, no wildcards after `cd`.
11. No change on a guess: no sign of a problem means build nothing and say so. Keep released behavior you do not need to change.

## Working with the player
- Do the requested game and task only. Get the exact error message before designing a fix. Discuss the method of a new cutscene or menu fix before writing code.
- Hand over a finished build in the game folder (game closed). The player clicks **Update mod** or **Update patch**, plays and reports. Never ask them to run build or test commands, or to try other resolutions; other sizes stay "untested" until a user reports one in a GitHub issue.
- Ask before changing how a tool is used. EXE patchers keep **Apply patch**, the automatic `.bak` and **Restore original**. Mod installers keep **Install mod** and **Remove mod**, no backup, as the player asked (except COD1 and UO: they edit game DLLs and need their `.bak`).
- Push back when a request does not match the real state of the project: say what conflicts and suggest an accurate version.
- After a test: read the mod's log (copy it first, it is overwritten at each start), the exit code in Steam's `logs/gameprocess_log.txt` (`0` normal, `0xC0000005` crash) and the player's screenshots in Steam's `userdata\<account>\760\remote\<app>\screenshots`, before asking questions.

## What the player decided
- **Four goals of 1.0:** (1) world at the ultrawide ratio; (2) HUD without stretching; (3) cutscenes in their original shape with black bars, showing nothing that would normally be hidden; (4) main and pause menu in the right shape, 32:9 or 16:9 with bars, per game. Plus a full playthrough of every game without issues.
- **No black bars while the player has control by the game's design**, story scenes included. If in doubt, no bars: bars during play are worse than a wide scene.
- **HUD boxes:** usable information (ammo, health, map, objectives, prompts, crosshair) keeps its place and shape. Only decoration (visor lines, frames, overlays, tints) that stops with a hard line where 16:9 ends is a fault: blend it out or carry it to the edges, else stretch that one element. No visible hard line: do nothing. HUD fixes asked for or confirmed earlier stay. If work on boxes moved or reshaped usable information, take that part back. All 13 games were searched for such lines on 2026-12-29, results in the game files: do not search again without a report.
- FOV inside the game's own menu: only AW and Ghosts. For others a "maybe" after all testing, ask first.
- The installer window's look is approved: change it only when asked.

## Layout, build, test
- `games/<ID>/`: installer source, mod source, tests, released `<ID>-Ultrawide-patcher.exe`. `shared/`: code used by several. `tests/`: shared tests. `bin/<ID>/`: local builds. `experiments/`: unreleased and retired. `archive` and `private-notes/before-*`: old copies, never current.
- Build the mod file first (script beside its source), then the installer, which embeds it: `.\build.ps1 -Game <ID> [-Out <folder>]`, all 13 without `-Game`. After a change in `shared` build all 13.
- `build.ps1` and single tests run in Windows PowerShell 5.1. `test-all.ps1` needs PowerShell 7 (`pwsh`), which is not on the player's PC.
- Test on copies in your own folder. A new build goes to `bin` first. `-UseRelease` tests the file in `games/<ID>`.

## Done means
1. Builds without warnings, the tests of that game pass, numbers stated.
2. Installer number raised (`AssemblyVersion` in `games/<ID>/<ID>-Ultrawide.cs`; mod files: `version.rc` and the log line), last digit per build.
3. `docs/TODO.md`: status row and tasks. `docs/<ID>.md`: open issue and new facts.
4. `powershell -File tests\check-docs.ps1` passes (links, budgets, hashes, comments; `.claude/settings.json` also runs it each time an agent ends its turn).
5. The report says what is SEEN, TESTED and GUESS, what the player should look at, and what is open.

## Writing in these docs
- One fact, one place. Build numbers, hashes and what is confirmed: only the table in `docs/TODO.md`. Everything else: the game file. Link, do not repeat.
- A new learning is fact, evidence, consequence. Never drop one. Dead ends go under **Never** with the reason.
- Replace the old line, do not add below it. A solved issue shrinks to its lesson. No diary, no times of day.
- Keep file budgets (`tests/check-docs.ps1`). If a learning does not fit, cut history first.
- Player's words that decide something stay as a short quote. No em-dashes in any text, public or not.
