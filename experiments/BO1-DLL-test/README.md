# Black Ops (2010) DLL test build

Test build, source only. Not released, not part of `build.ps1` or `release.ps1`, and not yet run in the game. Do not offer it as a download until the player has tested it.

## Why

The HUD test patch edited program code in `BlackOps.exe`, and the game closed itself with exit code `0x8000DEAD` when the player died. This build changes no code, in the file or in memory. It changes stored numbers only, from a DLL the game loads itself, and `BlackOps.exe` stays original and signed.

If the game still closes itself with this build, stop there. Do not look for ways around the copy protection.

## What it does

| Part | Detail |
|---|---|
| File | `XINPUT1_3.dll`, 32-bit, beside `BlackOps.exe`. The game imports ordinals 2, 3 and 4 from it. Not a Windows KnownDLL, so the game folder is searched first. |
| Controllers | All 11 real XInput functions are passed to the copy in Windows, loaded by full path on first use. |
| Ratio | The float at VA `0xB613CC` (16:9) is replaced while the DLL loads, before the game's first instruction. The page is made read-only again. |
| HUD | The 16 edge floats of the placement record at `0xC78DA0` are moved in by 2.5% of the screen height, 36 pixels at 1440. |
| Log | `COD-Ultrawide-BO1.log` in the game folder. Overwritten at each start. The last line is `The game closed.` unless Windows killed the process. |

The compass, ammo, script text such as "Hold SPACE to skip", menus and off-screen waypoint arrows use this record. Full-screen drawing uses the record at `0xC78E18`, which is never changed.

**Trigger:** the game calls `XInputGetState` once a frame on its main thread, with or without a controller. A second check runs every 8 ms for loading screens and when the window is not in front. After a level load one frame can show the old position.

**Guard:** nothing is written unless the renderer is running, `0xC78E18` fits the current screen size and every field that is not an edge is identical in both records. The game swaps other records in for a moment while drawing, and this check skips them. Edges are corrected whatever they hold, so a write that crosses a resolution change is put right on the next call. If nothing has been moved 10 seconds after the renderer starts, the log lists both records.

**Not moved:** version text, console, FPS text and sign-in lines use other records and stay at the screen edge. The retired HUD test patch moved those too.

**Other programs:** the DLL checks the EXE's base address, time stamp and image size. In anything else, including multiplayer, it only passes calls on.

## Files

- `mod/`: DLL source and its build script. Uses MSYS2 `mingw64` GCC with `-m32`. Repeat builds are identical.
- `BO1-DLL-test.cs`, `build.ps1`: the installer. It uses a generated copy of `shared/Menu.cs`. The shared file is unchanged.
- `test/run.ps1 -Stock <original EXE>`: runs the DLL in a stand-in program with the game's memory layout and its real HUD function. No game startup, Steam or graphics code runs.
- `test/installer.ps1 -Stock <original EXE>`: tests the installer on copies, without a window.
- `popups.md`: off-center prompts found in every mission.

## Off-center pop-ups

This build does not fix them. Centered text does not use the HUD edges.

- Five prompts in Hue City are far to the left at 32:9: plant explosives, get to the boat, its countdown, target too close and target is friendly. Their positions are fixed numbers in the mission scripts.
- No prompt with a wrong offset to the right was found in Cuba or before it. The nearest match to the player's description is the "Press SPACE to" climb hint, which centers the text and its icon as a group, so the icon sits to the right.
- A fix for Hue City means editing the mission scripts in the game's `.ff` files, or finding the positions in memory while the mission runs. Ask the player for a screenshot or the wording first.
