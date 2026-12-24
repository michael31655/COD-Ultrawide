# World at War (2008) campaign handoff

**Experimental. The player reported a campaign launch failure after patching. The cause remains unknown. Close the game and use **Restore original** if affected.**

[Game profile](../games/WaW/WaW-Ultrawide.cs) / [Shared behavior and release steps](../HANDOFF.md)

Place `WaW-Ultrawide-patcher.exe` beside `CoDWaW.exe`. The game must be closed before changes. The automatic backup is `CoDWaW.exe.bak`. Keep the older `CoDWaW.exe.ultrawide.bak` if present. When the new backup is absent, the next change copies the verified original to the new name and preserves the old file.

## Steam reference

| Property | Value |
| --- | --- |
| Steam app / build | 10090 / 252004 |
| File size | 5,902,336 bytes |
| File offset in `.rdata` | `0x4AFAC0` |
| Stock to 32:9 | `39 8E E3 3F` to `39 8E 63 40` |
| Original SHA-256 | `732900D158982C33E3121F0B86D22230BE79839BBCBFE3BDFC1238F408A7D64D` |
| 32:9 SHA-256 | `BFA44D0497DC5BAD57C86693B07B93A0CCAC15BD085F0DC3CC136DC6E2548B91` |

[Scanner.cs](../shared/Scanner.cs) checks the hash of the original or saved backup for either game's tested size, then require the scanner to agree on the offset. It requires a 32-bit x86 PE, game and aspect-setting markers and one aligned 16:9 float in initialized non-executable data with 4:3 and 16:10 within 512 bytes. COD4 additionally rejects dense ratio tables. For other sizes require the single-player executable name marker. Reject a match at the Steam offset or with the last raw section ending at the Steam file size, since a length change could otherwise skip hash validation. The regression suites cover appended data, missing single-player markers and older patches. For an ambiguous older patch with a matching backup, allow restoration only. Disable further patching after restoration. Other scanner matches show an unverified-version warning. A scanner match alone cannot authenticate a build.

Keep the synthetic checks for ambiguous files, appended bytes and modified files. The Steam file passed byte-level checks. Keep the launch issue open. When investigation resumes, compare stock launch with a patched copy and a restored copy before changing the scanner. Verify a 16:9 and 32:9 campaign view, HUD and aiming before promotion.

## Reproduce the checks

Run from the project root in PowerShell 7. Supply a clean original or its verified backup. Omit `-UseRelease` to test a fresh build. The tests work on disposable copies.

```powershell
.\build.ps1 -Game WaW
$stock = 'C:\path\to\CoDWaW.exe'
pwsh -NoProfile -File tests/test-steam.ps1 -Game WaW -OriginalFile $stock -UseRelease
pwsh -NoProfile -File tests/test-backup.ps1 -Game WaW -OriginalFile $stock -UseRelease -Preview
# Synthetic input only
pwsh -NoProfile -File tests/test-scanner.ps1 -Menu -UseRelease
```
