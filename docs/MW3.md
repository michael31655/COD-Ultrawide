# MW3: Modern Warfare 3 (2011)

Builds, hashes and what the player confirmed: `docs/TODO.md`. Evidence words: `AGENTS.md`. Edges and scripts shared with `docs/MW2.md`: read its "Hard edges" and "Code facts".

## Identity
- EXE `iw5sp.exe`, Steam app 42680, build 24615914, x64, 5,625,400 bytes. Not encrypted. Settings `players2/config.cfg`, fallback 32:9.
- Stock SHA-256 `A97D2BBC7E495E4CF1A3B7E9A021E25B2C7B461D63F2B88D3CFE8782E8DC1023`. At 32:9: ratio only `52CE866ED5830853CD4204ADB807B7713A5BD60A795EB62FE87F1E84326C8109`; with HUD (0.5.0) `384474C379A2D5CCAF16A8FCD77D153F37927B9439B67ED45A74FD85EA5EDFA1`; with HUD, movies, edges, own FOV (0.8.0) `F24970D8DCD18081EE2C8EFB550B96283C90BFCAE1DED18416C2ECA4E405CB7D`.
- Only `iw5sp.exe` changes: no mod file, no log. Backup `iw5sp.exe.bak`; keep an older `iw5sp.exe.original-24615914.bak`.

## Method
| Edit | Place | Change |
| --- | --- | --- |
| Ratio | File `0x1BCEF3` (explicit 16:9) and `0x1BCFDC` (Auto) | `39 8E E3 3F` to `39 8E 63 40` |
| HUD | File `0x8CF0F` | `B5 A3 36 00` to `59 23 5C 00` |
| Movies | 14 places, function at RVA `0x1A16F0` | Bars at the sides |
| Edges | 5 edits, window function `0x1402B0A70`, spare room at file `0x3E1C10` | As MW2 |
| FOV | One address, one number (`Fov.cs`) | Counts from the next mission |

- All parts go in together. The HUD fix had its own button until 1.1 only because it began as a separate preview; the player asked for the same buttons as the other games. **Restore original** removes everything; older ratio-only tools reject the HUD edit, so restore with the current one.
- SEEN at 5120 x 1440: full campaign finished without issues on 2026-12-24 with ratio and HUD (EXE hash checked before and after; one Steam session of 5 h 13 min, exit code 0). Movies in 16:9 with black sides 2026-12-26. Other presets: file checks only.
- If a problem is reported: mission, screenshot, exit code from Steam's `logs/gameprocess_log.txt`.

## Never
- Never redirect the renderer's width reads: gave severe horizontal bands.
- Never change the 16:9 at RVA `0x3F7EC8` (`SetRatio` neither): shared, and the movie function needs it. Leave `0x3F6CC8` (settings default table, next to `safeArea_adjusted_vertical`) and `0x45C2D0` (ratio table 2.0 to about 1.52).

