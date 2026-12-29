# Call of Duty Ultrawide Fixes | 21:9 & 32:9 | COD4, MW2, MW3, Black Ops & More

Play classic Call of Duty campaigns on ultrawide monitors. The fixes are built for 21:9 to 32:9, but **only 32:9 at 5120 x 1440 has been tested in the games**. See [presets](#presets).

**64-bit Windows, campaign only.** No support for multiplayer or Zombies.

**Current version: 0.5.1.** This is work in progress. The main fix was seen working in every game, but in many of them only in short tests.

## Choose your game

Each download is one EXE. Nothing to unpack.

> [!WARNING]
> **Remove the mod before you play online.** This goes for multiplayer in Call of Duty 4, Black Ops, Black Ops II, Advanced Warfare, Black Ops III and Infinite Warfare, and for Zombies in Black Ops II, Black Ops III and Infinite Warfare. The last two use one EXE for everything, so the mod would load online too and **could get you banned**.

| Game | Download | Single-player EXE | Tested in the game | Full campaign Tested | Cutscenes |
| --- | --- | --- | --- | :---: | --- |
| Call of Duty (2003) | [COD1-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/COD1-Ultrawide-patcher.exe) | `CoDSP.exe` | Short tests, Steam build 60145 | :white_large_square: | Intro movies right, later ones not checked |
| Call of Duty: United Offensive (2004) | [UO-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/UO-Ultrawide-patcher.exe) | `CoDUOSP.exe` | Short tests, Steam build 1024 | :white_large_square: | Intro movies right, later ones not checked |
| Call of Duty 2 (2005) | [COD2-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/COD2-Ultrawide-patcher.exe) | `CoD2SP_s.exe` | Short tests, Steam build 76657 | :white_large_square: | Intro movies right, later ones not checked |
| Call of Duty 4: Modern Warfare (2007) | [COD4-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/COD4-Ultrawide-patcher.exe) | `iw3sp.exe` | Short tests, Steam build 2737681. **Can crash**, see [known issues](#known-issues) | :white_large_square: | Right so far |
| World at War (2008) | [WaW-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/WaW-Ultrawide-patcher.exe) | `CoDWaW.exe` | Short tests, Steam build 252004 | :white_large_square: | Right so far |
| Modern Warfare 2 (2009) | [MW2-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/MW2-Ultrawide-patcher.exe) | `iw4sp.exe` | Full campaign, Steam build 25374375 | :ballot_box_with_check: | Right so far |
| Black Ops (2010) | [BO1-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/BO1-Ultrawide-patcher.exe) | `BlackOps.exe` | Full campaign, Steam build 87954 | :ballot_box_with_check: | Mostly right, a couple have bright white sides |
| Modern Warfare 3 (2011) | [MW3-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/MW3-Ultrawide-patcher.exe) | `iw5sp.exe` | Full campaign, Steam build 24615914 | :ballot_box_with_check: | Right so far |
| Black Ops II (2012) | [BO2-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/BO2-Ultrawide-patcher.exe) | `t6sp.exe` | Full campaign, Steam build 26246181. Bugs remain | :ballot_box_with_check: | Mostly right, some have white sides. Credits stretched |
| Ghosts (2013) | [Ghosts-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/Ghosts-Ultrawide-patcher.exe) | `iw6sp64_ship.exe` | Full campaign, Steam build 24723416. Bugs remain | :ballot_box_with_check: | Movies stretched |
| Advanced Warfare (2014) | [AW-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/AW-Ultrawide-patcher.exe) | `s1_sp64_ship.exe` | Part of the campaign, Steam build 24781812. Many bugs remain | :white_large_square: | Movies stretched |
| Black Ops III (2015) | [BO3-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/BO3-Ultrawide-patcher.exe) | `BlackOps3.exe` (shared) | Menus, safehouse and part of the first mission, Steam build 24784313. The least finished mod here. **Ban risk online** | :white_large_square: | One scene right, the rest not checked |
| Infinite Warfare (2016) | [IW-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/IW-Ultrawide-patcher.exe) | `iw7_ship.exe` (shared) | Short tests of the HUD fix, Steam build 2715288. **Ban risk online** | :white_large_square: | Not checked |

- **Tested in the game:** how far the fix was tried. After short tests only, later missions may have problems nobody has seen yet.
- **Full campaign Tested:** played from start to finish, not always with the exact version you download now. Some bugs may remain, but nothing major that stops your progress. Bug reports are still welcome.
- **Cutscenes:** how the ones seen so far look. "Right" means their original shape.

### Known issues

- **Call of Duty (2003) and United Offensive:** a few rare messages may be stretched.
- **Call of Duty 4:** can crash during missions, seen in testing. Pressing F12, the Steam screenshot key, in a mission can crash it too. No fix is confirmed yet.
- **Black Ops:** the "Press Any Key" screen is stretched.
- **Black Ops II:** the level shows at both sides of the start screen. Modern-day missions have a slightly tinted 16:9 box in the middle.
- **Ghosts:** the main menu picture and the edges of the helmet in space are stretched. Water scenes and the ending show a 16:9 box. ReShade can break the picture.
- **Advanced Warfare:** menu backgrounds, pop-up messages and the turret HUD are stretched. The upgrade screen is out of place and the mouse does not match it. The homing launcher shows a 16:9 box. Fullscreen can look stretched, borderless menus can be zoomed in too far, and there is some stutter.
- **Black Ops III:** objective icons may jump around, and fire, smoke and dust may not stay in place. Fixes for both are included but not confirmed in the game. Some lights and details only appear up close.

No entry means that nothing has been reported, not that the game is free of bugs. Found something? [Open an issue](https://github.com/michael31655/COD-Ultrawide/issues).

## Installation

1. Close the game. In Steam, right-click it and choose **Manage** > **Browse local files**.
2. Put the patcher in that folder, beside the EXE named in the table, and run it.
3. Select your [resolution](#presets) and click **Apply patch** or **Install mod**.
4. Start the campaign at your monitor's native resolution, with the aspect ratio on **Auto**. If the picture looks stretched, try **16:9**.

## EXE patchers and DLL mods

| | EXE patcher | DLL mod |
| --- | --- | --- |
| Games | Call of Duty 4, Modern Warfare 2, Modern Warfare 3, Ghosts | World at War, Black Ops, Black Ops II, Advanced Warfare, Black Ops III, Infinite Warfare |
| What it does | Edits the single-player EXE. Call of Duty 4 also gets `ddraw.dll`. | Adds one DLL file. The game EXE stays original. |
| To install | **Apply patch** | **Install mod** |
| To switch ratio | Choose another preset and click **Apply patch** | Choose another preset and click **Change ratio**. Black Ops III and Infinite Warfare do it by themselves. |
| To undo | **Restore original** | **Remove mod** |

| EXE patcher (Modern Warfare 2) | DLL mod (Black Ops) |
| --- | --- |
| ![Modern Warfare 2 patcher with 32:9 applied, the backup verified and a Restore original button](games/MW2/MW2-Ultrawide.png) | ![Black Ops patcher with 32:9 selected, XINPUT1_3.dll installed and a Remove mod button](games/BO1/BO1-Ultrawide.png) |

If another mod already uses the DLL's filename, the patcher stops and changes nothing.

| Game | File added | Good to know |
| --- | --- | --- |
| World at War | `faultrep.dll` | Works with ReShade. |
| Black Ops | `XINPUT1_3.dll` | Also moves the HUD in slightly from the screen edges. |
| Black Ops II | `faultrep.dll` | Cutscenes between missions play whole. Some have white sides instead of black. |
| Advanced Warfare | `hid.dll` | Keep the aspect ratio on **Auto**. The menu has no 32:9 option. |
| Black Ops III | `d3d11.dll` | See [below](#black-ops-iii). |
| Infinite Warfare | `dsound.dll` | Fixes only the HUD, because the game fills the screen by itself. Works next to ReShade if its file is named `dxgi.dll`. |

**Call of Duty 4:** click **Restore original** before you play multiplayer, because it would load `ddraw.dll` too.

**Modern Warfare 3** includes a HUD fix. If you have an older patch installed, click **Apply HUD fix**.

### Black Ops III

- **Start the game once before you install.** The patcher sets **Field of View** to 120, which looks like about 74 with the mod. **Remove mod** puts your old value back.
- **ReShade** works next to the mod if its file is named `dxgi.dll`, not `d3d11.dll`.

### First three games

These patchers edit the game's own DLL files and set the resolution for you. Leave the Steam launch options empty.

| Game | Put the patcher beside | To install | To switch size | To undo |
| --- | --- | --- | --- | --- |
| Call of Duty (2003) | `CoDSP.exe` | **Install mod** | **Change preset** | **Remove mod** |
| United Offensive | `CoDUOSP.exe`, in the same folder | **Install mod** | **Change preset** | **Remove mod** |
| Call of Duty 2 | `CoD2SP_s.exe` | **Apply patch** | Choose another preset and click **Apply patch** | **Restore original** |

If Call of Duty 2 offers **Safe Mode** or **optimal settings**, choose **No**.

## What the patchers do to your PC

- **Game files:** an EXE patcher saves a checked backup before its first change. In Call of Duty 4 it also adds one file. A DLL mod adds one file and leaves the game's own files alone. The patchers for the first three games back up the DLL and settings files they edit.
- **Settings:** the first three games get your resolution. Call of Duty (2003) and United Offensive also turn off Windows display scaling for their EXE if yours is above 100%. Black Ops III gets a new Field of View.
- **Undo:** one button puts everything back, see [Switch or undo](#switch-or-undo).
- **Internet:** nothing in the patchers or mods goes online.
- **Log:** some mods write a small `COD-Ultrawide-...log` in the game folder. It holds no name, account or folder path and stays on your PC.
- **Windows warning:** the patchers are not signed, so Windows may warn about an unknown publisher. Download only from this page. You can [compare the checksum](docs/CHECKSUMS.md), and all source code is here.
- **"Test" or "Experimental" in the window:** Black Ops II and World at War still say that. They are the right files.

## Presets

Match your exact resolution. For **5120 x 1440**, choose **32:9**.

| Display family | Resolutions | Tested in the games |
| --- | --- | --- |
| 32:9 | 5120 x 1440 | **Yes** |
| 32:9 | 3840 x 1080, 7680 x 2160 | No, only the same ratio at 5120 x 1440 |
| 32:10 | 3840 x 1200, 5120 x 1600 | No |
| 24:10 | 3840 x 1600 | No |
| 21:9 | 3440 x 1440 | No |
| 21:9 | 2560 x 1080, 5120 x 2160 | No |

**Have another screen?** Please [open an issue](https://github.com/michael31655/COD-Ultrawide/issues) with the game, your resolution and what you saw. A size is marked as tested once someone confirms it.

## Switch or undo

Close the game, open the patcher again and use the buttons listed above. Keep the backup files where they are.

| Game | Backup in the game folder |
| --- | --- |
| Call of Duty (2003) | `cgamex86.dll.bak`, `uix86.dll.bak` |
| United Offensive | `uo_cgamex86.dll.bak`, `uo_uix86.dll.bak` |
| Call of Duty 2 | `gfx_d3d_x86_s.dll.bak` |
| Call of Duty 4 | `iw3sp.exe.bak` |
| Modern Warfare 2 | `iw4sp.exe.bak` |
| Modern Warfare 3 | `iw5sp.exe.bak` |
| Ghosts | `iw6sp64_ship.exe.bak` |
| All DLL mods | None needed. The game EXE stays original. |

- **Updating?** Open the new patcher and click its install or update button. Leave older backup files in place.
- **Patcher won't open?** Close the game. If the table above names a backup, delete the edited file and take `.bak` off the backup's name. For a DLL mod, delete the added file. In Call of Duty 4, also delete `ddraw.dll`. In Black Ops III, also set **Field of View** back in the game.
- **Backup missing or damaged?** Use Steam's **Verify integrity of game files**. This may replace other mods.
- **Different game version?** The patchers are made for the Steam builds in the table. Call of Duty 4 and World at War may show a warning on other versions and then change the wrong value.

## For developers

How each fix works is in the [game notes](docs). To build and test, see the [maintainer guide](HANDOFF.md).

## License

This project's code is under the [GNU General Public License v3.0](LICENSE). The games and their files belong to Activision and are not part of it.
