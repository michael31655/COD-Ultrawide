# Shared code, methods and tests

Everything that several games use. Movies: `docs/CUTSCENES.md`. Window and FOV: `docs/FOV.md`. Borderless: `docs/BORDERLESS.md`.

## EXE patch or DLL
A DLL makes the same change at each start and adds new ways to fail (timing, antivirus, clashes with other mods). It is right where the EXE cannot be edited or the numbers exist only while the game runs.

| Method | Games | Reason |
| --- | --- | --- |
| EXE patch | COD4, Ghosts | One stored number and one header field, no code. Steam accepted COD4's edited EXE. Both also get a DLL for movies and FOV |
| EXE patch | MW2, MW3 | MW3's fix is in game code; a DLL would rewrite code while the game runs |
| Edits of the games' own DLLs | COD1, UO, COD2 | The EXE has a Steam ownership check |
| Mod file | WaW, BO2 | Code encrypted on disk. Steam refused an edited World at War EXE, BO2 has the same layout |
| Mod file | BO1 | HUD edges are calculated at run time; editing the code that sets them closes the game. The player chose the DLL after testing it |
| Mod file | AW, IW | EXE encrypted on disk; in IW the wrong HUD numbers exist only at run time |
| Mod file that corrects the drawing | BO3 | One stored number crashed the game and would not fix HUD and menus |

IDs, EXEs, mod files and logs are in each game file. EXEs shared by campaign, multiplayer and Zombies: `BlackOps3.exe`, `iw7_ship.exe`, so their mod files also load online.

## Which source does what
- `Menu.cs` window, `Theme.cs`, `Title.cs`, `Presets.cs`, `Running.cs`: all 13. `ConfigTitle.cs`: COD1, UO. `games/<ID>/Title.cs`: a game's texts.
- `SingleOffset.cs`: MW2, Ghosts (and the retired BO2 EXE patcher). `Scanner.cs`: COD4, WaW. `RatioFile.cs`: `faultrep.dll` of WaW, `hid.dll` of AW. `MovieFile.cs`: movie DLL of COD4 and Ghosts. `Movies.cs`: movie edits of MW2, MW3. `BO1-Ultrawide.cs` handles its own DLL and undoes older EXE patches. `MW3-Ultrawide.cs` has its own aspect and HUD edits.
- `scene.rs`, `movies.rs`, `hid_forward.rs`: Ghosts and AW. `pace.rs`: AW only; Ghosts has stubs for it in `hid.rs` (`SEARCHING`, `Pace`, `on_shown`), keep them. `movies.h`, `borderless.h`: COD4, WaW (and `borderless.h` BO1). `memory.h`: COD4.
- `Sizes.cs` is the same file in COD1, UO and COD2: change all three.
- An active patch selects its own preset. Unpatched, MW2 and BO1 read `players/config.cfg`, MW3 `players2/config.cfg`. Fallback for all: 32:9.
- Every mod except BO3 and IW (they follow the game's size) sets one fixed ratio and does not look at the display mode. Wrong only with a saved fullscreen size of another shape (AW's installer corrects it) or a small window that is not 32:9.

## Installer traps
- **Tag:** installers find `COD-ULTRAWIDE-<game>` in the DLL; only a file with this tag may be replaced or removed. Ratio (then FOV) follows the tag: 20 bytes in most, 28 in Ghosts and COD4 (COD4 stores ratio 0 on purpose, its ratio is in the EXE), 16 in COD1 and UO (`COD-ULTRAWIDE-S`, then width, height, borderless). BO3's tag has no ratio behind it. A wrong length writes the ratio inside the tag or past its place: the mod gets no ratio and the installer no longer knows its own file.
- **`File.Replace`** can fail after Windows has taken the old file away. The temporary file is then the only complete copy: do not delete it. See `Publish` in `IW-Ultrawide.cs`.
- **`Backup.cs`:** `Backup` and `LegacyBackup` must stay properties. As static fields they could be set before `Target`, which is in another file.
- **`Change` in COD4 and Ghosts:** remove the movie file first, add it last, so it is never there without the ratio.
- **`Movies.cs`:** each edit keeps its instruction length; all edits go in or none.