## Open issues
None in the bug report.
- **Hard edges where 16:9 ends** (main menu SEEN in the player's screenshot `20261226145327_1`, the rest CODE): fix built, TESTED, not SEEN; the public 0.5.2 still has them. Same look as in MW2.
- **FOV slider**, and the HUD fix without its own button (since 0.5.2): TESTED only. One start is enough for the second.
- **Not known:** gas masks and vehicle screens here are drawn by compiled mission scripts; their alignment was not read. The player finished at 32:9 without a remark.

## Hard edges at 16:9
| Part | Name | With the fix |
| --- | --- | --- |
| Main menu painting | `back...` | As MW2 |
| Main menu smoke | `mw2_...`, 1708 wide | As MW2 |
| Javelin frame: Goalpost (`hamburg`), Black Tuesday (`ny_manhattan`), Iron Lady (`paris_ac130`) | `hud_javelin_bg` | As MW2 |
| Gas mask, where a menu draws it | `gasmask...` | As MW2 |

TESTED: 1,460 cases, 68 differ, all from the table. The edit also handles `white` and `anim...` as in MW2 (CODE); no fault with them was recorded here. The "before" picture equals the player's screenshot.

## HUD placement
Scale of the wide layout, W x H screen, A active ratio:

| | Ratio only | With HUD fix |
| --- | --- | --- |
| Horizontal | min(W, W / (16/9) x (4/3)) / 640 = 6 at 5120 x 1440 | min(W, W / A x (4/3)) / 640 = 3 |
| Vertical | H / 480 = 3 | H / 480 = 3 |

Arithmetic matched within 0.000002 at nine resolutions, if A = W / H. Other layouts and alignment modes may differ.
- The start code at `0x8DD00` sets up three layouts. The call at `0x8DE5C` passes `0x717330` with the wide flag; the alternate `0x7173A0` uses another branch. `0x8D8F0` selects between them; crosshair code (`cg_drawCrosshair`, `cg_crosshairDynamic`) calls it at `0x3E1AC` and `0x3E32C`, the first with equal source width and height and alignment 2 to `0x78540`, then `0x8CEF0`, `0x8D020`. Centering uses half the true width, size the scales at offsets 0 and 4.
- The wide branch (in `0x8DA80`; earlier notes called it menu-only, but a caller trace links it to the crosshair) reads the active ratio at `0x64FE6C`, checks for at least 1.6, then divides by the fixed 16:9 at `0x3F7EC8`. The HUD edit makes the division at RVA `0x8DB0B` read the active ratio instead. The result feeds both the horizontal scale and its inverse.

## Movies
Launch `startup`. 19 loading movies from `prologue_select_load`, `sp_intro_load` to `sp_dubai_load`. Check: `india_flashback_1_1` to `_5_1`, `payback_fade`, `ugv_startup`, `opening`. Leave alone: small ones such as `castle_tv`, `dubai_pip01`, `london_football`. Live scenes: not checked.
- The function (`0x1401A16F0` to `0x1401A1888`) used the full width, height = smaller of H and W x pixel shape / 1.7778. The edits swap the two reads of the screen size (RVA `0x1888678`, `0x188867C`) and, in the calculation, the 16:9 at `0x3F7EC8` with the pixel shape at `0x18886A0`; the other ten swap registers so x and y, width and height change places.

## FOV
As MW2 (`docs/MW2.md`, FOV: same kind of setting, limits and reasons). Differences:
- **Edit:** operand at file `0x49D70`, `D8 97 39 00` to `00 FC FF FF`; our number at file `0x49974` (stock `CC CC CC CC`). It also gives `cg_fov1` (second split-screen player) the new default. The stored 65 at file `0x3E2F4C` has four other readers: never change it. The one way to take a new default from a file (flag `0x8000`) needs a byte at `0x14268BBFA` that the code only ever clears.
- `cg_fov` registered at `0x14004A951`; view function `0x140069E60`; scripts have a "lerp FOV" method (`0x14015ACC0`) that writes its target for good.
- **Missions whose scripts set their own number or 65:** hamburg, hijack, innocent, london, ny_manhattan, paris_ac130 (55 in the AC-130), paris_b, payback, prague_escape, rescue_2, warlord, berlin; ny_harbor reads ours. None in intro, castle, dubai, prague, paris_a.
- Special Ops uses the same EXE, so it gets the FOV too, co-op included.
- Keep the FOV table in `Fov.cs`: `test-mw3.ps1` reads six-digit edits from `MW3-Ultrawide.cs`. It finds `Change` by name, so do not overload `Change`.

## Code facts
- `MovieEdits`, `EdgeEdits`: file offset, original bytes, new bytes; RVA = file offset + `0xC00` in the code section, + `0x1200` in `.rdata`. **Keep the form of the lines:** `test-mw3.ps1` finds them in `MW3-Ultrawide.cs` by pattern (six capital hex digits, two groups of small hex digits, one pair of quotes).
- Ratio selector: RVA `0x1BDA40` to `0x1BDD4C`, writes to `[rbx+0x18]` of the mode structure. Auto takes floor(16 x height / width + 0.5) and picks 16:9 below 10; every preset lands there (3440 x 1440 gives 7, 3840 x 1080 gives 5). A later comparison uses 4:3 (RVA `0x3EF92C`), so the edit does not change which back-buffer table runs; from 1280 wide both give the same.
- `Detect()` rejects a file whose two ratio constants disagree or whose other bytes differ from the known hash: a hand edit at one offset is refused.

## Build and test
`.\build.ps1 -Game MW3`, then with a clean original or its verified backup `games/MW3/test-mw3.ps1 -OriginalFile <iw5sp.exe> [-UseRelease]` and `tests/test-backup.ps1 -Game MW3 -OriginalFile <iw5sp.exe> [-UseRelease] -Preview`. To check another preset in the game, compare the same view and crosshair.
