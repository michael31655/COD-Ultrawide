# Infinite Warfare (2016) HUD fix

**Status, December 26, 2026:** version 1.0 is confirmed by the player in a short test. The source here is version 1.1, the same fix without the F9 key. The player confirmed that it starts and looks normal. A full playthrough is still to come. It corrects the stretched objective marker and crosshair. All findings, the ban risk and the next steps are in [docs/IW.md](../../docs/IW.md). This page only describes the build. Made for Steam build 2715288.

| Build | What it does | Result |
|---|---|---|
| 1 | Sets the stored 16:9 value to 32:9 at the start | **Do not use.** It broke the main menu on December 26, 2026. |
| 2 | Changes nothing until **F9** is pressed, which switches that value | Never run in the game. Replaced by build 3. |
| 3 | Corrects two of the game's four screen layouts. **F9** switches that off and on. | Confirmed by the player on December 26, 2026. Installer SHA-256 `4B9057D8...`, mod file `12B9EF73...`. |
| 1.0 | The mod file of build 3, unchanged. The installer window has no "test" wording and no list of ratios. | Installer SHA-256 `A29DBBA5...`. It installs the same bytes the player tested, `3CA4BC22...`. Source in commit `681cf47`. |
| 1.1 | The same fix, always on. The F9 key is gone and no key is read. | Installer SHA-256 `6CD844C8...`, mod file `0581B894...`. The source here is this build. |

**Remove the mod before playing multiplayer or Zombies.** They use the same EXE as the campaign, so it would load there too.

## What it does

| Part | Detail |
|---|---|
| File | `dsound.dll`, 64-bit, beside `iw7_ship.exe`. The game imports two functions from it, by number. `hid.dll` is not imported by this game. `dxgi.dll` stays free for ReShade. |
| Passed on | All 12 functions, with the same numbers as the Windows file. |
| Change | Five numbers in each of the first two layouts at `0x0525B1A0`, in the game's own writable data. Each is replaced only if it holds exactly the game's value for the current screen size. |
| Left alone | Game code, the stored 16:9 value, the other two layouts, and everything at 16:9. |
| Timing | Looks about once a millisecond. If the game overwrites its layouts 20 times or more in a second, it looks all the time, which keeps one processor core busy. |
| Screen size | Comes from the game's layout. The installer also writes a ratio into the file, always 32:9. It is only logged. |
| Check | EXE name, base address, time stamp and image size of Steam build 2715288. |
| Log | `COD-Ultrawide-IW.log` in the game folder, overwritten at each start. |

[PCGamingWiki](https://www.pcgamingwiki.com/wiki/Call_of_Duty:_Infinite_Warfare) lists Arxan anti-tamper for this game. If the game rejects the DLL or closes itself, stop there. Do not look for ways around the protection.

## Files

- `mod/`: DLL source and build script. Uses Rust, like `games/AW/ratio`.
- `IW-Ultrawide.cs`, `build.ps1`: the installer. It uses a generated copy of `shared/Menu.cs`. The shared file is unchanged.
- `test/run.ps1 -Stock <original EXE>`: runs the DLL in a stand-in program with the game's memory layout. None of the game's code runs.
- `test/installer.ps1 -Stock <original EXE>`: tests the installer on copies. No window is shown. The game must be closed, and do not run it together with `run.ps1`: the stand-in has the game's process name, so the installer refuses to work.
- `archive/`: builds 1 to 3, screenshots and the scripts that measured one, on the player's PC only.

**Tested on December 26, 2026:** six cases in the stand-in, including one where the program overwrites its layouts on every frame, and 33 installer checks on version 1.1.
