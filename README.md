# COD Ultrawide

Play classic Call of Duty games on ultrawide monitors from 21:9 to 32:9.

**64-bit Windows, campaign only.** No support for multiplayer or Zombies. Modern Warfare Remastered and Modern Warfare 2 Campaign Remastered have test builds, but no remaster is supported yet.

## Choose your game

Download one EXE from the table or [browse all downloads](https://github.com/michael31655/COD-Ultrawide/releases/latest). There is nothing to unpack first.

| Game | Download or guide | Single-player EXE | Status | Full campaign Tested | Works |
| --- | --- | --- | --- | :---: | :---: |
| Call of Duty (2003), campaign | [COD1-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/COD1-Ultrawide-patcher.exe) | `CoDSP.exe` | Confirmed in game in short tests at 5120 x 1440 only, test build 5 for Steam build 60145. Edits two of the game's own DLL files and its settings. | :white_large_square: | :white_check_mark: |
| Call of Duty: United Offensive (2004), campaign | [UO-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/UO-Ultrawide-patcher.exe) | `CoDUOSP.exe` | Confirmed in game in short tests at 5120 x 1440 only, test build 5 for Steam build 1024. Edits two of the game's own DLL files and its settings. | :white_large_square: | :white_check_mark: |
| Call of Duty 2 (2005), campaign | [COD2-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/COD2-Ultrawide-patcher.exe) | `CoD2SP_s.exe` | Confirmed in game in short tests at 5120 x 1440 only, test build 3 for Steam build 76657. Edits one of the game's own DLL files and its settings. | :white_large_square: | :white_check_mark: |
| Call of Duty 4: Modern Warfare (2007), campaign | [COD4-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/COD4-Ultrawide-patcher.exe) | `iw3sp.exe` | Confirmed in game, file-tested on Steam build 2737681 | :white_large_square: | :white_check_mark: |
| World at War (2008), campaign | [WaW-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/WaW-Ultrawide-patcher.exe) | `CoDWaW.exe` | Confirmed in game, file-tested on Steam build 252004 | :white_large_square: | :white_check_mark: |
| Modern Warfare 2 (2009), campaign | [MW2-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/MW2-Ultrawide-patcher.exe) | `iw4sp.exe` | Confirmed in game, file-tested on Steam build 25374375 | :ballot_box_with_check: | :white_check_mark: |
| Black Ops (2010), campaign | [BO1-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/BO1-Ultrawide-patcher.exe) | `BlackOps.exe` | Confirmed in game, file-tested on Steam build 87954 | :ballot_box_with_check: | :white_check_mark: |
| Modern Warfare 3 (2011), campaign | [MW3-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/MW3-Ultrawide-patcher.exe) | `iw5sp.exe` | Confirmed in game, file-tested on Steam build 24615914 | :ballot_box_with_check: | :white_check_mark: |
| Black Ops II (2012), campaign | [BO2-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/BO2-Ultrawide-patcher.exe) | `t6sp.exe` | Confirmed in game at 5120 x 1440 only, DLL test build 4 for Steam build 26246181. Adds one mod file. | :white_large_square: | :white_check_mark: |
| Ghosts (2013), campaign | [Ghosts-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/Ghosts-Ultrawide-patcher.exe) | `iw6sp64_ship.exe` | Confirmed in game, file-tested on Steam build 24723416 | :white_large_square: | :white_check_mark: |
| Advanced Warfare (2014), campaign | [AW-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/AW-Ultrawide-patcher.exe) | `s1_sp64_ship.exe` | Confirmed in game, file-tested on Steam build 24781812 | :white_large_square: | :white_check_mark: |
| Black Ops III (2015), campaign | [Notes](docs/BO3.md) | `BlackOps3.exe` (shared) | **In progress.** The first test build crashed the game and was dropped. Our own mod that corrects the picture as the game draws it is in a trial stage. The 3D picture and crosshair work so far, the HUD and menus are not finished. No download. | :white_large_square: | :yellow_circle: |
| Infinite Warfare (2016), campaign | [Test build source](experiments/IW-DLL-test) | `iw7_ship.exe` (shared) | **In testing**, DLL test build for Steam build 2715288. Not yet run in game, no download. | :white_large_square: | :yellow_circle: |
| Call of Duty: Modern Warfare Remastered (2017), campaign | [Test build source](experiments/MWR-DLL-test) | `h1_sp64_ship.exe` | **In testing**, DLL test build for Steam build 4038607. Not yet run in game, no download. | :white_large_square: | :yellow_circle: |
| Call of Duty: Modern Warfare 2 Campaign Remastered (2020), campaign | [Test build source](experiments/MW2CR-DLL-test) | `MW2CR.exe` | **In testing**, DLL test build for Battle.net version 1.1.3.1279292, aimed at 32:9 screens in general. Not yet run in game, no download. | :white_large_square: | :yellow_circle: |

**Works:** :white_check_mark: confirmed in game, :yellow_circle: still in testing, :x: known to be broken. **Full campaign Tested:** :ballot_box_with_check: played from start to finish with the patch installed and no issues, :white_large_square: not yet.

**File-tested** means the patcher passed checks on a copy of the EXE. **Confirmed** means a player tested it in game.

**In testing:** Infinite Warfare, Modern Warfare Remastered and Modern Warfare 2 Campaign Remastered have test builds that add one mod file and leave the game EXE original. None has been run in game yet, so only the [source](experiments) is available, not a download. The one for Modern Warfare 2 Campaign Remastered has a single 32:9 setting meant for 3840 x 1080, 5120 x 1440 and 7680 x 2160. Black Ops III needs a different kind of mod, one that corrects the HUD, menus and stretched scenes as the game draws them. It is in a trial stage: the 3D picture works in the parts tested so far, the HUD and menus are not finished.

**Black Ops II** now installs a mod file. `BO2-Ultrawide-patcher.exe` adds one file, `faultrep.dll`, and leaves the game EXE original. A player confirmed it in a short campaign test at **5120 x 1440 only**, including the HUD, the menus, loading a save and dying, on December 25, 2026. It was updated later that day: cutscenes between missions are no longer cropped at the top and bottom. They now play whole in the center, with black sides, which the player confirmed. The mission title at the bottom left is also corrected. Cutscenes that play during a mission have a similar fix that has not been seen in game yet. If you have the version from earlier that day, open the new one and click **Update mod**. If you used the older patcher that edited the EXE, **Install mod** puts the original EXE back first. **Remove the mod before playing multiplayer or Zombies.**

**First three games:** Call of Duty (2003), United Offensive and Call of Duty 2 have patchers that back up and then edit the game's own DLL files and settings. Their windows, and the Black Ops II one, still say "test build". The EXE and the multiplayer files stay original. A player confirmed all three in short tests at **5120 x 1440 only**, on December 25, 2026. The other sizes were checked only outside the games, and no full campaign has been played yet. In Call of Duty 2 at 32:9, **Restore original** puts everything back except the subtitles, which stay centered. The [fix by hand](experiments/COD2-test/README.md) is one line in a settings file.

**Ban risk:** Black Ops III and Infinite Warfare each use one EXE for the campaign, multiplayer and Zombies, so a mod file would also load online and could get you banned. Modern Warfare Remastered has a separate multiplayer EXE, but it uses the same folder and would load the mod file too. Activision's policy for that game does not exempt the campaign. Neither does the policy that covers Modern Warfare 2 Campaign Remastered, where a ban can also apply to other Call of Duty games.

## EXE patchers and DLL mods

Every download is an EXE you run beside the game. Most are one of these two kinds, and the buttons in the window show which one you have. The [first three games](#first-three-games) work a little differently.

| | EXE patcher | DLL mod |
| --- | --- | --- |
| Games | Call of Duty 4, Modern Warfare 2, Modern Warfare 3, Ghosts | World at War (Steam), Black Ops, Black Ops II, Advanced Warfare |
| What it does | Edits the single-player EXE | Adds one DLL file that the game loads when it starts. The game EXE stays original. |
| To install | **Apply patch** | **Install mod** |
| To switch ratio | Choose another preset and click **Apply patch** | Choose another preset and click **Change ratio** |
| To undo | **Restore original**, which uses the automatic `.bak` backup | **Remove mod**, which deletes the DLL. No backup needed. |

| EXE patcher (Modern Warfare 2) | DLL mod (Black Ops) |
| --- | --- |
| ![Modern Warfare 2 patcher with 32:9 applied, the backup verified and a Restore original button](games/MW2/MW2-Ultrawide.png) | ![Black Ops patcher with 32:9 selected, XINPUT1_3.dll installed and a Remove mod button](games/BO1/BO1-Ultrawide.png) |

You don't need to download or copy a DLL yourself. The patcher contains it and puts it in the game folder. If another mod already uses the same filename, the patcher stops and leaves that file alone.

| Game | File added | Good to know |
| --- | --- | --- |
| World at War (Steam) | `faultrep.dll` | Steam will not start this game with an edited EXE. If an older version of this patcher stopped the game from starting, click **Install mod** in the new one. It works alongside ReShade, which uses `d3d9.dll`. |
| Black Ops | `XINPUT1_3.dll` | Also moves the HUD in slightly from the screen edges, because the earlier patcher could leave the compass and the cutscene skip prompt cut off. If you used the earlier patcher, close the game and click **Install mod** in the new one. It puts your original EXE back first. |
| Black Ops II | `faultrep.dll` | If you used the earlier patcher, it puts your original EXE back first. |
| Advanced Warfare | `hid.dll` | Keep the in-game aspect ratio on **Auto**, because the menu has no 32:9 option. |

**Playing multiplayer?** Remove the Black Ops, Black Ops II or Advanced Warfare mod first. The same goes for Black Ops II Zombies.

### First three games

These patchers edit the game's own DLL files, save the originals beside them as `.bak` and set the resolution for you. Leave the Steam launch options empty.

| Game | Put the patcher beside | To install | To switch size | To undo |
| --- | --- | --- | --- | --- |
| Call of Duty (2003) | `CoDSP.exe` | **Install mod** | **Change preset** | **Remove mod** |
| United Offensive | `CoDUOSP.exe`, in the same `Call of Duty` folder | **Install mod** | **Change preset** | **Remove mod** |
| Call of Duty 2 | `CoD2SP_s.exe` | **Apply patch** | Choose another preset and click **Apply patch** | **Restore original** |

More detail: [Call of Duty (2003)](experiments/COD1-test/README.md), [United Offensive](experiments/UO-test/README.md) and [Call of Duty 2](experiments/COD2-test/README.md).

## Installation

1. Close the game. In Steam, right-click it and choose **Manage** > **Browse local files**.
2. Put the patcher beside the single-player EXE listed above.
3. Run the patcher, select your resolution and click **Apply patch**. It automatically saves and verifies your original EXE. For World at War, Black Ops, Black Ops II and Advanced Warfare, click **Install mod** instead. See [the difference](#exe-patchers-and-dll-mods). The [first three games](#first-three-games) have their own steps.
4. Launch the campaign at your monitor's native resolution. Set the aspect ratio to **Auto**. If the picture looks stretched, try **16:9**.

**MW3** includes the HUD fix. If you used an older patcher, select the active preset and click **Apply HUD fix**. If you see **Undo HUD fix**, it's already active.

## Presets

Match your exact resolution, especially for the two 21:9 options. For **5120 x 1440**, choose **32:9**.

| Display family | Resolutions |
| --- | --- |
| 21:9 | 2560 x 1080, 5120 x 2160 |
| 21:9 | 3440 x 1440 |
| 24:10 | 3840 x 1600 |
| 32:10 | 3840 x 1200, 5120 x 1600 |
| 32:9 | 3840 x 1080, 5120 x 1440, 7680 x 2160 |

## Switch or undo

Close the game and reopen the patcher. Apply a different preset or click **Restore original**. Keep the `.bak` file beside the game EXE. For World at War, Black Ops, Black Ops II and Advanced Warfare, use **Change ratio** or **Remove mod**.

| Game | Single-player EXE | Automatic backup in the same folder |
| --- | --- | --- |
| Call of Duty (2003) | `CoDSP.exe` (not edited) | `cgamex86.dll.bak`, `uix86.dll.bak` |
| Call of Duty: United Offensive (2004) | `CoDUOSP.exe` (not edited) | `uo_cgamex86.dll.bak`, `uo_uix86.dll.bak` |
| Call of Duty 2 (2005) | `CoD2SP_s.exe` (not edited) | `gfx_d3d_x86_s.dll.bak` |
| Call of Duty 4 (2007) | `iw3sp.exe` | `iw3sp.exe.bak` |
| World at War (2008) | `CoDWaW.exe` | None. Click **Remove mod** to undo. |
| Modern Warfare 2 (2009) | `iw4sp.exe` | `iw4sp.exe.bak` |
| Black Ops (2010) | `BlackOps.exe` | None. Click **Remove mod** to undo. |
| Modern Warfare 3 (2011) | `iw5sp.exe` | `iw5sp.exe.bak` |
| Black Ops II (2012) | `t6sp.exe` | None. Click **Remove mod** to undo. |
| Ghosts (2013) | `iw6sp64_ship.exe` | `iw6sp64_ship.exe.bak` |
| Advanced Warfare (2014) | `s1_sp64_ship.exe` | None. Click **Remove mod** to undo. |
| Black Ops III (2015) | `BlackOps3.exe` (shared) | None. No download yet. The test build never edits the EXE. |
| Infinite Warfare (2016) | `iw7_ship.exe` (shared) | None. No download yet. The test build never edits the EXE. |
| Call of Duty: Modern Warfare Remastered (2017) | `h1_sp64_ship.exe` | None. No download yet. The test build never edits the EXE. |
| Call of Duty: Modern Warfare 2 Campaign Remastered (2020) | `MW2CR.exe` | None. No download yet. The test build never edits the EXE. |

**Upgrading?** Leave older `.ultrawide.bak` or `.original-<build>.bak` files in place. The patcher can reuse them.

**Patcher won't open?** Follow the [manual restore steps](HANDOFF.md#manual-recovery). For a DLL mod, close the game and delete the file listed under [EXE patchers and DLL mods](#exe-patchers-and-dll-mods).

**Missing or damaged backup?** Use Steam's **Verify integrity of game files**. This may replace other mods.

The patchers are unsigned. Changing a signed game EXE invalidates its signature until you restore it.

## Build and test

See the [maintainer guide](HANDOFF.md#verification) for build commands and tests, or browse the [game notes](docs).
