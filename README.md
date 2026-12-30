# Call of Duty Ultrawide Fixes | 21:9 & 32:9 | COD4, MW2, MW3, Black Ops & More

The older Call of Duty games were made for normal 16:9 screens. On an ultrawide monitor, the picture or the on-screen display (HUD) comes out wrong. These small mods fix that in 13 campaigns.

**How it works:** download the file for your game, run it in the game's folder and choose your screen size. One click undoes it.

- **Campaign only,** on 64-bit Windows with the Steam version of the game.
- **Work in progress.** The main fix works in all 13 games, but many were only tested briefly.
- **Tested on one screen size:** 5120 x 1440 (32:9). [Other sizes](#supported-screens) are included but untested.

## Choose your game

> [!WARNING]
> **Remove the mod before you play multiplayer or Zombies.** Many of these games would load it there too. In Black Ops III and Infinite Warfare **it could get you banned**. The patcher does not warn you about this.

| Game | Version 0.5.2 | Tested so far |
| --- | --- | --- |
| Call of Duty (2003) | [Download](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/COD1-Ultrawide-patcher.exe) | :yellow_circle: Short tests |
| United Offensive (2004) | [Download](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/UO-Ultrawide-patcher.exe) | :yellow_circle: Short tests |
| Call of Duty 2 (2005) | [Download](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/COD2-Ultrawide-patcher.exe) | :yellow_circle: Short tests |
| Call of Duty 4: Modern Warfare (2007) | [Download](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/COD4-Ultrawide-patcher.exe) | :yellow_circle: Short tests, [can crash](#known-issues) |
| World at War (2008) | [Download](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/WaW-Ultrawide-patcher.exe) | :yellow_circle: Short tests |
| Modern Warfare 2 (2009) | [Download](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/MW2-Ultrawide-patcher.exe) | :white_check_mark: Full campaign |
| Black Ops (2010) | [Download](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/BO1-Ultrawide-patcher.exe) | :white_check_mark: Full campaign |
| Modern Warfare 3 (2011) | [Download](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/MW3-Ultrawide-patcher.exe) | :white_check_mark: Full campaign |
| Black Ops II (2012) | [Download](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/BO2-Ultrawide-patcher.exe) | :white_check_mark: Full campaign, [some bugs](#known-issues) |
| Ghosts (2013) | [Download](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/Ghosts-Ultrawide-patcher.exe) | :white_check_mark: Full campaign, [some bugs](#known-issues) |
| Advanced Warfare (2014) | [Download](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/AW-Ultrawide-patcher.exe) | :yellow_circle: Part of the campaign, [some bugs](#known-issues) |
| Black Ops III (2015) | [Download](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/BO3-Ultrawide-patcher.exe) | :yellow_circle: Part of the first mission, the least finished mod |
| Infinite Warfare (2016) | [Download](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/IW-Ultrawide-patcher.exe) | :yellow_circle: Short tests |

- :white_check_mark: Played from start to finish, but not always with the version you download now. Smaller bugs may remain.
- :yellow_circle: Later missions may have problems that nobody has seen yet.

The [release notes](https://github.com/michael31655/COD-Ultrawide/releases/latest) say what is new and how each fix was tested.

## Installation

1. Close the game.
2. In Steam, right-click the game and choose **Manage** > **Browse local files**.
3. Move the download into the folder that opens, and run it there.
4. Choose your resolution and click **Apply patch** or **Install mod**.
5. Start the campaign at your monitor's native resolution, with the aspect ratio on **Auto**. If the picture looks stretched, try **16:9**.

![The Modern Warfare 2 patcher with a resolution list, an FOV slider and an Apply patch button](games/MW2/MW2-Ultrawide.png)

**These games need a little more:**

- **Call of Duty (2003), United Offensive and Call of Duty 2:** leave the Steam launch options empty.
- **Call of Duty 2:** if the game offers **Safe Mode** or **optimal settings**, choose **No**.
- **Black Ops III:** start the game once before you install. The patcher sets **Field of View** to 120, which looks like about 74 with the mod.
- **Advanced Warfare:** if it stutters, you can try the optional button **Apply fixes for high vram GPUs**. It can be undone.
- **Black Ops III and Infinite Warfare with ReShade:** ReShade's file must be named `dxgi.dll`.

## Switch or undo

Close the game and open the patcher in the game folder again.

- **Undo:** click **Restore original** or **Remove mod**.
- **Change the resolution:** choose another one and click the button on the right.
- **Update:** put the new patcher in the game folder and click **Update patch** or **Update mod**.

Keep the `.bak` files in the game folder. The patcher needs them to undo its changes.

<details>
<summary><b>Undo by hand, if the patcher won't open</b></summary>

1. Close the game.
2. Delete the added file.
3. If there is a backup, delete the edited file and take `.bak` off the backup's name.
4. In Black Ops III, set **Field of View** back in the game.

| Game | Added file | Backup of the edited file |
| --- | --- | --- |
| Call of Duty (2003) | | `cgamex86.dll.bak`, `uix86.dll.bak` |
| United Offensive | | `uo_cgamex86.dll.bak`, `uo_uix86.dll.bak` |
| Call of Duty 2 | | `gfx_d3d_x86_s.dll.bak` |
| Call of Duty 4 | `ddraw.dll` | `iw3sp.exe.bak` |
| World at War | `faultrep.dll` | |
| Modern Warfare 2 | | `iw4sp.exe.bak` |
| Black Ops | `XINPUT1_3.dll` | |
| Modern Warfare 3 | | `iw5sp.exe.bak` |
| Black Ops II | `faultrep.dll` | |
| Ghosts | `hid.dll` | `iw6sp64_ship.exe.bak` |
| Advanced Warfare | `hid.dll` | |
| Black Ops III | `d3d11.dll` | |
| Infinite Warfare | `dsound.dll` | |

If a backup is missing or damaged, use **Verify integrity of game files** in Steam. This may replace other mods.

</details>

## FOV slider

Ten games have a field of view slider from 65 to 105. It changes nothing until you move it. Black Ops II, Black Ops III and Infinite Warfare don't have it.

- **Worked in short tests:** Call of Duty (2003), United Offensive, Call of Duty 2, Call of Duty 4 and World at War.
- **Not confirmed yet:** Modern Warfare 2, Modern Warfare 3, Black Ops, Ghosts and Advanced Warfare.
- **Not checked in any game:** aiming, scopes, vehicles and cutscenes.

In Call of Duty (2003) and United Offensive, start a mission once before you use the slider. In Modern Warfare 2 and 3, a new value should count from the next mission. If something looks wrong, move the slider back to the game's own value and apply it.

## Known issues

**Fix not confirmed** means that version 0.5.2 includes a fix, but nobody has seen it work in the game yet.

- **Call of Duty (2003) and United Offensive:** a few rare messages may be stretched.
- **Call of Duty 4:** crashed during missions in earlier tests, and only short tests were made since. Pressing F12, the Steam screenshot key, in a mission can still crash it.
- **Black Ops:** a couple of movies have bright white sides.
- **Black Ops II:** a slightly tinted box in the middle of the screen in modern-day missions, white sides beside some movies, and stretched credits. **Fix not confirmed.**
- **Ghosts:** a stretched main menu picture, stretched edges on the space helmet, and a 16:9 box in the ending. **Fix not confirmed.**
- **Advanced Warfare:** stretched menus, pop-up messages, turret HUD and Fullscreen picture. The upgrade screen is out of place and the mouse does not match it. A 16:9 box with the homing launcher and the healing effect. **Fix not confirmed.** Borderless menus can also be zoomed in too far, and there is some stutter.
- **Black Ops III:** objective icons may jump around, and fire, smoke and dust may not stay in place. **Fix not confirmed.** Some lights and details only appear up close.
- **Cutscenes:** mostly unchecked in the first three games and Black Ops III, and not checked at all in Infinite Warfare.

Found something else, or have another screen size? [Open an issue](https://github.com/michael31655/COD-Ultrawide/issues) with the game, your resolution and what you saw.

## Supported screens

| Shape | Resolutions |
| --- | --- |
| 32:9 | **5120 x 1440 (tested)**, 3840 x 1080, 7680 x 2160 |
| 32:10 | 3840 x 1200, 5120 x 1600 |
| 24:10 | 3840 x 1600 |
| 21:9 | 2560 x 1080, 3440 x 1440, 5120 x 2160 |

## What the patchers do to your PC

- **Game files:** they edit or add a few files in the game folder. Edited files are backed up first. If another mod already uses the same file name, the patcher stops.
- **Settings:** the first three games get your resolution. Call of Duty (2003) and United Offensive also turn off Windows display scaling for the game if yours is above 100%. Black Ops III gets a new Field of View. Advanced Warfare may get your screen size for Fullscreen.
- **Internet:** nothing goes online. Some mods write a small log in the game folder, which stays on your PC.
- **Windows warning:** the patchers are not signed, so Windows may warn you about an unknown publisher. Download them only from this page. You can [compare the checksum](docs/CHECKSUMS.md), and all source code is here.

They are made for the Steam versions of the games. With other versions they may not work, or change the wrong value.

## For developers

How each fix works is in the [game notes](docs). To build and test, see the [maintainer guide](HANDOFF.md).

## License

This project's code is under the [GNU General Public License v3.0](LICENSE). The games and their files belong to Activision and are not part of it.
