# Modern Warfare Remastered (2017) campaign DLL test build

Built for Steam build 4038607 of the campaign. **It has never run in the game.** The installer was copied to the player's game folder on December 25, 2026 and has not been run. Everything below about the running game is an inference until the first Check only log exists. Not released, and not part of the project's `build.ps1` or `release.ps1`. Do not offer it as a download until the player has tested it.

## Ban risk

[Activision's policy for this game](https://support.activision.com/call-of-duty--modern-warfare-remastered/articles/call-of-duty-modern-warfare-remastered-security-enforcement-policy) bars software that changes game data on disk or in memory. The stated penalty for a first offense is a permanent online suspension and a stats reset. The policy does not mention the campaign, so it is not clearly exempt. The installer says this too.

Multiplayer is a separate Steam app (393100) and program, but it is installed in the same folder, so it loads the same `hid.dll`. The mod stays idle there and only passes calls through. That does not make it safe: **remove the mod before playing multiplayer.** Any public release needs the same warning.

## Why a DLL

The game's data is readable on disk, but its code is encrypted. The file therefore shows the ratio values, but not which one the code reads. Only the running game can show that. The DLL looks after the game has unpacked its own code, and the EXE stays original. No game code is changed, in the file or in memory.

**An EXE edit is possible later.** The value sits in readable data, so once a run confirms it is the right one, it could be changed in the file, as with Ghosts. First check on a copy that Steam still starts an edited EXE. World at War did not.

If the game rejects the DLL or closes itself, stop there. Do not look for ways around the protection.

## What it does

| Part | Detail |
|---|---|
| File | `hid.dll`, 64-bit, beside `h1_sp64_ship.exe`. The game imports it by name. `dxgi.dll` stays free for ReShade and other mods. |
| Passed on | All 47 functions Windows exports. |
| Change | One float in `.rdata` at `0x7F0158`, from 64:27 to the chosen ratio. The page is made read-only again. |
| Conditions | 64:27 occurs exactly once in `.rdata`, at that address, at least one place in the code refers to it, and two scans about 200 ms apart give the same count. Otherwise nothing is changed. |
| Never changed | Code, and both 16:9 values. They are only reported. |
| Check only | The last entry in the installer's list, preselected in this test build. The DLL writes the same full log but changes nothing. |
| Timing | Starts looking after at least 9 of 12 encrypted code samples have changed. Gives up after two minutes. |
| Check | EXE name, time stamp and image size. In any other program, including `h1_mp64_ship.exe`, there is no log and no change. |
| Log | `COD-Ultrawide-MWR.log` in the game folder, overwritten at each start. It holds addresses and data values, never code bytes. |

2560 x 1080 is not in the list, because it is exactly 64:27, the value the game already has.

## Confirmed from the file

- `h1_sp64_ship.exe`, 20,213,128 bytes, version 1.0.0.1, SHA-256 `3D23E86930668244D43A026552D5E1298A7C8CC63B82A54A7AD857E7B41F9190`. Steam app 393080, build 4038607.
- `.rdata` is readable and `.text` is encrypted. Windows loads the EXE at a random address, so all addresses here are offsets from its start.
- The game imports 12 functions from `hid.dll` by name.
- 64:27 occurs once in `.rdata`, at `0x7F0158`, among renderer start-up constants.
- 16:9 occurs twice. `0x8AF380` is an entry in a maths table. `0x78398C` follows 1/36, and its purpose is unknown.
- 32:9 at `0x79797C` and 4:3 at `0x7987EC` look like HUD drawing constants. 21:9 (2.3333) and 43:18 do not occur.

## Still a guess

- **That 64:27 is the limit for Auto and "wide 21:9".** This comes from its value and its neighbors in the file. No code that reads it has been seen.
- Whether 32:9 already works without a mod. Check this first. In a [November 2022 discussion](https://steamcommunity.com/app/393080/discussions/0/5239403117933363918/) a player said 21:9 is the widest setting. [PCGamingWiki](https://www.pcgamingwiki.com/wiki/Call_of_Duty:_Modern_Warfare_Remastered) lists ultrawide as working, with side bars on prerecorded cutscenes.
- Whether changing 64:27 is enough for the picture, and what happens to the HUD.
- Whether the change comes early enough. The game may read the value before the DLL has found it.
- Whether the game starts and stays open with the DLL.
- Whether the reference count will be above zero. The DLL finds instructions in the main `.text` area that point straight at the value. If the game reaches it another way, or from its small second `.text` area, the log says `No code reads it` and nothing is changed.
- Prerecorded movies. This build does nothing for them.

## Building and testing

Run these from this folder. The profiler only reads the EXE. It refuses a file that Steam has not finished installing, a file of zeros, and one that looks incomplete.

```powershell
python profile.py "<game folder>\h1_sp64_ship.exe" --write mod\profile.rs
.\build.ps1
python profile.py "<game folder>\h1_sp64_ship.exe" --check mod\profile.rs
.\test\all.ps1 -Real "<game folder>\h1_sp64_ship.exe"
```

The third command should end with "all constants reproduced". `-Real` copies the EXE to a scratch folder and tests the finished installer there. The EXE is never started.

After a game update, run all of this again. The mod does nothing in an EXE it does not know. Then replace the installer in the game folder.

### If hid.dll does not work in the game

The profiler's report lists the names the game imports that Windows would load from the game folder. This game does not import `dsound.dll`, so the usual second choice is not available. DirectX, `dxgi.dll` and XInput names are left out, because other mods use them. Then change:

- `mod/hid.rs`: `COUNT`, the DLL name in `resolve()` and the function list in `forward!`. List every function that Windows exports from it.
- `mod/build.ps1`: the crate name. If the game imports by number, also set the numbers, as in `experiments/IW-DLL-test/mod/build.ps1`.
- `MWR-DLL-test.cs` (`ModName`), the texts in `build.ps1`, the `hid.dll` check in `profile.py`, and the tests.

## Test plan for the player

Keep **Aspect Ratio on Auto** for every step, at 5120 x 1440.

1. **No mod.** Start the campaign. Take screenshots of a mission with the HUD, the pause menu and a cutscene. If 32:9 already looks right, no mod is needed.
2. **Check only.** Close the game. Open the installer, keep **Check only** and click **Install mod**. Start the campaign, load a mission, stay at least 30 seconds and quit. If the game fails to open only with the mod, click **Remove mod** and stop.
3. Copy `COD-Ultrawide-MWR.log` somewhere safe, because the next start overwrites it. Read it before going on (see below).
4. **32:9.** Only if the log says `Check only: the one at 0x007F0158 would be changed`. Choose **32:9**, click **Change ratio** and take the same screenshots. Play at least ten minutes and die once. Keep this log too.
5. Click **Remove mod** before playing multiplayer.

To undo without the installer, close the game and delete `hid.dll`. The log can be deleted too.

## Reading the log

1. No log at all means the DLL was not loaded or the program was not the campaign.
2. `64:27 values found: 1, code references:` with at least 1 means the value is used by the code. The rest of that line says what was done.
3. `Timed out waiting for the game code` means that the code did not unpack or settle, or that no code reads the value.
4. **What Auto chose:** look at the `in game data` lines, written when the window appears and again 20 seconds later. `window size` shows the numbers stored around 5120 and 1440. A 2.370370 beside them suggests that Auto stops at 64:27, so this mod has the right target. A 3.555556 suggests that the game already uses 32:9. A 1.777778 suggests 16:9, so the target is probably wrong.
5. `code references to 0x0078398C` shows whether code reads the unexplained 16:9 value. If the picture does not change with 32:9 selected, look there next.
6. `Still running.` appears once a minute, so the last line shows roughly when the game closed.
7. `The game put a different value back.` means the change did not last.

Also read the exit code in Steam's `logs/gameprocess_log.txt`.

## What was tested

**The game was never started.** The stand-in is a made-up program with the same kind of layout: readable data and encrypted code that is replaced at start. It shows that the DLL behaves as designed, not that it works in the game.

| Test | Covers | Result on December 25, 2026 |
|---|---|---|
| `test/run.ps1`, synthetic | 64:27 once with code references, once without, none, two, wrong address, check only, a reference that appears late, two samples that never change, other time stamp, other image size, other program name, multiplayer's name, no profile, code that never unpacks. Two 16:9 values must stay unchanged in every case. | 14 of 14 cases, 285 checks inside them |
| `test/installer.ps1`, synthetic | Install, change, remove, damaged and foreign files, unknown EXE, running game, every screen, empty profile | 57 of 57 checks |
| `test/installer.ps1 -Real` | The same checks with the finished installer and a scratch copy of the real EXE. The files beside it are made up. | 57 of 57 checks |
| `test/profiler.ps1`, synthetic | What `profile.py` accepts and refuses | 15 of 15 checks |

`profile.py` was also run on installed games, read only:

| Game | Result |
|---|---|
| Modern Warfare Remastered | Reproduces every constant in `mod/profile.rs` |
| Infinite Warfare | Reproduces every constant in `experiments/IW-DLL-test/mod/dsound.rs` |
| Black Ops III | Reproduces every constant in `experiments/BO3-DLL-test/mod/hid.rs` |
| Advanced Warfare | Same time stamp, image size and areas as `games/AW/ratio/hid.rs`. The sample list differs, because that source has 5 samples picked by hand and the profiler picks 12. All 5 match the EXE. |
| Ghosts | Same layout as this game: readable data, encrypted code. Finds the single 16:9 value at `0x6C43C0` in the original EXE. It has no 64:27, so this DLL would not fit it. |

## Files

- `profile.py`: reads an EXE, reports on it and writes `mod/profile.rs`.
- `mod/profile.rs`: the only place for constants of one game version. Written by `profile.py`.
- `mod/hid.rs`, `mod/build.ps1`: the DLL. Uses Rust, like `games/AW/ratio`.
- `MWR-DLL-test.cs`, `build.ps1`: the installer. `build.ps1` also builds the DLL, so both always use the same profile. It uses a generated copy of `shared/Menu.cs`. The shared file is unchanged.
- `test/all.ps1`: builds the stand-in and runs all three test scripts at the same time, in a little over two minutes. `-Fast` leaves out the two cases that wait for the DLL to give up. No window is shown. Only `-Real` needs the game's EXE.
