# Polish pass: the goals for the final 1.0

**Set by the player on December 26, 2026.** This page says what the finished version 1.0 has to do and how far each game is. The tasks are in the [to-do list](TODO.md#version-10).

## The four goals

1. **World:** the game shows the world at the ultrawide aspect ratio the player wants.
2. **HUD:** all of the HUD shows without any stretching.
3. **Cutscenes:** they show at their correct aspect ratio, with black bars. The player should never see random things that would normally be hidden at the correct aspect ratio.
4. **Menus:** the main menu and the pause menu show at the correct aspect ratio. Whether they fill 32:9 or stay at 16:9 with black bars is decided for each game by what it needs.

**A full playthrough of every game without issues still counts too.** Goal 3 replaces the older rule that cutscenes do not hold up 1.0.

## Where every game stands

Black Ops II, Ghosts and Advanced Warfare last checked on December 28, 2026, the others on December 26, 2026, against what the player reported and what is written on each game's page.

:white_check_mark: **Met** in everything the player has seen so far. :x: **Not met**, a problem is known. :white_large_square: **Not checked**, or only partly.

| Game | 1. World | 2. HUD | 3. Cutscenes | 4. Menus | Full campaign |
| --- | :---: | :---: | :---: | :---: | :---: |
| [Call of Duty (2003)](COD1-UO-COD2.md) | :white_check_mark: | :white_check_mark: | :white_large_square: | :white_large_square: | :white_large_square: |
| [United Offensive (2004)](COD1-UO-COD2.md) | :white_check_mark: | :white_check_mark: | :white_large_square: | :white_large_square: | :white_large_square: |
| [Call of Duty 2 (2005)](COD1-UO-COD2.md) | :white_check_mark: | :white_check_mark: | :white_large_square: | :white_large_square: | :white_large_square: |
| [Call of Duty 4 (2007)](COD4.md) | :white_check_mark: | :white_large_square: | :x: | :white_large_square: | :white_large_square: |
| [World at War (2008)](WaW.md) | :white_check_mark: | :white_large_square: | :x: | :white_large_square: | :white_large_square: |
| [Modern Warfare 2 (2009)](MW2.md) | :white_check_mark: | :white_large_square: | :x: | :white_large_square: | :ballot_box_with_check: |
| [Black Ops (2010)](BO1.md) | :white_check_mark: | :white_check_mark: | :white_large_square: | :x: | :ballot_box_with_check: |
| [Modern Warfare 3 (2011)](MW3.md) | :white_check_mark: | :white_check_mark: | :x: | :white_large_square: | :ballot_box_with_check: |
| [Black Ops II (2012)](BO2.md) | :white_check_mark: | :x: | :x: | :x: | :ballot_box_with_check: |
| [Ghosts (2013)](Ghosts.md) | :white_check_mark: | :x: | :white_check_mark: | :x: | :ballot_box_with_check: |
| [Advanced Warfare (2014)](AW.md) | :white_check_mark: | :x: | :x: | :x: | :white_large_square: |
| [Black Ops III (2015)](BO3.md) | :white_check_mark: | :white_check_mark: | :white_large_square: | :white_check_mark: | :white_large_square: |
| [Infinite Warfare (2016)](IW.md) | :white_check_mark: | :white_check_mark: | :white_large_square: | :white_large_square: | :white_large_square: |

Most marks come from short tests at 5120 x 1440. A mark can change when more of a game has been played.

## What is behind the marks

| Game | Known so far | Left to check or fix |
| --- | --- | --- |
| Call of Duty (2003), United Offensive | View, HUD, text and crosshair confirmed. Intro movies confirmed with build 7: right shape, black sides. Main menu and loading screens confirmed with build 8. Both are in release 0.5.1. | Pause menu, mouse on the menu buttons, and the briefing, death and mission end pictures. Let the intro movies run to their end, and see the [later movies](CUTSCENES.md#findings-by-game). Look at scopes and mounted guns. A few rare messages may be stretched. |
| Call of Duty 2 | Works, compass round, subtitles centered. Intro movies confirmed with build 5: right shape, black sides. | Let the intro movies run to their end, and see the later movies. Scopes, main menu and pause menu. |
| Call of Duty 4, World at War | Picture confirmed. The player does not recall any HUD problems. | HUD and menus. The movie fix is confirmed since December 26, 2026, see [movie builds](CUTSCENES.md#movie-builds-of-december-26-2026-afternoon). |
| Modern Warfare 2 | Full campaign finished with no issues reported. The HUD, cutscenes and menus were not reported on separately. | HUD and menus. The movie fix is confirmed since December 26, 2026, see [movie builds](CUTSCENES.md#movie-builds-of-december-26-2026-afternoon). |
| Black Ops | Full campaign finished, whole HUD good. Some cutscenes look right, a couple have very bright white sides. | The player said on December 26, 2026 that the cutscenes seem fixed. The "Press Any Key" screen was very stretched, the fix in patcher 2.3 is confirmed by the player on December 29, 2026, see [movie builds](CUTSCENES.md#movie-builds-of-december-26-2026-afternoon). |
| Modern Warfare 3 | Full campaign finished, HUD confirmed | Menus. The movie fix is confirmed since December 26, 2026, see [movie builds](CUTSCENES.md#movie-builds-of-december-26-2026-afternoon). |
| Black Ops II | Full campaign finished on December 27, 2026. Cutscenes between missions are right. | The [known issues](BO2.md#known-issues): start screen, 16:9 HUD box in modern missions, white sides, credits |
| Ghosts | Full campaign finished on December 27, 2026. Intro and loading movies are right. | The [known issues](Ghosts.md#known-issues): menu background, helmet, vignette, ReShade. Patcher 1.3 should fix them, not seen in the game. The water box is fixed, confirmed by the player on December 29, 2026 |
| Advanced Warfare | The world looks right. The campaign is being played. | The [known issues](AW.md#known-issues): menus, upgrade screen, HUD. Patcher 1.3 should fix them, not seen in the game. Cutscenes are centered again, confirmed by the player on December 29, 2026 |
| Black Ops III | Picture, HUD, main menu, pause menu and the 16:9 scene before the first mission confirmed | The scrolling text at the start of the first mission, videos and all later missions |
| Infinite Warfare | Crosshair and objective marker fixed. Without the mod the menus were right. | Menus with the mod, hints, subtitles, the mission map and cutscenes |

## What goal 3 means for the work

There are two kinds of cutscenes, and they need different fixes.

- **Movies** are video files. They need their original shape with black sides. The methods found for each game are in the [cutscene notes](CUTSCENES.md).
- **Scenes that the game draws live** get wider with our fixes. That can show things the makers left just outside the picture, such as characters waiting or missing scenery. The mod has to know when such a scene runs, and whether the player has control, before it covers the sides. Only Black Ops III does this so far, for scenes with a 16:9 camera of their own. For the other games no method has been researched.

**No black bars while the player is in control.** The player decided this on December 26, 2026: "if the player is in control of the character intentionally by the games design. then it should not have black bars". So a story scene in which you can move or look around by design keeps the full width. Only scenes you just watch get bars.

## How to work through it

1. **Check while playing.** During each playthrough, look at the four goals: the HUD including scopes, hints and subtitles, one movie, one live scene, the main menu and the pause menu. A screenshot of anything odd is enough.
2. **Fix one game at a time,** starting with a single cutscene or menu. Discuss the method with the player first.
3. **Update the table** when the player reports a result. Only their report turns a mark into :white_check_mark:.
4. **After a new build,** the game needs a new test. Ask the player whether a finished game also needs a new full playthrough.
