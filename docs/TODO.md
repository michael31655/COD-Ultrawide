# To do

The only task list of this project, last checked on December 26, 2026, about 3 AM Eastern. It holds open work. What is finished, and how, is on each game's page. For the state of every game see the [maintainer handoff](../HANDOFF.md#where-every-game-stands).

## Plan for the next session

Made with the player in the night to December 26, 2026, about 3 AM Eastern. In this order:

1. **Black Ops III:** the player clicks **Update mod** for version 1.3 and looks at the icons in the safehouse. See [Black Ops III](#black-ops-iii-mod).
2. **Call of Duty (2003), United Offensive and Call of Duty 2:** the player tries the new builds, once the movie fix is in them. They will be told when that is, so wait until then. See [first three games](#first-three-games).
3. **Black Ops:** find the white sides beside some cutscenes. Look in "Executive Order" and "Vorkuta" first. See the [cutscene method](CUTSCENES.md#findings-by-game).
4. **Modern Warfare 2, World at War, Call of Duty 4 and Modern Warfare 3:** the player is downloading them. First check the files, then the player does one start without the mod and one with it.
5. **At night:** release 0.5.1 with everything the player has confirmed, by the [update policy](UPDATE-POLICY.md). Nothing confirmed means no release.

**Alongside:** the player is about halfway through the Black Ops II campaign, with no problems so far. Black Ops III comes after it.

**Waiting for the player, in no fixed order:**

| Game | What the player does |
| --- | --- |
| [First three games](#first-three-games) | Tries the newer patchers, once the movie fix is in |
| [Advanced Warfare](#advanced-warfare) | Says whether borderless menus are readable |
| [Infinite Warfare](#infinite-warfare) | Plays the campaign with the HUD fix and says when they finish |

## Version 1.0

**Target:** every game meets the four goals of the [polish pass](POLISH-PASS.md), and the player has finished a full playthrough of it. The goals are the right aspect ratio in the world, no stretched HUD, cutscenes in their correct shape with black bars, and correct main and pause menus. The player set them on December 26, 2026. The first three games count too.

**Changed on that day:** cutscenes now count. Until then a stretched or cropped cutscene did not hold up 1.0.

- [x] Fix the HUD in Infinite Warfare. Released on December 26, 2026.
- [ ] Check the HUD again in Call of Duty 4, World at War and Ghosts. The player does not recall any problems there and will check during the full playthroughs.
- [ ] Finish a full playthrough of every game, see below. Look at the four goals along the way.
- [ ] Check what the [polish pass table](POLISH-PASS.md#where-every-game-stands) shows as not checked, and fix what is not met.
- [ ] First known menu fault: the stretched menu and loading backgrounds in Call of Duty (2003) and United Offensive.
- [ ] Trim or remove the text logs once the playthroughs are done. Seven mods write a small one in the game folder: Call of Duty (2003), United Offensive, Black Ops, Black Ops II, Black Ops III, Advanced Warfare and Infinite Warfare. Until then they stay, because they help to find bugs. Nothing is sent anywhere.
- [ ] **Last step:** ask the player, then publish release 1.0.0. See the [update policy](UPDATE-POLICY.md).

### Full playthroughs

Tick **Full campaign Tested** in the README, `release.ps1` and the release notes when the player finishes a game without issues. Update the project status at the top of the README too. **Cutscenes fixed** is a mark of its own, see [when a game gets it](CUTSCENES.md#routine-for-each-game). Black Ops II is the first in line, once the player has finished it.

- [x] Modern Warfare 2, Black Ops and Modern Warfare 3.
- [ ] Black Ops II. Being played, about halfway.
- [ ] Black Ops III. Next.
- [ ] Call of Duty (2003), United Offensive and Call of Duty 2.
- [ ] Call of Duty 4 and World at War. Neither was installed on December 25, 2026, and the player is downloading them. Then apply the patch or click **Install mod** again.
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
- [ ] **Jumping icons in the safehouse.** Known bug in the released version and all before it. Version 1.3 is in the player's game folder: click **Update mod**, turn around in the safehouse and watch the icons. After the player's yes, replace the download and take the known bug out of the README and the release text.
- [ ] Check that scenes in which the player keeps control get no black bars. See [open point 5](BO3.md#open-points).
- [ ] Player plays the campaign after Black Ops II and takes notes. Fix bugs as they come.
- [ ] Confirm the scene with scrolling text at the start of the first mission.
- [ ] Check that saves and progress work normally over the campaign.
- [ ] Upload to Nexus Mods, after asking the player.

## First three games

[Game page](COD1-UO-COD2.md)

- [ ] Player tries the [next version](COD1-UO-COD2.md#next-version) of each patcher.
- [ ] After that, and with the player's yes, replace the released files and push the new source and notes.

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
