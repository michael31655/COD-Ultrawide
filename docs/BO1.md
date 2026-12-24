# Black Ops (2010) campaign handoff

**Experimental. File-tested only.**

[Game profile](../games/BO1/BO1-Ultrawide.cs) / [Shared behavior and release steps](../HANDOFF.md)

Place `BO1-Ultrawide-patcher.exe` beside `BlackOps.exe`. The game must be closed before changes. The automatic backup is `BlackOps.exe.bak`. Keep the older `BlackOps.exe.original-87954.bak` if present. When the new backup is absent, the next change copies the verified original to the new name and preserves the old file.

Use the [shared one-offset implementation](../shared/SingleOffset.cs). Keep Experimental in the title and menu until in-game behavior is confirmed.

| Property | Value |
| --- | --- |
| Steam | App 42700, build 87954, 32-bit game, 8,101,944 bytes |
| Signed original SHA-256 | `5F7E83FA34090B0162C70EF8689452EAEE7F2225E83DF62703E9202EE3209549` |
| 32:9 SHA-256 | `1A3654C75A959D1E30881348CD68952ADEFCAE6DE258DEB1A96DD4B7E3169437` |
| Renderer float | File offset `0x7603CC`, VA `0xB613CC`, stock `39 8E E3 3F`, 32:9 `39 8E 63 40` |
| Backup | `BlackOps.exe.bak` |

The `r_aspectRatio` selector has four entries. Auto selects the 16:9 branch for ultrawide modes when the derived height for a width of 16 is below 10. Wide 16:9 selects that branch directly. Both reach the same load at file offset `0x2B5D95`. Standard and Wide 16:10 load separate values. Verify all references again before accepting another build. Never scan and replace all matches.

The file must match the full stock hash after normalizing a recognized preset in memory. The backup must match the stock hash as stored. The tool reads `players/config.cfg` for a supported `r_mode` if available. No config was present on the inspected installation, so the initial selection was 32:9.

[test-single.ps1](../tests/test-single.ps1) with `-BO1` runs the shared suite with an independent Black Ops profile. The 27 checks include all five exact outputs, backup preservation, restoration, an MP decoy and rejection of modified or incompatible files. A separate menu test on a copy applied 3440 x 1440, switched to 5120 x 1440 and restored the signed original byte for byte. The installed game was left untouched.

Next, test launch and the same campaign viewpoint at 16:9 and 5120 x 1440. Check Auto and Wide 16:9, aiming, HUD, menus and cutscenes. The aspect patch does not add missing resolutions. Record any display mode issues separately. Restore the backup if the game will not start.

## Reproduce the checks

Run from the project root in PowerShell 7. Supply a clean original or its verified backup. Omit `-UseRelease` to test a fresh build. The tests work on disposable copies.

```powershell
.\build.ps1 -Game BO1
$stock = 'C:\path\to\BlackOps.exe'
pwsh -NoProfile -File tests/test-single.ps1 -BO1 -OriginalFile $stock -UseRelease
pwsh -NoProfile -File tests/test-backup.ps1 -Game BO1 -OriginalFile $stock -UseRelease -Preview
```
