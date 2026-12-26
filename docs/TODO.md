# To do

The only task list of this project, last checked on December 26, 2026, about 3 AM Eastern. It holds open work. What is finished, and how, is on each game's page. For the state of every game see the [maintainer handoff](../HANDOFF.md#where-every-game-stands).

## Now

The player is about halfway through the Black Ops II campaign, with no problems so far. Black Ops III comes after it.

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
- [ ] The four movie fixes are confirmed. Only the "Press Any Key" screen in Black Ops is left. The [movie builds](CUTSCENES.md#movie-builds-of-december-26-2026-afternoon): movies in Modern Warfare 2, Modern Warfare 3, Call of Duty 4 and World at War, and the "Press Any Key" screen in Black Ops. They are in the game folders and in release 0.5.1.
- [ ] **F12 in Call of Duty 4 and World at War, Monday:** the in-game screenshot key needs 22 MB at 5120 x 1440, but the game has 10 MB for it, so Call of Duty 4 stops with an error. The player wants F12 to work without changing any key. A fix is built and tested outside the games only, version 1.2 in `experiments/f12-screenshot-fix`. It is not in the game folders and not released. Put it in once the movie fix is confirmed.
- [x] First known menu fault: the stretched menu and loading backgrounds in Call of Duty (2003) and United Offensive. Confirmed fixed with build 8 on December 26, 2026.
- [ ] Trim or remove the text logs once the playthroughs are done. Seven mods write a small one in the game folder: Call of Duty (2003), United Offensive, Black Ops, Black Ops II, Black Ops III, Advanced Warfare and Infinite Warfare. Until then they stay, because they help to find bugs. Nothing is sent anywhere.
- [ ] **Last step:** ask the player, then publish release 1.0.0. See [Publishing](../HANDOFF.md#publishing).

### Full playthroughs

Tick **Full campaign Tested** in the README, `release.ps1` and the release notes when the player finishes a game without issues. Update the project status at the top of the README too. **Cutscenes fixed** is a mark of its own, see [when a game gets it](CUTSCENES.md#routine-for-each-game). The first three games have it for now, with only their intro movies confirmed. Black Ops II has it too, on the player's word, while its campaign is still being played.

- [x] Modern Warfare 2, Black Ops and Modern Warfare 3.
- [ ] Black Ops II. Being played, about halfway.
- [ ] Black Ops III. Next.
- [ ] Call of Duty (2003), United Offensive and Call of Duty 2.
- [ ] Call of Duty 4 and World at War. Both were reinstalled on December 26, 2026. Apply the patch or click **Install mod** first.
- [ ] Ghosts.
- [ ] Advanced Warfare.
- [ ] Infinite Warfare. The player will say when they finish.

## Black Ops II

[Game page](BO2.md)

- [ ] Player finishes the campaign.
- [ ] Look at the mission title with build 4, and at a movie that plays during a mission. Then read the log.
- [ ] At the next build, remove "test" from the window and "Not yet checked in game." from the file details.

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
- [ ] **Private test 4** is in the game folder, not installed yet. The same fixes are public as version 1.4 since release 0.5.1. Paused until Monday, December 28, 2026: [start here](BO3.md#next-session-start-here).
- [ ] After the test, put a normal patcher back in the game folder. Never publish the private test build.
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
