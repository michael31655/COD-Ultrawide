# To do

The only task list of this project, last checked on December 29, 2026, about 4 PM Eastern. It holds open work. What is finished, and how, is on each game's page. For the state of every game see the [maintainer handoff](../HANDOFF.md#where-every-game-stands).

## Now

**Bug report of December 26 and 27, 2026.** The player's own words are in `private-notes/2026-12-27-bug-report.md` on their PC, with small copies of the pictures. Every item is in the "Known issues" section of its game's page.

**Rules for this work, from the player:** one game at a time. **Read the saved report again before each new game.** Write things down before and while working.

**No tests until the whole list is done,** by the player's wish of December 28, 2026. Then one [combined test](#combined-test). Every item below is built, tested outside the game and in the game folder. None was seen in the game.

**First results from the player, December 29, 2026, 2:38 PM.** Confirmed, and only this far: Call of Duty 4 loads missions, Black Ops II has black sides on the start screen, the water in Ghosts is right, the "Press Any Key" screen in Black Ops is right, cutscenes in Advanced Warfare are centered. Everything else is not confirmed. The player goes through the rest with a [checklist](#combined-test) when they have time.

- [ ] [Call of Duty 4](COD4.md#known-issues) 1.4: F12 inside a mission (COD4-2). COD4-1 and COD4-3 are done.
- [ ] [Advanced Warfare](AW.md#known-issues) 1.4: quitting without a crash, AW-2 to AW-8, and the button against stutter (AW-9). AW-1 is done.
- [x] [Black Ops](BO1.md#known-issues) 2.3: start screen.
- [ ] [Ghosts](Ghosts.md#pictures-made-for-169-patcher-13) 1.4: quitting, Ghosts-1, 2, 4 and 5. Ghosts-3 is done.
- [ ] [Black Ops II](BO2.md#known-issues) 1.2: quitting, BO2-2 to BO2-4. BO2-1 is done.

Black Ops III is skipped by the player until it gives a better experience.

### Requests for all games

- [ ] **FOV slider and new installer window.** Public in five games since 0.5.2 and confirmed there. Open: Modern Warfare 2, Modern Warfare 3, Black Ops, Ghosts and Advanced Warfare. Everything about it is on the [FOV page](FOV.md). Black Ops also needs to know whether its own slider holds.
- [x] **Save points and screenshot log.** `save-points/COD-save-points.exe`, for tests on the player's PC, not part of a release. See [save points](#save-points).
- [ ] **Display modes.** Checked in the code, settings and logs, see [display modes](#display-modes). Only Advanced Warfare needed a change, in 1.3.
- [ ] **HUD boxes.** Fixed in the builds above wherever the player reported one. Other games: none reported.
- [x] **README:** a full playthrough does not mean 100% fixed. On GitHub since December 29, 2026.
- [ ] **Release notes:** the corrected 0.5.1 text is in `private-notes/release-notes-corrected.md`. The player asked for the edit on December 27, 2026. What is missing is a way to do it: a sign-in to GitHub in the app's browser, or a yes to a temporary workflow commit. The page of 0.5.0 needs no change.
- [x] **No code comments.** Rule of December 29, 2026. Reasons go in the handoff or the game's page. The "Add license and tidy repo folders" thread removes the old ones.

### Display modes

Checked on December 29, 2026, without starting a game. Every mod sets one fixed ratio and does not look at the display mode. So any mode that fills a 32:9 screen gives the same picture. It is wrong in two cases: a saved resolution of another shape in Fullscreen (AW-8), and a small window that is not 32:9.

| Game | Modes | Saved now |
| --- | --- | --- |
| Call of Duty (2003), United Offensive | Fullscreen. Borderless is a box in the installer, not tried in the game | Fullscreen |
| Call of Duty 2 | Fullscreen. No borderless, see its [notes](../games/COD2/NOTES.md#borderless) | Fullscreen, 5120 x 1440 |
| Call of Duty 4 | Fullscreen and window | Fullscreen, **1024 x 768, so it will look stretched until it is set in the menu** |
| World at War | Fullscreen and window | Window, 5120 x 1440 |
| Modern Warfare 2 | Fullscreen, borderless, window | Borderless, 5120 x 1440 |
| Modern Warfare 3 | Fullscreen, borderless, window | Fullscreen, 5120 x 1440 |
| Black Ops | Fullscreen and window. The player decided against borderless | Window, 5120 x 1440 |
| Black Ops II | The log shows a borderless window at 5120 x 1440 | Not checked |
| Ghosts | Fullscreen, borderless, window | Fullscreen, 5120 x 1440 |
| Advanced Warfare | All three. The installer corrects the saved size | Borderless |
| Black Ops III | All three | 5120 x 1440 |
| Infinite Warfare | Not checked | Not checked |

**Possible next steps, after the combined test:** let the other installers correct a saved size too, as Advanced Warfare does, starting with Call of Duty 4. Small windows would need a ratio that follows the window.

### Save points

`save-points/COD-save-points.exe` runs beside the game. Source and build script are in the same folder, its test is `tests/test-save-points.ps1`.

- Ghosts, Advanced Warfare, Black Ops II and Infinite Warfare have one save file, and every checkpoint replaces it. The tool copies each new checkpoint to `save-points/kept`, with game, map and checkpoint read from the save itself.
- **Load this save** puts a copy back. It refuses while the game runs, checks the copy first and keeps the save that was there.
- For each new Steam screenshot it writes a line to `save-points/screenshots.txt`: game, map and checkpoint of the last save, and the last movie from our log.
- 64 saves were kept on December 29, 2026. **The Ghosts one is `skyway` 11, the ending** with the glass, the water and the beach, so Ghosts-3 and Ghosts-5 can be tested from there. The Advanced Warfare one is the start of `greece`.
- Not tried in a game yet: whether each game accepts an older save. Steam Cloud keeps the save file of Ghosts, Advanced Warfare, Black Ops II and Infinite Warfare. If Steam asks, choose the file on this PC.
- Where the map name stands in a save: byte 32, in Infinite Warfare 72, in Call of Duty (2003) 5. The checkpoint name follows 640 or, in Infinite Warfare, 384 bytes later.

### Combined test

The builds below have the new installer window since the afternoon of December 29, 2026. All of them are in release 0.5.2.

The player has a private checklist with the same items. Keep it and this table in step.

One line per game.

| Game | Do this | Look at |
| --- | --- | --- |
| Call of Duty 4 1.4 | **Update patch** | Menu and missions confirmed. F12 in a mission is still open |
| Advanced Warfare 1.4 | **Update mod**, quit once from the main menu, continue the campaign | Intro movies, main menu, upgrade screen with the mouse, pop-up feeds. Turret, launcher and healing edge when they come up. Fullscreen once |
| Ghosts 1.4 | **Update patch**, quit once, load the kept save `skyway` | Main menu picture, water after the glass breaks, beach. The helmet needs a mission in space |
| Black Ops II 1.2 | **Update mod**, quit once | Start screen, HUD in a modern mission |
| Black Ops 2.3 | **Update mod** if shown | "Press Any Key" screen |
| Modern Warfare 3 1.2 | Open the patcher | Same buttons as the others |
| Infinite Warfare | Nothing to install | Opening movie: stretched or 16:9? |

**Waiting for the player, in no fixed order:**

| Game | What the player does |
| --- | --- |
| [First three games](#first-three-games) | Lets the intro movies run once without a key press, and looks at the briefing, death and mission end pictures |
| [Advanced Warfare](#advanced-warfare) | Says whether borderless menus are readable |
| [Infinite Warfare](#infinite-warfare) | Plays the campaign with the HUD fix and says when they finish |

## Version 1.0

**Target:** every game meets the four goals of the [polish pass](POLISH-PASS.md), and the player has finished a full playthrough of it. The goals are the right aspect ratio in the world, no stretched HUD, cutscenes in their correct shape with black bars, and correct main and pause menus. The player set them on December 26, 2026. The first three games count too.

**Changed on that day:** cutscenes now count. Until then a stretched or cropped cutscene did not hold up 1.0.

- [x] Fix the HUD in Infinite Warfare. Released on December 26, 2026.
- [ ] Check the HUD again in Call of Duty 4, World at War and Ghosts. The player does not recall any problems there and will check during the full playthroughs.
- [ ] Finish a full playthrough of every game, see below. Look at the four goals along the way.
- [ ] Check what the [polish pass table](POLISH-PASS.md#where-every-game-stands) shows as not checked, and fix what is not met.
- [x] The four movie fixes are confirmed, and since December 29, 2026 the "Press Any Key" screen in Black Ops too. The [movie builds](CUTSCENES.md#movie-builds-of-december-26-2026-afternoon): movies in Modern Warfare 2, Modern Warfare 3, Call of Duty 4 and World at War, and the "Press Any Key" screen in Black Ops. They are in the game folders and in release 0.5.1.
- [ ] **Not released yet, from the evening of December 26, 2026:** Black Ops patcher 2.2 (`64E81376`, did not fix the "Press Any Key" screen, see [where it stopped](BO1.md#known-issues)) and Modern Warfare 3 patcher 1.2 (`CC8DDDE3`, same buttons as the other patchers, game file identical to 1.1, tested on copies only). Both are in the game folders.
- [ ] **Infinite Warfare, player looks at two movies** with the released mod: the opening before the first mission and the first movie between missions. Stretched, or 16:9 with black sides? A fix is only safe to build after that, see [IW.md](IW.md).
- [ ] **Movies of Advanced Warfare:** patcher 1.3 (`B6864D05`) waits for the player, see [AW-1](AW.md#known-issues). Those of Ghosts (`96CF83BB`) are confirmed since December 27, 2026. See [how they work](CUTSCENES.md#movie-lists-of-the-four-reinstalled-games).
- [ ] **F12 in Call of Duty 4:** the change in patcher 1.2 never applied, see [COD4-2](COD4.md#known-issues). World at War is fine without it. Read `COD-Ultrawide-COD4.log` or `COD-Ultrawide-WaW.log`: the line "Work memory" says what happened. The confirmed 1.1 patchers are in `bin/archive/before-f12-2026-12-26`.
- [x] First known menu fault: the stretched menu and loading backgrounds in Call of Duty (2003) and United Offensive. Confirmed fixed with build 8 on December 26, 2026.
- [ ] Trim or remove the text logs once the playthroughs are done. Seven mods write a small one in the game folder: Call of Duty (2003), United Offensive, Black Ops, Black Ops II, Black Ops III, Advanced Warfare and Infinite Warfare. Until then they stay, because they help to find bugs. Nothing is sent anywhere.
- [ ] **Last step:** ask the player, then publish release 1.0.0. See [Publishing](../HANDOFF.md#publishing).

### Full playthroughs

Tick **Full campaign Tested** in the README when the player finishes a game from start to finish. Bugs that do not stop progress are allowed, and go under the README's known issues. The **Cutscenes** column is separate, see [what it says](CUTSCENES.md#routine-for-each-game).

- [x] Modern Warfare 2, Black Ops and Modern Warfare 3.
- [x] Black Ops II and Ghosts, on December 27, 2026. Both have [known issues](#now) left.
- [ ] Black Ops III. Skipped by the player for now.
- [ ] Call of Duty (2003), United Offensive and Call of Duty 2.
- [ ] Call of Duty 4 and World at War. Both were reinstalled on December 26, 2026. Apply the patch or click **Install mod** first.
- [ ] Advanced Warfare. Being played now.
- [ ] Infinite Warfare. The player will say when they finish.

## Black Ops II

[Game page](BO2.md)

- [x] Player finishes the campaign. Done on December 27, 2026.
- [ ] Fix the [known issues](BO2.md#known-issues).
- [ ] Look at the mission title with build 4, and at a movie that plays during a mission. Then read the log.
- [x] Remove "test" from the window and the file details. Done in patcher 1.1.

## Black Ops III mod

[Game page](BO3.md), with all [open points](BO3.md#open-points) and [what to do with a bug report](BO3.md#when-the-player-reports-a-bug)

- [x] First start of version 1.2, on December 26, 2026: menus and safehouse, no crash.
- [ ] **The 14 points from private test 1**, December 26, 2026. Causes and plans are in [the results](BO3.md#results-of-private-test-1). All of these are also in the released version, except where a point says otherwise.
  - [x] Test in the first mission with Field of View at 80. Result: [stay at 120](BO3.md#the-test-at-field-of-view-80). Draw distance is the same at both.
  - [ ] Draw distance (points 10 and 12): compare once without the mod. See [draw distance](BO3.md#draw-distance).
  - [ ] Smoke, fire and floor grid (points 9 and 13). The fix in private test 2 did not work. Cause found in test 3, new fix in private test 4, not played. See [the sprites](BO3.md#the-sprites).
  - [ ] Icons: new rule. Keep the parts of an icon together, and never drop an icon for one frame (points 1, 2, 4, 7, 8 and 11).
  - [ ] Objective markers at the edge: keep the small arrow with its hexagon.
  - [ ] Pointer over the whole screen in the menus (point 3). Built into private test 3, not seen in the game.
  - [ ] Text scene: right shape from the first frame to the last (point 6). The first frame is fixed in private test 3, not seen in the game.
  - [ ] Faint outline above the gun sight (point 15): find out what the player means.
  - [x] Recorder: count normal frames in missions too, so that clips are made there.
  - [ ] Grenade and flashbang symbols: compare once without the mod.
  - [ ] Hit marker: only watch it (point 14).
- [ ] **Misplaced spare ammo count.** Our bug, in the released version too: the "240" stands near the right edge instead of in the ammo box. The cause is known, the fix is in private test 2 and looks right in its screenshots, but the player has not confirmed it. See [the misplaced ammo count](BO3.md#the-misplaced-ammo-count).
- [x] Private test 2, played on December 26, 2026. See [its results](BO3.md#results-of-private-test-2).
- [x] Private test 3, played on December 26, 2026. The menu pointer is confirmed. See [its results](BO3.md#results-of-private-test-3).
- [ ] **Private test 4** is in `bin/archive/from-game-folders-20261229/BO3`, not played. The same fixes are public as version 1.4 since release 0.5.1. Paused until Monday, December 28, 2026: [start here](BO3.md#next-session-start-here).
- [x] A normal patcher is back in the game folder since December 29, 2026. Never publish the private test build.
- [ ] Check that scenes in which the player keeps control get no black bars. See [open point 5](BO3.md#open-points).
- [ ] Player plays the campaign after Black Ops II and takes notes. Fix bugs as they come.
- [ ] Confirm the scene with scrolling text at the start of the first mission.
- [ ] Check that saves and progress work normally over the campaign.
- [ ] Upload to Nexus Mods, after asking the player.

## First three games

[Game page](COD1-UO-COD2.md)

- [x] Intro movies in all three, on December 26, 2026: right shape, black sides.
- [x] Main menu and loading screens in the first two, on December 26, 2026, with build 8.
- [ ] Mouse on the menu buttons, briefing, death and mission end pictures in the first two. See the [next version](COD1-UO-COD2.md#release-051).
- [ ] Let the intro movies run to their end without a key press.
- [x] Publish builds 8, 8 and 5. In release 0.5.1.

## Advanced Warfare

[Game page](AW.md)

- [ ] Ask whether the menus are readable in borderless mode. The player wants borderless at 5120 x 1440, and without the mod the menus were zoomed in too far to read.
- [ ] At the next build of the mod file, remove "test build 1" from its log text. A new mod file needs a new test in the game.

## World at War

[Game page](WaW.md)

- [ ] Take the F12 change (`shared/hunk.h`) back out. It never applied, F12 works without it, and it holds 64 MB of a game that may use only 2 GB. It also lacks the memory mark, see [Call of Duty 4](COD4.md#known-issues). Its EXE must stay original, so the same edit is not possible there.

- [ ] At the next build, remove "Experimental" from the window title and file details, and update the title check in `tests/test-backup.ps1`.

## Infinite Warfare

[Game page](IW.md), with the findings, the evidence and the ban risk. The game runs at 32:9 without a mod, and the released mod corrects its HUD. The player confirmed the fix in a short test of version 1.0 on December 26, 2026.

- [x] First start of version 1.1. The player confirmed on December 26, 2026 that it starts and looks normal.
- [ ] Player finishes the campaign. Fix what they report.
- [ ] Along the way, look at hints, subtitles, the mission map, cutscenes and the gun. None of them has been checked.

## Cutscenes in every game

**Needed for 1.0** since December 26, 2026. Cutscenes have to show at their correct aspect ratio, with black bars and nothing visible that would normally be hidden. Black Ops II and Black Ops III have a fix that is confirmed in part. The methods found for each game are in the [cutscene notes](CUTSCENES.md), and the state is in the [polish pass](POLISH-PASS.md).

- [ ] For each game, check which cutscenes stretch. Movies and scenes that the game draws live may need different fixes.
- [ ] Find a way to cover the sides in live scenes. No method has been researched for the games before Black Ops III, nor for Infinite Warfare.
- [ ] Black Ops: turn the very bright white sides of a couple of movies black. Which missions they are in is not known. See the [Black Ops notes](BO1.md#cutscenes).

## Upkeep

- [ ] Run the full test suite on Windows and record the new number in the [handoff](../HANDOFF.md#verification). It needs PowerShell 7, which is not installed on the player's PC. The released World at War patcher was built and checked on Linux only.

## Modern Warfare (2019)

Left out for now. [Activision's policy](https://support.activision.com/modern-warfare/articles/call-of-duty-modern-warfare-security-and-enforcement-policy) prohibits software that changes game data on disk or in memory and gives no exemption for the campaign. Bans can apply across Call of Duty games. The reported distortion at the edges at 32:9 is probably normal for a wide field of view, and a lower FOV setting reduces it. This has not been checked in the game.
