# Call of Duty Ultrawide Fixes | 21:9 & 32:9 | COD4, MW2, MW3, Black Ops & More

The older Call of Duty games were made for normal 16:9 screens. On an ultrawide monitor, the picture or the on-screen display (HUD) comes out wrong. These small mods fix that in 13 campaigns.

**How it works:** download the file for your game, run it in the game's folder and choose your screen size. One click undoes it.

- **Campaign only,** on 64-bit Windows with the Steam version of the game.
- **Work in progress.** The main fix works in all 13 games, but many were only tested briefly.
- **Tested on one screen size:** 5120 x 1440 (32:9). [Other sizes](#supported-screens) are included but untested.

## Choose your game

> [!WARNING]
> **Remove the mod before you play multiplayer or Zombies.** Many of these games would load it there too. In Black Ops III and Infinite Warfare **it could get you banned**. The patcher does not warn you about this.

Click a game to download its mod. Every game still has bugs or parts that nobody has checked, so look at the list first.

The number after each name is the Steam build of the game that the mod was tested with.

| Game and Steam build | Known problems in version 0.5.2 |
| --- | --- |
| [Call of Duty (2003)](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/COD1-Ultrawide-patcher.exe) `60145` | A few rare messages may be stretched. Later cutscenes not checked. |
| [United Offensive (2004)](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/UO-Ultrawide-patcher.exe) `1024` | A few rare messages may be stretched. Later cutscenes not checked. |
| [Call of Duty 2 (2005)](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/COD2-Ultrawide-patcher.exe) `76657` | Nothing found in short tests. Later cutscenes not checked. |
| [Call of Duty 4: Modern Warfare (2007)](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/COD4-Ultrawide-patcher.exe) `2737681` | **Can crash** when you press F12 (Steam screenshot) in a mission. Gas mask and Javelin views stop short of the screen edges. |
| [World at War (2008)](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/WaW-Ultrawide-patcher.exe) `252004` | Main menu smoke and the black bars in menus stop short of the screen edges. |
| [Modern Warfare 2 (2009)](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/MW2-Ultrawide-patcher.exe) `25374375` | Main menu, gas mask and Javelin views stop short of the screen edges. |
| [Black Ops (2010)](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/BO1-Ultrawide-patcher.exe) `87954` | White sides beside a couple of cutscenes. |
| [Modern Warfare 3 (2011)](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/MW3-Ultrawide-patcher.exe) `24615914` | Main menu and Javelin view stop short of the screen edges. |
| [Black Ops II (2012)](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/BO2-Ultrawide-patcher.exe) `26246181` | Tinted box in the middle of the screen in modern-day missions\*. White sides beside some cutscenes\*. Stretched credits\*. |
| [Ghosts (2013)](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/Ghosts-Ultrawide-patcher.exe) `24723416` | Stretched main menu and space helmet\*. Dark box in the middle of the screen in the ending\*. |
| [Advanced Warfare (2014)](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/AW-Ultrawide-patcher.exe) `24781812` | Stretched menus, pop-ups and turret view\*. Upgrade screen out of place\*. Box in the middle of the screen with the homing launcher and healing effect\*. Stretched picture in Fullscreen\*. Borderless menus zoomed in too far. Stutter, and it can get slower over time. |
| [Black Ops III (2015)](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/BO3-Ultrawide-patcher.exe) `24784313` | **The least finished.** Icons jump around\*. Fire, smoke and dust move out of place\*. Some lights and details only appear up close. Most of the campaign not checked. |
| [Infinite Warfare (2016)](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/IW-Ultrawide-patcher.exe) `2715288` | Nothing found in short tests. Cutscenes not checked. |

\* A fix is included, but nobody has seen it work in the game yet.

A short list doesn't mean a better mod. Only Modern Warfare 2, Black Ops, Modern Warfare 3, Black Ops II and Ghosts were played through to the end, so the other games probably have more bugs than we know.

**Found a bug, or have another screen size?** [Open an issue](https://github.com/michael31655/COD-Ultrawide/issues) with the game, your resolution and what you saw. For what is new, see the [release notes](https://github.com/michael31655/COD-Ultrawide/releases/latest).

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

How each fix works is in the [game notes](docs). To build and test, see the [maintainer guide](AGENTS.md).

## License

This project's code is under the [GNU General Public License v3.0](LICENSE). The games and their files belong to Activision and are not part of it.
