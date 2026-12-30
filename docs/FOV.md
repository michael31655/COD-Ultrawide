# FOV slider and installer window

Which games are confirmed: `docs/TODO.md`. The hook of each game is in its file.

## Slider
- In ten installers (all but BO2, BO3, IW). Range 65 to 105, whole numbers. The number is the games' own `cg_fov`, which counts on a 4:3 picture.
- Starts at the game's own value and changes nothing until moved (player's choice 2026-12-29, replaces the start value 90). Kept after an update and after remove and install, in `COD-Ultrawide-FOV-<Year>.txt`. An installed patch shows the number that is really set.
- The mod looks for the game's setting in memory. If it does not look as expected, it changes nothing and writes the numbers to its log.

| Setting | Width on 16:9 | Width at 32:9 | Size of things in the middle, against 65 |
| --- | --- | --- | --- |
| 65 | 81 degrees | 119 degrees | 100% |
| 80 | 96 | 132 | 76% |
| 90 | 106 | 139 | 64% |
| 95 | 111 | 142 | 58% |
| 105 | 120 | 148 | 49% |

| Game | Own setting in the campaign | Where ours is stored |
| --- | --- | --- |
| COD1, UO | None, own value 80 | `cg_fov` in `Main\config.cfg`, `uo\uoconfig.cfg` |
| COD2 | None, 80 | Renderer DLL. The hook calls two functions of the game EXE without changing it (player agreed 2026-12-29) |
| MW2, MW3 | None, 65 | Game EXE, one address and one number |
| COD4, WaW | None, 65 | `ddraw.dll`, `faultrep.dll` |
| BO1 | 65 to 80 in its files, a script seems to reset it at level start (CODE) | `XINPUT1_3.dll` |
| Ghosts, AW | Only shown in multiplayer, 65. Our mod shows it in the campaign menu too, up to 105, applies and remembers it | `hid.dll` |
| BO2 | Reported as 65 to 90, not seen | None |
| BO3 | 65 to 120, the mod needs 120 | None |
| IW | "FOV Scale", 64 to 120 in its own counting | None |

Width from a 16:9 width: 2 x atan(tan(width / 2) x wide ratio / (16/9)).

**Limits:** MW2 and MW3: counts from the next mission, a saved game keeps its own, some missions set 65 themselves. UO: the closing scene of the last mission sets 80. The mouse feels faster at a higher FOV (not in BO1, CODE), weapons and arms look further away. Not tried: aiming, scopes, mounted guns, vehicles, cutscenes, the start of COD4's AC-130 mission, AW's edge effect while healing.

## Window
The player approved the design on 2026-12-29. **Change the look only when asked.**
- At the top only the title, and the year as a watermark. No status line, campaign line, explanation box, disclaimer, multiplayer or ban warning (the README has the warnings). Results and errors take the place of the small line above the buttons.
- `shared/Menu.cs` window, `shared/Theme.cs` colors, fonts, buttons, `shared/FovSlider.cs` slider, `games/<ID>/Title.cs` texts.

## Test
`tests/test-window.ps1 -Game MW3 -Work <new folder> [-Old <installer>]` checks the window; `-Old` also the step from an older public installer. `tests/test-fov-kept.ps1 -Game Ghosts|AW -Work <new folder>` checks that the number survives (these two only). The FOV edits themselves: COD1, UO, COD2 have `test/fov.ps1`; MW2 and MW3 `experiments/fov-installer/research/<ID>/test-fov.ps1` (patch data, and `registration.py` steps through the game's registration code), BO1 `experiments/fov-installer/research/BO1/test/test-fov.ps1 -Stock <exe> -Work <folder>` (529 checks in a stand-in, two minutes). Older sources lie beside those three: check first which files they use. BO3: build the installer again after every build of `d3d11.dll`, otherwise its test reports 8 failures.
