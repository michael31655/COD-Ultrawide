# To do

The only task list of this project, last checked on December 25, 2026, late evening. It holds open work. What is finished, and how, is on each game's page. For the state of every game see the [maintainer handoff](../HANDOFF.md#where-every-game-stands).

## Now

1. **Black Ops II:** the player is playing the campaign and will say when they finish. Fix what they report. See [Black Ops II](#black-ops-ii).
2. **Black Ops III:** its campaign comes next. The player takes notes. See [Black Ops III](#black-ops-iii-mod).

**Waiting for the player, in no fixed order:**

| Game | What the player does |
| --- | --- |
| [First three games](#first-three-games) | Tries the newer patchers in the game folders |
| [Modern Warfare 2 Campaign Remastered](#modern-warfare-2-campaign-remastered) | Tries the high DPI override without a mod |
| [Modern Warfare Remastered](#modern-warfare-remastered) | Starts the campaign without a mod |
| [Infinite Warfare](#infinite-warfare) | Starts the campaign without the mod, then with it |
| [Advanced Warfare](#advanced-warfare) | Says whether borderless menus are readable |

## Version 1.0

**Target:** each game runs at the right aspect ratio, its HUD works, and the player has finished a full playthrough. The player set the first two on December 24, 2026 and added the playthrough the next day. The first three games count too.

**Not required:** [cutscene fixes](#cutscenes-in-every-game). A stretched or cropped cutscene does not hold up 1.0.

**Not decided:** whether the two remasters count for 1.0. Ask the player when it matters.

- [ ] Confirm the ratio and HUD in Infinite Warfare.
- [ ] Check the HUD again in Call of Duty 4, World at War and Ghosts. The player does not recall any problems there and will check during the full playthroughs.
- [ ] Finish a full playthrough of every game, see below.
- [ ] **Last step:** ask the player, then move the `v1.0.0` tag to the current code. Do not touch the tag before that. See [Publishing](../HANDOFF.md#publishing).

### Full playthroughs

Tick **Full campaign Tested** in the README, `release.ps1` and the release notes when the player finishes a game without issues.

- [x] Modern Warfare 2, Black Ops and Modern Warfare 3.
- [ ] Black Ops II. Being played.
- [ ] Black Ops III. Next.
- [ ] Call of Duty (2003), United Offensive and Call of Duty 2.
- [ ] Call of Duty 4 and World at War. Neither was installed on December 25, 2026. Reinstall them first, then apply the patch or click **Install mod** again.
- [ ] Ghosts.
- [ ] Advanced Warfare.
- [ ] Infinite Warfare, once its build works in the game.

## Black Ops II

[Game page](BO2.md)

- [ ] Player finishes the campaign.
- [ ] Look at the mission title with build 4, and at a movie that plays during a mission. Then read the log.
- [ ] At the next build, remove "test" from the window and "Not yet checked in game." from the file details.

## Black Ops III mod

[Game page](BO3.md), with all [open points](BO3.md#open-points) and [what to do with a bug report](BO3.md#when-the-player-reports-a-bug)

- [ ] Player plays the campaign after Black Ops II and takes notes. Fix bugs as they come.
- [ ] Confirm the scene with scrolling text at the start of the first mission.
- [ ] Put the fix for the one-frame flicker of menu backgrounds into the next version.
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

[Test build notes](../experiments/IW-DLL-test/README.md), with the test plan, the ban risk and what other players report

- [ ] Player starts the campaign once without the mod at 5120 x 1440 and takes screenshots of the HUD, the mission map and a cutscene.
- [ ] Decide with the player whether the ban risk is acceptable.
- [ ] Player installs the mod and takes the same screenshots. Read the log and the exit code.

## Modern Warfare Remastered

[Test build notes](../experiments/MWR-DLL-test/README.md), with the test plan and the ban risk

- [ ] Player starts the campaign without the mod at 5120 x 1440 on Auto and takes screenshots of the HUD, the pause menu and a cutscene. If it looks right, no mod is needed.
- [ ] Decide with the player whether the ban risk is acceptable.
- [ ] If it looks wrong, the player installs **Check only** and sends the log. Try 32:9 only if the log supports it.

## Modern Warfare 2 Campaign Remastered

[Test build notes](../experiments/MW2CR-DLL-test/README.md), with the test plan and the ban risk. The player checked the game without a mod: no 32:9 option, 5120 x 1440 cannot be selected, black bars. They want the common 32:9 sizes covered, not only their own.

- [ ] Player sets the high DPI override for `MW2CR.exe` to **Application** and starts the game without the mod. If 5120 x 1440 can then be selected and the bars are gone, no mod is needed.
- [ ] Decide with the player whether the ban risk is acceptable. It is wider than for the older games.
- [ ] If the bars remain, the player installs **Check only** and sends the log. Try 32:9 only if the log supports it.
- [ ] Before calling 3840 x 1080 or 7680 x 2160 confirmed, get a report from someone with that screen.

## Cutscenes in every game

Fixed in Black Ops II and Black Ops III. **The rest waits until 1.0 is finished**, as the player decided on December 24, 2026. The methods found for each game are in the [cutscene notes](CUTSCENES.md).

- [ ] For each game, check which cutscenes stretch. Movies and scenes that the game draws live may need different fixes.
- [ ] Black Ops: turn the very bright white sides of a couple of movies black. Which missions they are in is not known. See the [Black Ops notes](BO1.md#cutscenes-notes-for-a-future-release).

## Upkeep

- [ ] Run the full test suite on Windows and record the new number in the [handoff](../HANDOFF.md#verification). It needs PowerShell 7, which is not installed on the player's PC. The released World at War patcher was built and checked on Linux only.

## Modern Warfare (2019)

Left out for now. [Activision's policy](https://support.activision.com/modern-warfare/articles/call-of-duty-modern-warfare-security-and-enforcement-policy) prohibits software that changes game data on disk or in memory and gives no exemption for the campaign. Bans can apply across Call of Duty games. The reported distortion at the edges at 32:9 is probably normal for a wide field of view, and a lower FOV setting reduces it. This has not been checked in the game.