## Backups (tools that edit an EXE, and the DLLs of COD1, UO, COD2)
- Name: complete file name + `.bak`. Older names `.ultrawide.bak` and `.original-<build>.bak` count only when the new one is absent: verify, then copy to the new name on the next change, restore included. Never overwrite either, never bypass a corrupt new backup, never make one from patched bytes. Opening the menu checks without writing.
- First apply: verify the unpatched bytes, write a unique temporary file beside the game, flush, verify its hash, rename without overwriting. Reopen the backup with a read lock that blocks writes and deletion, verify, build the output from those bytes, stage it, check the target is unchanged, replace. The lock lasts through the final check. Restore keeps the backup and its timestamp.
- Unrecognized COD4 and WaW sizes: the saved hash only proves the file equals the one first seen.
- WaW on Steam uses this only to undo an older patcher's edit. BO1, BO2, AW, BO3 and IW do not use it; BO1 leaves an older `.bak` in place.
- Change only the campaign file. Leave multiplayer, Zombies EXEs and settings alone.
- **By hand:** close the game, move the patched EXE aside, copy the verified backup and take `.bak` off the copy; keep the backup. For a mod file: delete it (COD4 `ddraw.dll`, Ghosts `hid.dll`: also put the EXE backup back; BO3 `d3d11.dll` only if it is ours and not ReShade's, then set Field of View back, old value in `COD-Ultrawide-BO3-FOV.txt`). COD1, UO, COD2: rename each DLL's `.bak` back; settings have a copy ending in `.before-ultrawide`.

## Mod file traps
- **Proxy DLLs:** load the Windows copy on first use, never in `DllEntry`: the loader lock can hang.
- **Never search for the screen a second time.** On quit the game clears its pointer to the swap chain; the mod took that for a new screen, searched all data and called `QueryInterface` on objects being deleted: `0xC0000005` in `d3d11.dll` on our own thread (AW, crash dump, 2026-12-29). Now only the first address is reread and an empty place means wait, in `shared/scene.rs` and `games/BO2/mod/screen.h`. Guard: "the game quits: nothing else is touched" in `tests/scene64.c` and `tests/aw64.c`, fails with the old files. This "quit fix" worked in one start and quit each of BO2, Ghosts and AW.
- **`watch_screen`** gives only the game's own swap chain a private function table. Never write to the original: ReShade and the Steam overlay share it. The entry before the first one belongs to the table: copy it too. A new swap chain can get the old one's address: then our hook is silently gone.
- **`is_screen`** checks that the whole table lies in `dxgi.dll` or `d3d11.dll` before calling anything: a guessed address would crash the game.
- **Full memory search** must skip blocks nobody has touched (`untouched` in `scene.rs`): reading them made Windows give the game RAM for them (41 to 1341 MB in the test).
- **`widen_picture`** runs on the game's drawing thread, inside `Present`. The old view is released 30 frames later, the game may still use it. Compressed pictures are copied in 4 x 4 blocks: `side` must be a multiple of 4. When two slots hold the same view, both references must be released or it leaks.
- **`CHANGED`** holds a checksum of the numbers written: loading a level again brings the old numbers back, so an address alone proves nothing.
- **Rust mod files have no C runtime:** large arrays must be `static` (`PAGE`, `MODULES`), not on the stack.
- **`shared/hunk.h` is dead:** the first F12 fix never applied and held 64 MB instead of 10 in games limited to 2 GB; out of COD4 and WaW since 1.3. COD4 now uses `watch_alloc` in `memory.h`, called in `DllMain`, because the game reserves its work memory early. WaW needs none.

## Scanner (`Scanner.cs`: COD4 and WaW files that are not the tested Steam size)
- For the tested sizes the hash of the original or saved backup is checked first, then the scanner must agree on the offset.
- Needs a 32-bit x86 PE, game and aspect-setting markers, one aligned 16:9 float in initialized non-executable data with 4:3 and 16:10 within 512 bytes. COD4 also rejects dense ratio tables. Other sizes also need the single-player executable name marker.
- Reject a match at the Steam offset, or with the last raw section ending at the Steam file size: a length change could otherwise skip the hash check.
- Ambiguous older patch with a matching backup: restore only, no further patching after it. Other matches show an unverified-version warning; a scanner match alone cannot authenticate a build.
- Keep the synthetic checks for ambiguous files, appended bytes, missing single-player markers, modified files and older patches.

## Records in game memory (`scene.rs`, Ghosts and AW)
- Effect, 64 bytes: name `+0`, flags `+8`, size `+12`, three part counts `+20`, parts `+56`.
- Part, `0x138` bytes in Ghosts, `0x140` in AW: flags `+0` (`0x10000000` = own width and height), place `+60`, samples less one `+184`, samples `+200`.
- Sample, 80 bytes in Ghosts, 112 in AW: first half least value, second half random spread. Width and height are in both halves, at `+28` or `+36`; both must grow.
- Picture, 104 bytes: view `+8`, sometimes the same view again `+16`, size in bytes `+40`, width `+44`, height `+46`, name `+96`.

## Diagnosing a stretched HUD
- Compare the same view at 16:9 and at the target ratio. Check a round world object near the center separately from crosshair, lettering, compass and menus. Measure a square source element. Note resolution, in-game aspect, fullscreen mode, image quality.
- Trace one real drawing call through its layout and rectangle transform, both directions. Find which values scale size, which anchor position, which mean the full screen. One shared width can also feed full-screen effects; changing many consumers at once hides the cause (redirecting MW3's renderer width reads gave heavy horizontal bands).
- New build of a game: verify the stock file, find the draw call that uses the scale, derive offsets anew, reject unknown changes, compare with fixtures independent of the patching code, test backup, preset change and byte-for-byte restore. Only a repeatable comparison in the game proves the look.
- IW3-family align values (read in `iw3mp.exe`, the open sister of `iw3sp.exe`): 4 "fullscreen" stretches to the whole screen; "center" scales evenly, 640 units = 1920 px at 5120 x 1440. Open single-player engines to read the same rules: `iw4sp.exe`, `iw5sp.exe`.

## Tests
- Originals come from verified backups. Each suite works on temporary copies in its own process.
  ```
  $originals = @{ COD4='...\iw3sp.exe'; WaW='...\CoDWaW.exe'; MW2='...\iw4sp.exe'; BO1='...\BlackOps.exe'; MW3='...\iw5sp.exe'; Ghosts='...\iw6sp64_ship.exe'; AW='...\s1_sp64_ship.exe' }
  .\test-all.ps1 -Originals $originals -Preview [-UseRelease] [-AllowMissing]
  ```
  `-Preview` saves menu pictures in `bin/<ID>/`. `-AllowMissing` skips missing originals and simulates COD4 and WaW for the menu tests. The Ghosts simulation always builds its own test tool. COD1, UO, COD2, BO2, BO3, IW have their own scripts, see their files.
- `-UseRelease` takes the installer from `games/<ID>`. To test a new build with it, use a copy of the project with the new build there. A rebuild can change the PE timestamp and module ID, so test the exact file that ships.
- Last full run: 364 checks, six Steam originals and made-up files (no `iw3sp.exe`), older than the mod files of WaW, BO1 and AW. Since then only single tests.
- `tests/test-backup.ps1` covers controls, presets, apply, reopen, switch, restore, reapply, legacy, conflicting, corrupt and missing backups, blocked paths, locked targets. A refused operation leaves files intact and no temporary files.
- `tests/movies.c`: build with `-DMOVIE_GAP=12` for WaW; run `t.exe "#binkw32.dll|movie|ratio x 1000|frames|output"`. The `#` is needed. See `experiments/movie-fix-tests/tb.sh`.
- Stand-ins (`make-standin.py`) must never run the game's startup or Steam code; BO2's blanks `.bind`. Stand-ins of `tests/*64.sh` keep a neutral name, because overlays take the real EXE name for the game; the scripts change the expected name only in their copy of the mod. `aw.bin` comes from `private-notes/tools/awbin.py`.
- `python tests/test-compare-view.py` (NumPy, Pillow) checks `shared/compare_view.py`, use in `docs/AW.md`. It leaves out much of the HUD and cannot judge menus or movies.
- File tests cannot show whether a game starts or looks right.
- WSGF describes the same 16:9 value for [Ghosts](https://www.wsgf.org/dr/call-duty-ghosts), [Call of Duty 4](https://www.wsgf.org/dr/call-duty-4-modern-warfare), [World at War](https://www.wsgf.org/dr/call-duty-world-war).

## Building without Windows
The normal build is `build.ps1` on Windows, in a session on the player's PC (an earlier cloud session had no Windows shell and no write access to GitHub). Another way only if the player agrees. Compile with `mcs -langversion:5 -nostdlib -noconfig` against `mscorlib`, `System`, `System.Core`, `System.Drawing`, `System.Windows.Forms` from the `v4.5` folder of [mono/reference-assemblies](https://github.com/mono/reference-assemblies). Never against the installed Mono runtime libraries: that passes on Linux and fails on Windows with "Method not found". Check that every referenced method exists in those assemblies. A released WaW patcher was made this way (which one is not recorded).

## Save points
`save-points/COD-save-points.exe` is a private test tool beside the game (source and build script in the same folder, test `tests/test-save-points.ps1`).
- Ghosts, AW, BO2 and IW have one save file that every checkpoint replaces. The tool copies each checkpoint to `save-points/kept` with game, map and checkpoint read from the save. **Load this save** puts one back, refuses while the game runs, checks the copy and keeps the save that was there. For each new Steam screenshot it writes a line to `screenshots.txt` beside it: last save, last movie from our log.
- Map name in a save: byte 32, IW 72, COD1 5. Checkpoint name 640 bytes later, IW 384.
- Kept: 64 saves on 2026-12-29. Ghosts `skyway` 11 is the ending (glass, water, beach: tests Ghosts-3 and Ghosts-5). AW's is the start of `greece`.
- Not tried in a game: whether an older save is accepted. Steam Cloud keeps these four games' saves: if Steam asks, choose the file on this PC.
