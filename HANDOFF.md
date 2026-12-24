# COD Ultrawide - maintainer handoff

Start with [README.md](README.md) for downloads and setup. [build.ps1](build.ps1) compiles seven standalone Windows x64 patchers using C# and Windows Forms. The menu and presets live in [MW2-Ultrawide.cs](MW2-Ultrawide.cs). The compiler selects the game at build time. Each patcher works independently.

## Current verification

| Campaign and single-player EXE | Additional source and compiler symbol | Test script | Passing checks |
| --- | --- | --- | --- |
| MW2 (2009) `iw4sp.exe` | Default build | `test.ps1` | 16 on a Steam backup copy |
| MW3 (2011), Experimental `iw5sp.exe` | `MW3-Ultrawide.cs` with `MW3` | `test-mw3.ps1` | 20 on a Steam backup copy |
| Black Ops (2010) `BlackOps.exe` | `BO1-Ultrawide.cs` with `BO1` | `test-bo1.ps1` | 27 on a signed Steam file copy |
| Black Ops II (2012) `t6sp.exe` | `BO2-Ultrawide.cs` with `BO2` | `test-steam.ps1 -Game BO2` | 22 on a Steam copy |
| COD4 (2007) `iw3sp.exe` | `WaW-Ultrawide.cs` and `COD4-Ultrawide.cs` with `COD4` | `test-cod4.ps1` and `test-steam.ps1 -Game COD4` | 37 simulated + 24 Steam |
| World at War (2008) `CoDWaW.exe` | `WaW-Ultrawide.cs` with `WAW` | `test-waw.ps1` and `test-steam.ps1 -Game WaW` | 31 simulated + 24 Steam |
| Ghosts (2013) `iw6sp64_ship.exe` | `Ghosts-Ultrawide.cs` with `GHOSTS` | `test-steam.ps1 -Game Ghosts` and `test-ghosts.ps1` | 26 on a signed Steam copy + 18 simulated |

