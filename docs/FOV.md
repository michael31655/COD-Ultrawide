# Field of view and the new installer

State of December 29, 2026. **The player saw a changed FOV work in Call of Duty (2003), United Offensive, Call of Duty 2, Call of Duty 4 and World at War,** each in a short test. The public installers of these five have the slider since release 0.5.2. In all other games it was only tested on copies and with stand-in programs.

Range 65 to 105, whole numbers. **The slider starts at the game's own value and changes nothing until it is moved.** The player chose this on December 29, 2026, it replaces the earlier start value of 90. The number is kept after an update, and after removing and installing again, in `COD-Ultrawide-FOV-<Year>.txt`. The number is the games' own `cg_fov`, which counts on a 4:3 picture.

| Setting | Width on 16:9 | Width at 32:9 | Things in the middle, against 65 |
| --- | --- | --- | --- |
| 65 | 81 degrees | 119 degrees | 100% |
| 80 | 96 degrees | 132 degrees | 76% |
| 90 | 106 degrees | 139 degrees | 64% |
| 95 | 111 degrees | 142 degrees | 58% |
| 105 | 120 degrees | 148 degrees | 49% |

## Every game

| Game | Own setting in the campaign | Slider in our installer | Where it is stored |
| --- | --- | --- | --- |
| Call of Duty (2003) | No menu entry, own value 80 | Yes | `cg_fov` in `Main\config.cfg` |
| United Offensive | No menu entry, own value 80 | Yes | `cg_fov` in `uo\uoconfig.cfg` |
| Modern Warfare 2 | No, 65 | Test build only | game EXE, one address and one number |
| Modern Warfare 3 | No, 65 | Test build only | game EXE, one address and one number |
| Call of Duty 2 | No, own value 80 | Yes | renderer DLL. The hook calls two functions of the game EXE without changing it. The player said yes on December 29, 2026 |
| Call of Duty 4 | No, 65 | Yes | `ddraw.dll` |
| World at War | No, 65 | Yes | `faultrep.dll` |
| Black Ops | 65 to 80 in its files, a script seems to reset it at level start | Test build only | `XINPUT1_3.dll` |
| Ghosts | Only in multiplayer, 65 | Test build only | `hid.dll` |
| Advanced Warfare | Only in multiplayer, 65 | Test build only | `hid.dll` |
| Black Ops II | Reported as 65 to 90, not seen | None | |
| Black Ops III | 65 to 120, the mod needs 120 | None | |
| Infinite Warfare | "FOV Scale", 64 to 120 in its own counting | None | |

The test build is the complete installer with every other fix, plus the slider. **In the player's game folders of Modern Warfare 2, Modern Warfare 3, Black Ops, Ghosts and Advanced Warfare it is the only installer, under the normal name,** as the player asked. A public file gets the slider only after the player has seen it work in that game. The mod looks for the game's setting in memory. If the setting does not look as expected, the mod changes nothing and writes the numbers to its log.

## Known limits

- Modern Warfare 2 and 3: the number counts from the next mission, a saved game keeps its own. Some missions set 65 themselves.
- United Offensive: the closing scene of the last mission sets 80.
- The mouse feels faster at a higher FOV. Weapons and arms look further away.
- Not tried: aiming, scopes, mounted guns, vehicles, cutscenes, the start of the AC-130 mission in Call of Duty 4, and the edge effect while healing in Advanced Warfare.

## The window

The player approved the design on December 29, 2026. **Change the look only when the player asks.**

- At the top only the game's title and the year as a watermark. No status line, no campaign line, no explanation box, no disclaimer, no multiplayer or ban warning. The README has the warnings.
- Results and errors take the place of the small line above the buttons.
- [Menu.cs](../shared/Menu.cs) is the window, [Theme.cs](../shared/Theme.cs) colors, fonts and buttons, [FovSlider.cs](../shared/FovSlider.cs) the slider. The texts of a game are in `games/<ID>/Title.cs`.
- An installed patch shows the number that is really set.

## Build and test

`build.ps1` builds all thirteen. `build.ps1 -Game MW2,MW3,BO1,Ghosts,AW -FovTest` builds the test versions into `bin/<ID>/fov-test`. Black Ops, Ghosts and Advanced Warfare need the mod files in the `fov` folder beside the normal ones. `tests/test-window.ps1 -Game MW3 -Work <new folder>` checks the window, add `-FovTest` for a test version.

Black Ops III: build the installer again after every build of `d3d11.dll`, otherwise its test reports 8 failures.
