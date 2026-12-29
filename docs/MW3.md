# Modern Warfare 3 (2011) campaign handoff

**In release 0.5.2, December 29, 2026,** installer replaced the same day to add the [FOV slider](FOV.md), which is not confirmed in this game. Installer 1.3, `BE796FCE`. The HUD correction is part of the patch now and has no button of its own. Only tested outside the game.

**Released in 0.5.1, confirmed by the player on December 26, 2026:** movies in 16:9 with black sides. See [movie builds](CUTSCENES.md#movie-builds-of-december-26-2026-afternoon).

**Confirmed in game at 5120 x 1440, including the HUD. Full campaign completed without issues. Other presets have file checks only.**

[Game profile](../games/MW3/MW3-Ultrawide.cs) / [Shared behavior and release steps](../HANDOFF.md)

Place `MW3-Ultrawide-patcher.exe` beside `iw5sp.exe`. The game must be closed before changes. The automatic backup is `iw5sp.exe.bak`. Keep the older `iw5sp.exe.original-24615914.bak` if present. When the new backup is absent, the next change copies the verified original to the new name and preserves the old file.

The menu reads `players2/config.cfg` and defaults to 32:9. The player-tested EXE matched the 32:9 HUD hash below. To verify another preset, compare the same view and crosshair before and after the HUD correction.

## Known issues

- None open. The bug report of December 26 and 27, 2026 has no item for this game.

## Full campaign (completed December 24, 2026)

The player reported finishing the campaign from start to finish without issues. Read-only checks before and after showed `iw5sp.exe` in their game folder matching the 32:9 with HUD hash below, so the playthrough used the current patch. Steam logged one session of 5 hours 13 minutes that day, which ended with exit code 0. **Full campaign Tested** is marked in the README, [release.ps1](../release.ps1) and the release notes.

This covers 32:9 at 5120 x 1440 only. If a later problem is reported, get the mission name and a screenshot, then the exit code from Steam's `logs/gameprocess_log.txt`.

## Verified MW3 Steam build

| Property | Value |
| --- | --- |
| Game | Steam app 42680, build 24615914, Windows x64 single-player |
| Executable size | 5,625,400 bytes |
| Original SHA-256 | `A97D2BBC7E495E4CF1A3B7E9A021E25B2C7B461D63F2B88D3CFE8782E8DC1023` |
| 32:9 with HUD SHA-256 | `384474C379A2D5CCAF16A8FCD77D153F37927B9439B67ED45A74FD85EA5EDFA1` |
| HUD operand | File offset `0x8CF0F`, `B5 A3 36 00` to `59 23 5C 00` |
| 32:9 aspect-only SHA-256 | `52CE866ED5830853CD4204ADB807B7713A5BD60A795EB62FE87F1E84326C8109` |
| Renderer constants | File offsets `0x1BCEF3` and `0x1BCFDC`, four-byte little-endian floats |
| Stock to 32:9 | `39 8E E3 3F` to `39 8E 63 40` at both offsets |
| Original backup | `iw5sp.exe.bak` |

## MW3 disassembly evidence

The aspect selector is one x64 function at RVA 0x1BDA40-0x1BDD4C. It writes the chosen ratio into [rbx+0x18] of a mode struct. Two branches write 16/9 as an immediate (mov dword ptr [rbx+0x18], 0x3FE38E39): the explicit 16:9 setting (0x1BCEF3) and Auto detection (0x1BCFDC). Auto computes floor(16 * height / width + 0.5) and picks 16:9 below 10. Every preset lands below 10 (3440x1440 to 7, 3840x1080 to 5), so Auto and explicit 16:9 are both covered. The 4:3 and 16:10 branches stay untouched. A later ucomiss compares the ratio against 4/3 (constant at RVA 0x3EF92C), so patching 16/9 does not change which legacy back-buffer table runs. Widths of 1280 and above resolve identically in both tables anyway.

Two further 16/9 copies exist in .rdata: 0x3F6CC8 (a cvar default table next to safeArea_adjusted_vertical) and 0x45C2D0 (a descending ratio table from 2.0 to about 1.52). Both are left untouched, like the MW2 numeric table at 0x3661D0. Detect() rejects any file whose two constants disagree or whose remaining bytes differ from the verified hash, so a manual single-offset hex edit fails closed.

## Upgrading and restoring

1. Close MW3. Place the current patcher beside `iw5sp.exe` and retain the original backup.
2. On stock files, **Apply patch** updates the aspect ratio and HUD. With an older patch, with or without the HUD fix, click **Update patch**. The result is the same as a fresh patch.
3. **Already applied** means the ratio, the HUD fix and the movie fix are all in place. They always go together. Until patcher 1.1 the HUD fix had its own button, only because it began as a separate preview to compare against. There was no technical reason, and the player asked for the same buttons as the other games on December 26, 2026.
4. **Restore original** removes both changes and retains the verified backup. Use the current patcher to restore, since older aspect-only tools reject the added HUD edit.

## Implementation

The correction updates a single operand in the campaign placement calculation. The original aspect edits remain at file offsets `0x1BCEF3` and `0x1BCFDC`. Earlier experiments that redirected renderer width reads caused horizontal bands. Do not reintroduce those changes.

The earlier notes dismissed the screen placement initializer at RVA `0x8DA80` as menu-only. A caller trace on the original backup links it to the crosshair.

- The initialization at `0x8DD00` sets up three layouts. The call at `0x8DE5C` passes `0x717330` with the wide flag set. The alternate layout at `0x7173A0` uses a different branch.
- `0x8D8F0` selects between those layouts. Code using the crosshair settings (`cg_drawCrosshair` and `cg_crosshairDynamic`) calls the selector at `0x3E1AC` and `0x3E32C`. The first path passes equal source width and height and alignment 2 to `0x78540`, which reaches `0x8D020` via `0x8CEF0`. Centering uses half the true width. Size uses the placement scale at offsets 0 and 4.
- The wide branch reads active aspect at `0x64FE6C`, checks for at least 1.6, then independently divides width by a fixed 16:9 value at `0x3F7EC8`. Its result feeds both the horizontal scale and inverse scale. At 5120 x 1440 the predicted scales are 6 horizontally and 3 vertically.
- The patcher changes the displacement at file offset `0x8CF0F` from `B5 A3 36 00` to `59 23 5C 00`. The existing division at RVA `0x8DB0B` then reads the active aspect already checked by the branch. The predicted horizontal scale becomes 3. The other branches and shared constants are unchanged. See [HUD-STRETCH-METHOD.md](HUD-STRETCH-METHOD.md).

## Reproduce the checks

Run from the project root in PowerShell 7. Supply a clean original or its verified backup. Omit `-UseRelease` to test a fresh build. The tests work on disposable copies.

```powershell
.\build.ps1 -Game MW3
$stock = 'C:\path\to\iw5sp.exe'
pwsh -NoProfile -File games/MW3/test-mw3.ps1 -OriginalFile $stock -UseRelease
pwsh -NoProfile -File tests/test-backup.ps1 -Game MW3 -OriginalFile $stock -UseRelease -Preview
```

## Notes on the code

- **`MovieEdits`:** each line is file offset, original bytes, new bytes. In this code section the RVA is the file offset + `0xC00`. The function starts at RVA `0x1A16F0`.
- **Keep the form of these lines.** `test-mw3.ps1` reads them out of `MW3-Ultrawide.cs` with a search pattern: six capital hex digits, then two groups of small hex digits, in one pair of quotes.
- **What the movie edits do:** they swap the two reads of the screen size, at RVA `0x1888678` and `0x188867C`, and swap the 16:9 number at `0x3F7EC8` with the pixel shape at `0x18886A0` in the calculation. The other ten lines swap registers, so that x and y, and width and height, change places.
- **`SetRatio`** must not change `0x3F7EC8`. The movie function needs the original 16:9 there.
