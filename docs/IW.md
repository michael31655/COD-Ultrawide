# Infinite Warfare (2016) at 32:9

**In release 0.5.2, December 29, 2026:** `3DD10B09`. No new fixes, `dsound.dll` is the same file as in 0.5.1. Only the installer window is new.

**Released on December 26, 2026.** The game runs at 32:9 by itself, and the 3D picture and the menus are right. Part of the mission HUD is stretched to twice its width, and the mod corrects only that. The player confirmed it in a short test at 5120 x 1440: "this is playable the hud is fixed things feel and look a bit better". **A full playthrough is still to come.**

| Version | Mod file | What it is | State |
| --- | --- | --- | --- |
| 1.0 | `3CA4BC22...` | Test build 3, byte for byte. **F9** switched the fix off and on. | Confirmed by the player |
| 1.1 | `0581B894...` before installing | The same fix, always on. No key is read, because the player does not want such keys in the mods. | Built and tested outside the game. Released on December 26, 2026. **The player confirmed on the same day that it "boots and looks normal"** |

Last updated December 26, 2026, about 1 AM Eastern.

## Known issues

- **IW-1:** nobody has said yet whether the opening movie and the movies between missions are stretched. See [next steps](#next-steps).
- Nothing else was reported in the bug report of December 26 and 27, 2026.

## What the player saw

All on December 26, 2026, on a 5120 x 1440 screen with ReShade and its add-ons in the game folder:

| Start | Mod | Result |
| --- | --- | --- |
| 00:17 and 00:20 | Test build 1 | "the menus are busted i cant even click through them". Both runs closed normally, with exit code 0. |
| 00:29 | None | First "iw is actually working without the mod at 32:9", then, in a mission, "THE HUD IS STRETCHED" |
| 00:48 | Test build 3 | "the hud is fixed". The game closed normally after about a minute and a half, exit code 0. The log shows 4 corrections, all while starting. ReShade was running next to it as `dxgi.dll`. |

Measured from the player's screenshots of the run without the mod. There is no screenshot with build 3, so the fix has not been measured in a picture.

| Part | Result |
| --- | --- |
| Objective marker, distance text and icon | **Stretched** to twice its width |
| Crosshair | **Stretched** to twice its width. Side arms 29 pixels long and 75.5 from the middle, the other two 15 long and 37.5 from the middle. |
| Compass, ammo counter, equipment, helmet lines | Right shape, inside the middle 16:9 part |
| 3D picture | Right shape. See [the 3D picture](#the-3d-picture). |

Not checked, and not mentioned by the player: the menus with build 3, hints and subtitles, the mission map, cutscenes, other screen sizes and a full playthrough.

## The cause, and what build 3 does

Read from the open game, without changing anything:

| Layout | Address | Scale across x down | Used by |
| --- | --- | --- | --- |
| 0 and 1 | `0x0525B1A0`, `0x0525B210` | 6 x 3, **stretched** | Probably the marker and the crosshair, which show the same factor of 2 |
| 2 and 3 | `0x0525B280`, `0x0525B2F0` | 3 x 3, right | Not known |

- The game gives 640 units three quarters of the screen width. That is only right at 16:9.
- These numbers were the same in the log of build 1. So the stored 16:9 value, which broke the menu, does not control them.
- The menus have the right shape while these two layouts are stretched. So the menus probably do not use them.
- **Build 3** writes the numbers of a right layout into layouts 0 and 1: five numbers each, at places 0, 4, 12, 20 and 26 of 28. A number is replaced only if it holds exactly what the game's formula gives. At 16:9 nothing changes. No code and no stored value is touched.
- **The game does not write the layouts on every frame.** With build 3 it wrote them 4 times in the first 20 seconds, and build 3 corrected them each time. In 10 seconds of constant reading after that, the stretched numbers never came back. So flicker is not expected.
- The number after layout 3, at `0x0525B35C`, changes between 0 and 3 several times a frame. It probably selects a layout. Leave it alone.

## The 3D picture

The player felt that the world was stretched too. **Measured in the picture itself, it is not.** From the screenshot of 00:45:

| Scale, in pixels | Across | Down |
| --- | --- | --- |
| Measured in the picture | about 1346, likely range 1325 to 1380 | about 1289, single holes 1140 to 1400 |
| The game's camera numbers | 1294 | 1294 |
| If the picture were stretched to twice its width | 2589 | 1294 |

- **Across:** from the tilt of 13 bars in the floor grating against the direction of the corridor. This assumes that the bars are square to the corridor.
- **Down:** from the shape of 10 holes in the right wall. This assumes that they are round.
- **Camera numbers** at `0x09AED730`, among other places: 126.4 degrees wide, 58.2 high, ratio exactly 3.5556, next to 1/5120 and 1/1440. So the scene is drawn at the full 5120 x 1440.
- **What the player probably feels:** at such a width every flat picture stretches things toward the sides, by calculation about 1.4 times halfway to the edge and 2.2 times at the edge. A lower Field of View makes it a little smaller.
- **The gun and hands:** no separate, stretched view was found in the game's numbers. They have not been measured in a picture.

The scripts are in `games/IW/archive/measure`, on the player's PC only.

## What went wrong with build 1

**Test build 1 broke the main menu.** It changed the stored 16:9 value at `0x014B7478` to 32:9 when the game started. That was right for Advanced Warfare and wrong here.

- In the player's screenshot the menu is about twice as large as it should be, so its upper half is off the screen. That fits a 1920 x 1080 menu scaled by the screen's width (2.67) instead of its height (1.33).
- **Likely reason, not proven:** the menu compares the screen with this value to choose between width and height, and picks the width when the value is 32:9.
- The game accepted the mod file. There was no crash and no sign of the protection reacting in two runs, both under three minutes.

## Evidence from the log

From the second start with build 1. The log and the screenshot are in `games/IW/archive/build1`, on the player's PC only. Addresses are offsets from the start of the EXE in memory.

| What the log shows | What it means |
| --- | --- |
| Window 5120 x 1440, stored ratio 3.555556 at `0x08B9D7C4` | The game uses the real shape of the screen. |
| Screen as the game sees it: 5120 x 1440 | Windows display scaling does not get in the way. |
| Two 16:9 values, `0x014B7478` and `0x01607F10` | Code reads the first in five places: `0x006CBA1F`, `0x006CBB7B`, `0x009E4163`, `0x00DD53A1` and `0x00DD55A5`. The second is an entry in a maths table. **Leave both alone.** |
| `0x009E4163` is right behind two functions that [iw7-mod](https://github.com/auroramod/iw7-mod) names as screen placement | What the five places do is not known. |
| Four screen layouts from `0x0525B1A0`, 112 bytes each | The first two had scale 6 by 3 and the last two 3 by 3, the same as without the mod. |
| No 21:9 or 64:27 value | There is no sign of a limit at 21:9. |

## Findings from the files

- **EXE:** `iw7_ship.exe`, 48,612,264 bytes, SHA-256 `A883EE28EE9F552C63D8ED1E352F60501B2E256D8857CA178C6DD3AAE622723B`. Steam app 292730, build 2715288. Its code and stored data are encrypted on disk, so it can only be examined while it runs. Campaign, multiplayer and Zombies share it.
- **Protection:** [PCGamingWiki](https://www.pcgamingwiki.com/wiki/Call_of_Duty:_Infinite_Warfare) lists Arxan anti-tamper. Do not work around it.
- **Mod file name:** the game imports `dsound.dll` by number, and that name worked. It does not import `hid.dll`. ReShade uses `dxgi.dll`.
- **Cutscenes, reviewed on December 26, 2026, evening. No fix built, on purpose.** The method of [Ghosts and Advanced Warfare](CUTSCENES.md) would fit: same library, same calls, and `dsound.dll` is already there to hold it. What is missing is which movies stretch at 32:9.
  - **Why not blind:** players at 21:9 reported that the opening movie has black sides already and that later ones stretch. A blind fix would make a movie that is already right half as wide.
  - **What the player should look at, with the released mod:** `europa_load`, the long movie before the first mission, and `campaignmenu`, the background of the campaign menu. Is each one stretched, or 16:9 with black sides? Then the first movie between two missions.
  - **Likely movies to fix:** 1920 x 1080, without transparency, with `_cutscene_` or `_maptrans_` in the name, such as `mars_maptrans_cutscene_crash_site`, `pearl_maptrans_cutscene_admiral_office` and `sc_prisoner_cutscene_new_plan`, and `europa_load` if it stretches. Movies with transparency, the `_hud_` and `_pip_` ones, lie over the picture and need their own look. `sc_moon_cutscene_take_charge`, `sc_titan_cutscene_omar_convo` and `sc_rogue_maptrans_cutscene_rescued` have transparency too.
  - **For the build:** import slots from the image base: BinkGetFrameBuffersInfo `0xB2B3A40`, BinkRegisterFrameBuffers `0xB2B3A48`, BinkClose `0xB2B3A20`, BinkDoFrame `0xB2B3A50`, BinkGoto `0xB2B3A70`, BinkOpen `0xB2B3A38`. Buffer list: three frames of four planes of 16 bytes, pointer first. In `shared/movies.rs` that is `FRAMES` 3, `PLANES` 4 and the `Plane` of Advanced Warfare. The function `story_in_memory` must not be used as it is, because every movie here has 50 or more sound tracks. The movies start with `KB2j`.

## Public sources

- A [2016 player at 3440 x 1440](https://steamcommunity.com/app/292730/discussions/0/276237094313014839/) described a stretched HUD and stretched prerecorded cutscenes, with real-time scenes right.
- [WSGF](https://www.wsgf.org/dr/call-duty-infinite-warfare) rates the HUD as fine but says some mission map information cannot be read.

The mission map and cutscenes are the likeliest places for more problems.

## Ban risk of any mod

[Activision's policy for this game](https://support.activision.com/call-of-duty--infinite-warfare/articles/call-of-duty-infinite-warfare-security-enforcement-policy) bans software that deliberately changes game data on disk or in memory. The listed penalty is a permanent online suspension and an account wipe. The page is written around online play and does not say whether the campaign is exempt. Because all modes share one EXE, a mod file would also load in multiplayer and Zombies. Remove any mod before playing them.

## Next steps

1. Done on December 26: the player started version 1.1 and it looks normal.
2. The player plays the campaign and says when they finish.
3. **Something looks wrong:** compare with **Remove mod**. If a menu is only wrong with the mod, correct the layouts only in missions.
4. **Marker or crosshair flickers:** read `COD-Ultrawide-IW.log`. `The game overwrites its layouts` means that the correction must run at a fixed point in the frame, as in [Black Ops](BO1.md).
5. Along the way, check hints, subtitles, the mission map, cutscenes and the gun.

The source, build steps and tests are in [games/IW](../games/IW/NOTES.md).

## Notes on the code

- **Export numbers:** the game imports `dsound.dll` by number. The list in `forward!` in `mod/dsound.rs`, `$names` in `mod/build.ps1` and the numbers of the Windows file must all have the same order.
- **Layout at `LAYOUTS`, 28 numbers each:** 0 and 1 are the scale across and down, 4 and 5 are 1 divided by those, 8 and 9 the screen size, 12 and 20 the screen width in HUD units, 26 the left edge of the 640-unit area in pixels. `plan` changes 0, 4, 12, 20 and 26.
- **`VIDCONFIG`, `0x08B9D7A8`,** holds the renderer's scene size, window size and ratios. It is only logged.
- **`Logged` in `IW-Ultrawide.cs`** is always 32:9, on any screen. The mod only logs it. It stays fixed so that every install is the exact file that was tested in the game.
