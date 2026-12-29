# Call of Duty 4 Modern Warfare (2007) campaign handoff

**Released in 0.5.1, confirmed by the player on December 26, 2026:** movies in 16:9 with black sides, through a new `ddraw.dll`. See [movie builds](CUTSCENES.md#movie-builds-of-december-26-2026-afternoon).

**Confirmed working in game. The player did not specify the resolution or exact build.**

**Still open:** a full playthrough, which the player plans to do at some point. They do not recall any HUD issues and will check again then. The game was reinstalled on December 26, 2026, with the original `iw3sp.exe`. The current patcher is in its folder and had not been applied when this was written. The logged run with the current patch was about 2 minutes and closed normally. The EXE patch stays the method for this game. See [EXE patch or DLL](../HANDOFF.md#exe-patch-or-dll).

[Game profile](../games/COD4/COD4-Ultrawide.cs) / [Shared behavior and release steps](../HANDOFF.md)

Place `COD4-Ultrawide-patcher.exe` beside `iw3sp.exe`. The game must be closed before changes. The automatic backup is `iw3sp.exe.bak`. Keep the older `iw3sp.exe.ultrawide.bak` if present. When the new backup is absent, the next change copies the verified original to the new name and preserves the old file.

## Steam reference

| Property | Value |
| --- | --- |
| Steam app / build | 7940 / 2737681 |
| File size | 3,035,136 bytes |
| File offset in `.rdata` | `0x2C7E14` |
| Stock to 32:9 | `39 8E E3 3F` to `39 8E 63 40` |
| Original SHA-256 | `7AEC4E2E3FA9ED188809D09FC08149C9024F6208E2F296149FFD0FC90757A2ED` |
| 32:9 SHA-256 | `5A640E6FA29CAE513941937ABA3BFEA00DD5E872C20335FAF112AD69D6232F2D` |

[Scanner.cs](../shared/Scanner.cs) checks the hash of the original or saved backup for either game's tested size, then requires the scanner to agree on the offset. It requires a 32-bit x86 PE, game and aspect-setting markers and one aligned 16:9 float in initialized non-executable data with 4:3 and 16:10 within 512 bytes. COD4 additionally rejects dense ratio tables. For other sizes require the single-player executable name marker. Reject a match at the Steam offset or with the last raw section ending at the Steam file size, since a length change could otherwise skip hash validation. The regression suites cover appended data, missing single-player markers and older patches. For an ambiguous older patch with a matching backup, allow restoration only. Disable further patching after restoration. Other scanner matches show an unverified-version warning. A scanner match alone cannot authenticate a build.

Keep the synthetic checks for ambiguous files, appended bytes and modified files. The original Steam file passed earlier tests. The latest release checks used simulated files for this game because the Steam original was unavailable. Rerun the two real-file commands below when the original is available.

## Reproduce the checks

Run from the project root in PowerShell 7. Supply a clean original or its verified backup. Omit `-UseRelease` to test a fresh build. The tests work on disposable copies.

```powershell
.\build.ps1 -Game COD4
$stock = 'C:\path\to\iw3sp.exe'
pwsh -NoProfile -File tests/test-steam.ps1 -Game COD4 -OriginalFile $stock -UseRelease
pwsh -NoProfile -File tests/test-backup.ps1 -Game COD4 -OriginalFile $stock -UseRelease -Preview
# Synthetic input only
pwsh -NoProfile -File tests/test-scanner.ps1 -COD4 -Menu -UseRelease
```

## Notes on the code

- **`first` and `last` in `movies/ddraw.c`** are encrypted code bytes as stored in the EXE, at `0x401000` and `0x65C000`. Both must have changed before anything is written, because Steam's startup makes its own checks first.
- **`RATIO`** is only read here. The patcher sets it in the EXE, unlike in World at War, where the mod file does it.
- **`CodUltrawide` in `ddraw.c`** holds no ratio. The patcher only uses it to recognize its own file.
- **`movies/forward.h`:** each stub jumps to Windows with the caller's stack untouched, so no argument lists are needed. The numbers in `STUB` must follow the order of `names`.
- **`IsRatioTable` in `COD4-Ultrawide.cs`:** a table of closely spaced ratios can hold 4:3, 16:10 and 16:9 without controlling the picture. Such a table is refused even when it is the only match.
