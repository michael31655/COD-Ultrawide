# Modern Warfare 2 (2009) campaign handoff

**In release 0.5.2, December 29, 2026,** installer replaced the same day to add the [FOV slider](FOV.md), which is not confirmed in this game. The player's copy is set to 105 since 3:18 PM Eastern, not started since. Installer 1.2, `36E9099B`. No new fixes. The new installer window.

**Released in 0.5.1, confirmed by the player on December 26, 2026:** movies in 16:9 with black sides. See [movie builds](CUTSCENES.md#movie-builds-of-december-26-2026-afternoon).

**Confirmed working in game. The player completed the full campaign with the patch installed and no issues (reported December 24, 2026). The resolution and preset were not specified.**

[Game profile](../games/MW2/MW2-Ultrawide.cs) / [Shared behavior and release steps](../HANDOFF.md)

Place `MW2-Ultrawide-patcher.exe` beside `iw4sp.exe`. The game must be closed before changes. The automatic backup is `iw4sp.exe.bak`. Keep the older `iw4sp.exe.original-25374375.bak` if present. When the new backup is absent, the next change copies the verified original to the new name and preserves the old file.

The original goal was a usable 5120 x 1440 display in MW2 (2009) single-player. The game was already rendering at that resolution with `r_aspectRatio` on `auto`, but the engine selected the 16:9 constant. A generic widescreen utility had failed. The first local prototype applied 32:9 to a fixed installation path. It is retired and deliberately excluded from Git.

The current tool is portable. It offers five presets, shows the installed state, previews the proportions and restores the original. Preserve the requirement that **only the copy of iw4sp.exe beside the patcher can be changed**. Opening the menu must never modify the game.

## Known issues

- None open. The bug report of December 26 and 27, 2026 has no item for this game.

## Verified MW2 Steam build

| Property | Value |
| --- | --- |
| Game | Steam app 10180, build 25374375, Windows x64 single-player |
| Executable size | 4,480,056 bytes |
| Original SHA-256 | `2F8C9CFDA1B8C0FB308FD9719577154E8222FC7654F5E8F1BF54579BCA69D805` |
| 32:9 SHA-256 | `B541A95A469C727173C8F7BFAF3ED6AD630D6650D33EB5EF9429ADA14C0BA7E6` |
| Renderer constant | File offset `0x384088`, four-byte little-endian float |
| Stock to 32:9 | `39 8E E3 3F` to `39 8E 63 40` |
| Original backup | `iw4sp.exe.bak` |

Two copies of the original float exist. Inspection of the aspect selector identified a reference to `0x384088` alongside the 4:3 and 16:10 branches. Leave the numeric table at `0x3661D0` untouched. A global byte replacement would change both. The signature becomes invalid when the game binary changes. Restoration was verified against the complete original hash.

## MW2 verification record and next work

- The automated suite checks folder isolation with a decoy working directory, config preferences, all five exact outputs, backup preservation, the legacy hash, stale state rejection, restoration, backup corruption and unknown modifications.
- Earlier menu tests used disposable copies and exercised Apply at 3440 x 1440, switching to 5120 x 1440 and restoring. Missing-file and already-applied states were inspected. The suite now includes missing-backup rejection on a patched copy.
- For any later comparison, use a reproducible in-game viewpoint at 5120 x 1440 against a 16:9 baseline. Compare object proportions, peripheral view, aiming, menus, HUD and cutscenes. Record observations separately from file-level tests. Close the game after a test.
- When adding a preset, retain recognition of existing installed values and update the independent ratios and index expectations in `tests/test-single.ps1`. The two 21:9 modes reduce to 64:27 and 43:18.
- If Steam updates the executable, work on a clean copy. Verify the new build, size, hash and renderer reference independently. Use independent validation and test fixtures for each supported build. Keep rejection of unknown files and preserve old restore support.

## Reproduce the checks

Run from the project root in PowerShell 7. Supply a clean original or its verified backup. Omit `-UseRelease` to test a fresh build. The tests work on disposable copies.

```powershell
.\build.ps1 -Game MW2
$stock = 'C:\path\to\iw4sp.exe'
pwsh -NoProfile -File tests/test-single.ps1 -OriginalFile $stock -UseRelease
pwsh -NoProfile -File tests/test-backup.ps1 -Game MW2 -OriginalFile $stock -UseRelease -Preview
```

## Notes on the code

- **`MovieEdits`:** each line is file offset, original bytes, new bytes. In this code section the address in memory is file offset + `0xC00` + `0x140000000`.
- **Why the movie edits use `0x140367BD0`:** the movie function divided by the same 16:9 number that the ratio patch changes. The edits use the second, untouched copy instead. It is the one at file offset `0x3661D0`, so changing that copy would also break the movies.
- **Where the lines come from:** `experiments/movie-fix-tests/mv.py` builds and prints them for Modern Warfare 2 and 3, with the instruction behind each one. It also runs the edited functions on a copy in memory.