The table covers 245 checks. The menu and backup suite adds 15 checks per game. Both the source and release runs passed all 350 checks (264 on Steam copies and 86 synthetic). Use [test-all.ps1](test-all.ps1) with the [README example](README.md#build-and-test) to repeat the 17 suites. Run each test in a separate PowerShell 7 process. Add `-UseRelease` to test the root EXEs. The Ghosts simulation always builds a temporary fixture-only tool. Use disposable copies for manual tests. Opening the menu must never create a backup or patch a game. See the MW3 section for the known 32:9 HUD issue.

### Shared menu

Every EXE uses `MenuWindow` in [MW2-Ultrawide.cs](MW2-Ultrawide.cs). The five choices, preview, backup status and Apply/Restore controls are shared. Keep the game title, installation hints, warnings and backup names game-specific. An active patch selects its own preset. On a stock file MW2 and BO1 read `players/config.cfg` and MW3 reads `players2/config.cfg` for a resolution preference. The fallback is 32:9, also the initial preset for the other four games.

## Ghosts (2013) campaign

[Ghosts-Ultrawide.cs](Ghosts-Ultrawide.cs) defines the single-player Steam build. Compile with `GHOSTS` only for normal use. The portable tool checks a sibling `iw6sp64_ship.exe` and defaults to 32:9. It does not touch player profiles or multiplayer. The first patch creates `iw6sp64_ship.exe.original-24723416.bak` in the game folder.

| Property | Value |
| --- | --- |
| Campaign | Steam app 209160, build 24723416, x64 |
| File size | 13,016,568 bytes |
| Original SHA-256 | `E9F62F2B780D2DCE8180F4B5FD9F0022E10C9F2596CC8066128C21169B74F110` |
| 32:9 SHA-256 | `FCA02545D2A117ECF61C7AFA475363299805A01DD0BB2F162F40E354A07E308B` |
| Candidate aspect ratio | File offset `0x6C27C0` in `.rdata`, VA `0x1406C43C0` |
| Stock to 32:9 | `39 8E E3 3F` to `39 8E 63 40` |

The signed campaign file contains one exact 16:9 single matching the [WSGF Ghosts report](https://www.wsgf.org/dr/call-duty-ghosts). That report describes a 21:9 fix. The runtime reference to this constant and 32:9 behavior remain unconfirmed. Never search and replace all matches in a newer build. Verify the layout, original hash and exact outputs independently before supporting it.

The 26 real-file checks exercise direct 32:9, all five presets, backup, rejection of unknown changes, missing and corrupt files, stale state, decoys and exact restore. The 15 menu checks also cover blocked backup paths and preservation across switch, restore and reapply. The installed file was only read. Next, compare a campaign viewpoint at 16:9 and 5120 x 1440, testing Auto and Wide 16:9 separately. Inspect proportions, peripheral view, HUD placement, aiming, menus and cutscenes before reconsidering the Experimental label.

[test-ghosts.ps1](test-ghosts.ps1) defines `GHOSTS_TEST` as well as `GHOSTS` for 18 synthetic checks using an 8 KiB non-executable sample. Its offset and hash are unrelated to Steam. Never distribute the synthetic tool. Use `test-backup.ps1 -Game Ghosts -OriginalFile 'C:\path\to\iw6sp64_ship.exe' -UseRelease -Preview` for real menu previews.

## Automatic backup and restore

All seven games use `ChangeFromBackup` and `Stage` in [MW2-Ultrawide.cs](MW2-Ultrawide.cs). Keep the seven names in the [recovery table](README.md#switch-or-undo) compatible with existing installs. The menu shows the expected filename before first apply and verifies an existing backup on open. Merely opening the menu must never create a file.

On first apply, verify the unpatched bytes, write a unique temporary file beside the game, flush it to disk and verify its hash. Rename it to the permanent backup with a non-overwriting move. Reopen the backup with a read lock that blocks writes and deletion, verify it and build the new output from those bytes. Stage the output, check that the target is unchanged and replace it. The lock lasts through the final verification. Restoration keeps the backup. For unrecognized COD4 and WaW sizes the saved hash confirms consistency with the original input only.

[test-backup.ps1](test-backup.ps1) exercises the menu on disposable copies. Run each of the seven games in a fresh process as shown in the README. Use `-UseRelease` for the root EXEs and `-Preview` to render the initial and patched windows under `bin`. The suite checks the title, controls, preset list, default and layout, first apply, reopening, switching, restore and reapply. It covers blocked backup paths, missing or corrupt backups (including same-size corruption) and a locked target. A failed replacement must leave the game and backup intact and remove staged files. Preserve the original backup timestamp and contents across these actions. A patched file must never become a replacement backup.

## Experimental Black Ops (2010)

[BO1-Ultrawide.cs](BO1-Ultrawide.cs) defines a single-player build profile for the one-offset implementation in [MW2-Ultrawide.cs](MW2-Ultrawide.cs). Compile with `/define:BO1`. Keep Experimental in the filename, title and menu until in-game behavior is confirmed. The patcher targets only a sibling `BlackOps.exe`. No multiplayer support or installation search.

| Property | Value |
| --- | --- |
| Steam | App 42700, build 87954, 32-bit game, 8,101,944 bytes |
| Signed original SHA-256 | `5F7E83FA34090B0162C70EF8689452EAEE7F2225E83DF62703E9202EE3209549` |
| 32:9 SHA-256 | `1A3654C75A959D1E30881348CD68952ADEFCAE6DE258DEB1A96DD4B7E3169437` |
| Renderer float | File offset `0x7603CC`, VA `0xB613CC`, stock `39 8E E3 3F`, 32:9 `39 8E 63 40` |
| Backup | `BlackOps.exe.original-87954.bak` |

The `r_aspectRatio` selector has four entries. Auto selects the 16:9 branch for ultrawide modes when the derived height for a width of 16 is below 10. Wide 16:9 selects that branch directly. Both reach the same load at file offset `0x2B5D95`. Standard and Wide 16:10 load separate values. Verify all references again before accepting another build. Never scan and replace all matches.

The file must match the full stock hash after normalizing a recognized preset in memory. The backup must match the stock hash as stored. The tool reads `players/config.cfg` for a supported `r_mode` if available. No config was present on the inspected installation, so the initial selection was 32:9.

[test-bo1.ps1](test-bo1.ps1) runs the shared suite with an independent Black Ops profile. The 27 checks include all five exact outputs, backup preservation, restoration, an MP decoy and rejection of modified or incompatible files. A separate menu test on a copy applied 3440 x 1440, switched to 5120 x 1440 and restored the signed original byte for byte. The installed game was left untouched.

Next, test launch and the same campaign viewpoint at 16:9 and 5120 x 1440. Check Auto and Wide 16:9, aiming, HUD, menus and cutscenes. The aspect patch does not add missing resolutions. Record any display mode issues separately. Restore the backup if the game will not start.

## World at War, COD4 and Black Ops II

**World at War (2008) is Experimental.** A player reported that the campaign would not launch after patching. If this happens, close the game and select **Restore original**. The cause is still unknown.

All three single-player tools remain experimental. File tests used disposable copies after Steam finished installation. Each file contains one exact 16:9 single-precision value (`39 8E E3 3F`) in `.rdata`. The 32:9 preset replaces it with `39 8E 63 40`. The offset is confirmed for the file layout only. Campaign rendering and launch behavior are still unverified.

| Title | Steam app / build | Bytes | File offset | Single-player EXE and backup suffix |
| --- | --- | --- | --- | --- |
| World at War 1.7 campaign | 10090 / 252004 | 5,902,336 | `0x4AFAC0` | `CoDWaW.exe` + `.ultrawide.bak` |
| COD4 (2007) campaign | 7940 / 2737681 | 3,035,136 | `0x2C7E14` | `iw3sp.exe` + `.ultrawide.bak` |
| Black Ops II campaign | 202970 / 26246181 | 11,127,288 | `0x724C60` | `t6sp.exe` + `.original-26246181.bak` |

[WaW-Ultrawide.cs](WaW-Ultrawide.cs) and [COD4-Ultrawide.cs](COD4-Ultrawide.cs) check the hash of the original or saved backup for either game's tested size, then require the scanner to agree on the offset. It requires a 32-bit x86 PE, game and aspect-setting markers and one aligned 16:9 float in initialized non-executable data with 4:3 and 16:10 within 512 bytes. COD4 additionally rejects dense ratio tables. For other sizes require the single-player executable name marker. Reject a match at the Steam offset or with the last raw section ending at the Steam file size, since a length change could otherwise skip hash validation. The regression suites cover appended data, missing single-player markers and older patches. For an ambiguous older patch with a matching backup, allow restoration only. Disable further patching after restoration. Other scanner matches show an unverified-version warning. A scanner match alone cannot authenticate a build. Preserve the original backup names for compatibility.

[BO2-Ultrawide.cs](BO2-Ultrawide.cs) uses the shared one-offset implementation with the signed campaign file. The constants immediately following 16:9 are 16:10 and 4:3. The menu defaults to 32:9. Leave binary profiles, `t6mp.exe` and `t6zm.exe` alone. Reject any unknown file after normalizing the selected ratio.

[test-steam.ps1](test-steam.ps1) records the independent original and 32:9 SHA-256 values for each game. It checks exact output for all five presets, switching, direct 32:9 application, invalid backups, modified files, decoys and restoration. The original v1.0.0 WaW and COD4 patchers passed 21 checks each with `-LegacyScanner`. Current COD4 and WaW tests also verify rejection of same-size edits and modified files with an extra byte, including the absence of a backup after rejection. Each real-file suite now has 24 checks. BO2 has 22 checks. Use the default suite for new builds. Keep the synthetic tests for malformed or ambiguous input.

Menu tests on copies applied 3440 x 1440, switched to 5120 x 1440 and restored each original byte for byte. Keep Experimental until a campaign launches and a 16:9 versus 32:9 comparison confirms object proportions, peripheral view, HUD and aiming. Check Auto and Wide 16:9 separately. Record cutscene or menu limitations and verify normal operation after restore.

## Release procedure

Use [michael31655/COD-Ultrawide](https://github.com/michael31655/COD-Ultrawide). Keep one standalone EXE per game. Attach all seven current tools to each release and preserve asset names for the README links.

The v1.0.0 release includes all seven tools, including Ghosts and the revised COD4 and WaW scanners. All six experimental tools have passed file checks on real Steam copies. Keep those labels until in-game checks pass. Use the GitHub connector and GitHub Actions for release work, without screen access.

1. For a new game, update the build, `release.ps1` asset list and notes, README, handoff, tests and ignore rules together. Label each campaign download with its single-player EXE in the README and release notes. Exclude multiplayer and separate Zombies executables. Never publish backups, game files, personal paths or the retired MW2 prototype.
2. Run `.\release.ps1` for local preparation. It builds seven outputs under `bin` and prints SHA-256 hashes. Test the builds and the menu. Copy changed EXEs into the repository root and rerun all tests with `-UseRelease`. A fresh compile may change the PE timestamp and module ID.
3. When editing [v1.0.0](https://github.com/michael31655/COD-Ultrawide/releases/tag/v1.0.0), leave the original tag intact. Its automatic source archives contain the initial MW2 version. Link the exact source commit for the attached tools in the notes. Retain unchanged assets and verify all published names and digests against the tested root copies.
4. Only for an authorized new release, use a clean checkout synced to remote main and authenticated GitHub CLI. Run `.\release.ps1 -Publish -Tag vX.Y.Z` with an unused numeric tag. This verifies the seven root binaries against the current commit and attaches those exact files without rebuilding. Compare published hashes to that run's output.

## Modern Warfare 2

The original goal was a usable 5120 x 1440 display in MW2 (2009) single-player. The game was already rendering at that resolution with `r_aspectRatio` on `auto`, but the engine selected the 16:9 constant. A generic widescreen utility had failed. The first local prototype applied 32:9 to a fixed installation path. It is retired and deliberately excluded from Git.

The current tool is portable. It offers five presets, shows the installed state, previews the proportions and restores the original. Preserve the requirement that **only the copy of iw4sp.exe beside the patcher can be changed**. Opening the menu must never modify the game.

The last inspected installation had the legacy 32:9 patch and an intact original backup. The new version recognizes both. Recheck local state before making changes. We have verified the file operations and menu behavior. We have no confirmed visual gameplay test yet.

### MW2 build and tests

1. Use a fresh PowerShell 7 session on 64-bit Windows with .NET Framework 4.x. Run `.\build.ps1`. The compiler is under `%WINDIR%\Microsoft.NET\Framework64\v4.0.30319`. The build uses UTF-8 input, optimization, x64 and a Windows GUI entry point.
2. Close MW2. Run `.\test.ps1 -OriginalFile 'C:\path\to\iw4sp.exe.original-25374375.bak'`. An unmodified `iw4sp.exe` also works. This rebuilds, verifies the supplied file, copies it to a temporary directory and exercises the real patcher methods. The supplied file is never written. Use a new shell for a second run because the test loads an assembly by name.
3. Confirm all 16 checks pass. For UI edits, put a copy of the original named `iw4sp.exe` beside a test build in a separate folder. Verify missing-file behavior, apply, switch between two 21:9 options, restore, and restart. Inspect the preview and labels at normal and high DPI.
4. The build leaves the repository root executables unchanged. After testing a release, copy the tested binary from `bin` to the root and refresh the screenshot if the interface changed. Review tracked files before publishing. Never include a game executable, backup, local configuration, save, log or personal path.

### MW2 code map

| Symbol | Behavior and maintenance notes |
| --- | --- |
| `Preset`, `Game.Choices` | Labels are display families. The stored value is the single-precision width divided by height. Only combine resolutions with identical proportions. |
| `Game.Preferred()` | Reads local `players/config.cfg` for `r_mode` when unpatched. Falls back to the last preset, currently 32:9. Keep that ordering or update the fallback and tests. |
| `Game.Detect()` | Returns -1 for stock or a zero-based preset index. Validates the recognized ratio, resets it to 16:9 in memory and checks the full original hash. Unknown changes fail closed. |
| `Game.Change(expected, selection)` | Requires the game to be closed and the detected state to match. Selection -1 restores. Generates every output from a verified backup, checks a same-directory temporary file, calls `File.Replace` and verifies the result. |
| `MenuWindow` | Uses -2 for an incompatible or missing game. `LoadState` updates the installed status, `RefreshButtons` gates actions, `DrawPreview` draws a 16:9 center and wider sides, and `RunChange` handles button clicks. |

### Verified MW2 Steam build

| Property | Value |
| --- | --- |
| Game | Steam app 10180, build 25374375, Windows x64 single-player |
| Executable size | 4,480,056 bytes |
| Original SHA-256 | `2F8C9CFDA1B8C0FB308FD9719577154E8222FC7654F5E8F1BF54579BCA69D805` |
| 32:9 SHA-256 | `B541A95A469C727173C8F7BFAF3ED6AD630D6650D33EB5EF9429ADA14C0BA7E6` |
| Renderer constant | File offset `0x384088`, four-byte little-endian float |
| Stock to 32:9 | `39 8E E3 3F` to `39 8E 63 40` |
| Original backup | `iw4sp.exe.original-25374375.bak` |

Two copies of the original float exist. Inspection of the aspect selector identified a reference to `0x384088` alongside the 4:3 and 16:10 branches. Leave the numeric table at `0x3661D0` untouched. A global byte replacement would change both. The signature becomes invalid when the game binary changes. Restoration was verified against the complete original hash.

### MW2 verification record and next work

- The automated suite checks folder isolation with a decoy working directory, config preferences, all five exact outputs, backup preservation, the legacy hash, stale state rejection, restoration, backup corruption and unknown modifications.
- Earlier menu tests used disposable copies and exercised Apply at 3440 x 1440, switching to 5120 x 1440 and restoring. Missing-file and already-applied states were inspected. The suite now includes missing-backup rejection on a patched copy.
- Next, validate a reproducible in-game viewpoint at 5120 x 1440 against a 16:9 baseline. Compare object proportions, peripheral view, aiming, menus, HUD and cutscenes. Record observations separately from file-level tests. Close the game after a test.
- When adding a preset, retain recognition of existing installed values and update the independent ratios and index expectations in `test.ps1`. The two 21:9 modes reduce to 64:27 and 43:18.
- If Steam updates the executable, work on a clean copy. Verify the new build, size, hash and renderer reference independently. Use separate backup names and test fixtures for each supported build. Keep rejection of unknown files and preserve old restore support.

## Modern Warfare 3

**Modern Warfare 3 (2011) is Experimental.** At 5120 x 1440, the campaign world renders at the correct aspect ratio, but the HUD and crosshair still stretch horizontally. The public patcher changes the world aspect ratio only. Keep MW3 Experimental until the HUD, aiming, menus and cutscenes have been checked in game.

Ultrawide for the original Modern Warfare 3 (2011) single player, same presets and portable workflow as MW2. Compile MW2-Ultrawide.cs and MW3-Ultrawide.cs together with /define:MW3. The profile uses fixed offsets and a known original hash. `Preferred()` reads `players2/config.cfg`. That file was absent on the reviewed installation. If the file or a supported resolution is missing, the menu defaults to 32:9. Check the selected preset before applying.

### Verified MW3 Steam build

| Property | Value |
| --- | --- |
| Game | Steam app 42680, build 24615914, Windows x64 single-player |
| Executable size | 5,625,400 bytes |
| Original SHA-256 | `A97D2BBC7E495E4CF1A3B7E9A021E25B2C7B461D63F2B88D3CFE8782E8DC1023` |
| 32:9 SHA-256 | `52CE866ED5830853CD4204ADB807B7713A5BD60A795EB62FE87F1E84326C8109` |
| Renderer constants | File offsets `0x1BCEF3` and `0x1BCFDC`, four-byte little-endian floats |
| Stock to 32:9 | `39 8E E3 3F` to `39 8E 63 40` at both offsets |
| Original backup | `iw5sp.exe.original-24615914.bak` |

### MW3 disassembly evidence

The aspect selector is one x64 function at RVA 0x1BDA40-0x1BDD4C. It writes the chosen ratio into [rbx+0x18] of a mode struct. Two branches write 16/9 as an immediate (mov dword ptr [rbx+0x18], 0x3FE38E39): the explicit 16:9 setting (0x1BCEF3) and Auto detection (0x1BCFDC). Auto computes floor(16 * height / width + 0.5) and picks 16:9 below 10; every preset lands below 10 (3440x1440 to 7, 3840x1080 to 5), so Auto and explicit 16:9 are both covered. The 4:3 and 16:10 branches stay untouched. A later ucomiss compares the ratio against 4/3 (constant at RVA 0x3EF92C), so patching 16/9 does not change which legacy back-buffer table runs; widths of 1280 and above resolve identically in both tables anyway.

Two further 16/9 copies exist in .rdata: 0x3F6CC8 (a cvar default table next to safeArea_adjusted_vertical) and 0x45C2D0 (a descending ratio table from 2.0 to ~1.52). Both are left untouched, like the MW2 numeric table at 0x3661D0. Detect() rejects any file whose two constants disagree or whose remaining bytes differ from the verified hash, so a manual single-offset hex edit fails closed.

### MW3 review and next work

- Reviewed the Qwen implementation against a signed original Steam backup. Both immediate values feed the same renderer field. The installed 32:9 file matched the predicted output byte for byte. Only four individual bytes changed across the two floats. No blocking file-level issue was found.
- The 20 checks cover original hash validation, folder isolation, opening without writes, resolution preferences and fallback, all five two-offset outputs, switching, backup preservation, missing or corrupt backups, both partial-patch directions, unrelated modifications and full restoration.
- A GUI test on a disposable copy verified startup without a backup, applying 3440 x 1440, switching to 5120 x 1440 and restoring the original bytes. The live game was never patched by these tests.
- For any HUD candidate, compare the same viewpoint at 16:9 and ultrawide. Check HUD, aiming and cutscenes and account for any local ReShade configuration. Close the game after testing. If Steam updates the executable, validate both renderer offsets and the full new hash before supporting another build.
