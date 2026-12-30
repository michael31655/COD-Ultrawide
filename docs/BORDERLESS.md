# Borderless fullscreen

Box **Borderless fullscreen** at the top right of eleven installers, asked for by the player on 2026-12-29. TESTED on copies only, no game SEEN with it. It starts at what the game has now; nothing changes until the player ticks or unticks it and clicks the button. BO2 and IW have no box: both have the choice in their own video menu, in binary files we do not touch.

Code: `shared/WindowMode.cs` (settings, giving back), `shared/Scaling.cs` (Windows scaling entry), `shared/borderless.h`.

## What it changes
| Game | Settings file | On | Frame taken off by |
| --- | --- | --- | --- |
| COD1 | `Main\config.cfg` | `r_fullscreen 0` | the mod in the menu DLL |
| UO | `uo\uoconfig.cfg` | `r_fullscreen 0` | the mod in the menu DLL |
| COD2 | `main\players\<profile>\config.cfg` | `r_fullscreen 0`, place 0, 0 | window style `0x80000000` instead of `0x00C80000` at file `0x12B17` of `gfx_d3d_x86_s.dll` |
| COD4 | `players\profiles\<profile>\config.cfg` | `r_fullscreen 0`, place 0, 0 | `ddraw.dll`, `shared/borderless.h` |
| WaW | `%LOCALAPPDATA%\Activision\CoDWaW\players\profiles\<profile>\config.cfg` | `r_fullscreen 0`, place 0, 0 | `faultrep.dll`, `shared/borderless.h` |
| BO1 | `players\config.cfg` | `r_fullscreen 0`, place 0, 0 | `XINPUT1_3.dll`, `shared/borderless.h` |
| MW2 | `players\config.cfg` | `r_displayMode "windowed (no border)"`, place 0, 0 | the game |
| MW3, Ghosts | `players2\config.cfg` | `r_displayMode "windowed (no border)"`, place 0, 0 | the game |
| AW | `players2\config.cfg` | `r_fullscreen 1`, `r_fullscreenWindow 1` | the game |
| BO3 | `players\config.ini` | `FullScreenMode 2` | the game |

- "Place 0, 0" is `vid_xpos` and `vid_ypos`. The resolution is set to that of the main screen. COD1, UO and COD2 keep the size chosen in the list, so there the box is open only for this screen's size.
- **Display scaling above 100%:** Windows would enlarge the window past the screen. MW2, MW3, Ghosts, AW, COD2: the installer adds `HIGHDPIAWARE` for the campaign EXE, for this Windows user, and says so. COD1 and UO already did for every size. COD4, WaW, BO1: the mod file does it at run time. BO3: nothing.
- `borderless.h` works only when `COD-Ultrawide-Borderless.txt` is beside the game, and leaves a window smaller than 90% of the screen alone.

## How it is given back
Former values: `COD-Ultrawide-Borderless.txt` in the game folder (COD2 `COD-Ultrawide-COD2.txt`, COD1 and UO their own `.settings` file). Unticking or removing the mod puts back every line that still has our value; a line changed later by the player or the game is kept.

| If | Then |
| --- | --- |
| No settings file yet | Box off: "start the game once first". The mod installs without it |
| Settings file read-only, a link or in use | Refused before anything is written. A mod installed without the option can still be removed |
| Windows refuses the scaling entry | Everything goes back |
| Settings deleted or emptied | Box not ticked, removal works, new settings left alone |
| New profile, or fullscreen set in the game | Box not ticked. Tick again for all profiles |
| Mod file or patched EXE gone or replaced (Steam, antivirus) | Left button reads **Undo screen mode**, puts only the settings back |
| `COD-Ultrawide-Borderless.txt` deleted | COD4, WaW, BO1: a window with a frame. Tick and untick to get fullscreen back; the former size is lost |
| That file damaged | Nothing changed, the message says to move it away |
| Game folder moved, scaling entry missing | Box not ticked, or COD2 offers **Set resolution**. Either sets it again |
| Another screen | Old size stays. Untick, apply, tick, apply takes the new one. COD2 closes the box and offers **Set screen mode**, which goes to fullscreen |
| Another ratio or a mod update | The option stays on |

**Known limits:** the Windows entry for a moved folder's old place stays and does nothing. An installer from before this option removes the mod but leaves the screen mode; the new installer then offers **Undo screen mode**. If the EXE of COD1, UO or COD2 becomes an unknown version, their installers refuse everything, as before. In a window the brightness slider may do nothing in COD2, COD4, WaW and BO1. BO3's `config.ini` is shared with multiplayer and Zombies. Another program can cover the game or take the mouse.

## Test
`tests/test-borderless.ps1 -Game <ID> -Work <new folder> [-Bin <installers>] [-Pictures <folder>]` reads the originals from the Steam folder and never writes there. Screen, scaling and the Windows entry are stand-ins. Last run, 0 failed: COD2 30, COD4 53, WaW 50, MW2 55, BO1 48, MW3 55, Ghosts 58, AW 55, BO3 46; `games/COD1/test/installer.ps1` 137, `games/UO/test/installer.ps1` 112; `tests/test-window.ps1` 46 to 68 for each of the 13. The mod files of COD4, WaW and BO1 also ran in a stand-in on a hidden desktop at 125% scaling: with the option no frame and the screen covered, without it nothing changed.

## The player looks at
1. No frame, no strip of desktop, nothing cut off at the right or bottom.
2. Alt+Tab out and back: quick, no black screen, the mouse stays in the game.
3. Movies, loading screens and a mission look as in fullscreen.
4. Change and apply a graphics option: the frame does not come back.
5. Brightness.
6. Untick, start again: fullscreen as before.
