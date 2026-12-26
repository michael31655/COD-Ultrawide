# Black Ops II (2012) campaign handoff

**Test build 4 fixes the cutscenes, confirmed by the player on December 25, 2026. It is the download now.** During the campaign the player found cut-off movies, a broken mission title at the bottom left and a shaking crosshair on the river barge. Build 3 fixed the title. Build 4 corrects the movie fix. See the [test notes](../experiments/BO2-DLL-test/README.md).

**The DLL build is confirmed in a short in-game test at 5120 x 1440.** On December 25, 2026 the player reported that it works in game, that loading a save works, and that the game reloaded the checkpoint after a death without a crash. The player also said the HUD and menus look good. The full campaign has not been played.

The DLL build leaves `t6sp.exe` original and is the download, `BO2-Ultrawide-patcher.exe`. See [experiments/BO2-DLL-test](../experiments/BO2-DLL-test/README.md). The first log showed test build 2, the ratio set 0.2 seconds after the start and a 5120 x 1440 picture. The rest of this page describes the retired EXE patcher, which had the same file name (SHA-256 `CAEEA585...`). It was never tested in game and left the release page on December 25, 2026. Steam is likely to refuse its edited EXE, because `t6sp.exe` has the same protected layout as [World at War](WaW.md#launch-failure).

[Game profile](../games/BO2/BO2-Ultrawide.cs) / [Shared behavior and release steps](../HANDOFF.md)

Retired patcher: place it beside `t6sp.exe`. The game must be closed before changes. The automatic backup is `t6sp.exe.bak`. Keep the older `t6sp.exe.original-26246181.bak` if present. When the new backup is absent, the next change copies the verified original to the new name and preserves the old file.

## Steam reference

| Property | Value |
| --- | --- |
| Steam app / build | 202970 / 26246181 |
| File size | 11,127,288 bytes |
| File offset in `.rdata` | `0x724C60` |
| Stock to 32:9 | `39 8E E3 3F` to `39 8E 63 40` |
| Original SHA-256 | `6ECB35C2EBA856A63F70F2DB110A42F0BCCAF3B87A7A5FFF6AC39628321B9858` |
| 32:9 SHA-256 | `5FF916B773EA91255ADD2D21B0F9BCB2A69A8219DD7D6C2B8B331FD96818D291` |

[SingleOffset.cs](../shared/SingleOffset.cs) uses the signed campaign file. The constants immediately following 16:9 are 16:10 and 4:3. The menu defaults to 32:9. Leave binary profiles, `t6mp.exe` and `t6zm.exe` alone. Reject any unknown file after normalizing the selected ratio.

Test the DLL build first. If the EXE patcher is ever tested, check the campaign at 16:9 and 32:9 with Auto and Wide 16:9. Compare aiming, field of view, HUD, menus and movies, then confirm launch after restoration.

## Reproduce the checks

Run from the project root in PowerShell 7. Supply a clean original or its verified backup. These check a fresh build of the retired patcher. Do not add `-UseRelease`, because the released file is now the DLL build. The tests work on disposable copies.

```powershell
.\build.ps1 -Game BO2
$stock = 'C:\path\to\t6sp.exe'
pwsh -NoProfile -File tests/test-steam.ps1 -Game BO2 -OriginalFile $stock
pwsh -NoProfile -File tests/test-backup.ps1 -Game BO2 -OriginalFile $stock -Preview
```
