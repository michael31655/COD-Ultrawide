# World at War (2008) campaign handoff

**Released in 0.5.1, confirmed by the player on December 26, 2026:** movies in 16:9 with black sides, inside `faultrep.dll`. See [movie builds](CUTSCENES.md#movie-builds-of-december-26-2026-afternoon).

**Confirmed working in game on Steam build 252004. The Steam version will not start with an edited EXE, so the tool installs a small mod file, `faultrep.dll`, instead.**

[Game profile](../games/WaW/WaW-Ultrawide.cs) / [Shared behavior and release steps](../HANDOFF.md)

Place `WaW-Ultrawide-patcher.exe` beside `CoDWaW.exe`. For the known Steam build:

- **Install mod** writes `faultrep.dll` beside the game with the chosen ratio. The EXE is not changed, so no backup is made. **Change ratio** appears when another preset is selected. Start the campaign from Steam as usual.
- **Remove mod** deletes that file. Nothing else needs restoring.
- If an older patch edited the EXE, the left button reads **Restore original**, and either button first restores the EXE from `CoDWaW.exe.bak` or `CoDWaW.exe.ultrawide.bak`.
- ReShade can be installed as `d3d9.dll` as usual. The player has used both together and reported on December 25, 2026 that they work. The patcher never touches that file. A `faultrep.dll` from another mod is never replaced or removed.

## Current state

| Item | State |
| --- | --- |
| Current build | `games/WaW/WaW-Ultrawide-patcher.exe`, SHA-256 `9ADABF02E1DBE620DC636E4198AEE5AA2ABCE03F60EDEE5EF92E1853EF2E780B` |
| Checks passed on that build | On Linux only. 33 real-file (`test-steam.ps1`), 31 synthetic (`test-scanner.ps1`), 10 menu checks with a temporary driver. |
| Still to run | The test suites on Windows. The source compiles there with `build.ps1`. |
| In-game result | The player confirmed the patch in game on December 24, 2026. The logged run was about 1 minute and closed normally. They do not recall any HUD issues and will check again during a full playthrough at some point. They have also used it with ReShade, and both work. No separate notes on aiming. The patcher window still says Experimental until the next rebuild. |
| Released | Yes. The download is this build. |
| Player's PC | The game was reinstalled on December 26, 2026, with the original EXE. The current patcher is in its folder. The mod had not been installed when this was written: click **Install mod**. |

## Launch failure

**Confirmed on December 24, 2026.** With the 32:9 EXE edit applied, Steam shows `Application load error 3:0000065432` and the game does not start. With the original EXE it starts.

- PCGamingWiki's [Steam DRM notes](https://www.pcgamingwiki.com/wiki/User:Cyanic/Steam_DRM) list error 3 as a tampered Steam file or game executable. [Another project](https://github.com/arastella625/DAORework/pull/14) got the same code after editing a wrapped EXE, and removing its edit fixed it.
- `CoDWaW.exe` starts in Steam's `.bind` wrapper and its code is encrypted on disk.
- The wrapper alone does not block edits. `iw5sp.exe` (MW3) also starts in `.bind`, but its code is not encrypted and it runs with our edit.
- `t6sp.exe` (Black Ops II) has the same layout as WaW: `.bind` with encrypted code. An edited EXE would probably fail in the same way, but that was never tried. Its [released mod](BO2.md) uses this game's method and works.
- `iw6sp64_ship.exe` (Ghosts) and `BlackOps.exe` have no `.bind` section.

Do not strip the wrapper or defeat its check.

## Methods already tried

| Method | Result |
| --- | --- |
| Edit the ratio in `CoDWaW.exe` | Refused by Steam with the error above |
| Start the game from the patcher with a **Play** button and write to its memory | Rejected by the player. Never confirmed in game. Archived locally in `bin/archive/LivePatch.cs`. |
| Mod file named `d3d9.dll` | Replaced because ReShade needs that name. Archived locally in `bin/archive/d3d9-ratio`. |
| Mod file named `faultrep.dll` | Current method |

The game has no setting for ratios wider than 16:9.

## How the ratio file works

The player approved a DLL on the condition that it does not conflict with ReShade, which uses `d3d9.dll` for this game. `faultrep.dll` was chosen because `CoDWaW.exe` already imports it, uses only `ReportFault` from it, and ReShade does not use that name.

Source is in [games/WaW/ratio](../games/WaW/ratio). [RatioFile.cs](../shared/RatioFile.cs) embeds the compiled DLL, stores the preset after its `COD-ULTRAWIDE-WAW` tag and handles install, detection and removal.

1. The game loads `faultrep.dll` from its own folder. `ReportFault` is forwarded to the Windows copy.
2. The DLL checks the PE timestamp `0x4AEA1F46` and image size `0x4B11000`. Any other EXE, including `CoDWaWmp.exe`, is left alone.
3. A thread waits until the first and last code bytes differ from the ones stored in the EXE. That means Steam's startup has finished its own checks and unpacked the game code. It gives up after two minutes.
4. It then requires the exact stock 16:9 bytes at `0x8AFAC0` and writes the preset there.

If the game starts but stays stretched, the write probably lands after the renderer reads the ratio. If it does not start, remove `faultrep.dll` and record the exact error.

`build.ps1` embeds the committed `games/WaW/ratio/faultrep.dll`. After changing `faultrep.c` or `shared/movies.h`, rebuild it with `games/WaW/ratio/build.ps1`. The older command was:

```
i686-w64-mingw32-gcc -Os -s -shared -nostdlib -ffreestanding -fno-strict-aliasing faultrep.c faultrep.def -o faultrep.dll -Wl,-e,_DllEntry@12,--kill-at,--enable-stdcall-fixup,--dynamicbase,--nxcompat,--major-subsystem-version,5,--major-os-version,5 -lkernel32
```

Files of other sizes still use the scanner and EXE edit below. A file of another size with a `.bind` section is refused.

## Steam reference

| Property | Value |
| --- | --- |
| Steam app / build | 10090 / 252004 |
| File size | 5,902,336 bytes |
| File offset in `.rdata` | `0x4AFAC0` |
| Stock to 32:9 (memory, or older EXE edit) | `39 8E E3 3F` to `39 8E 63 40` |
| Original SHA-256 | `732900D158982C33E3121F0B86D22230BE79839BBCBFE3BDFC1238F408A7D64D` |
| SHA-256 with the older 32:9 EXE edit | `BFA44D0497DC5BAD57C86693B07B93A0CCAC15BD085F0DC3CC136DC6E2548B91` |

[Scanner.cs](../shared/Scanner.cs) checks the hash of the original or saved backup for either game's tested size, then requires the scanner to agree on the offset. It requires a 32-bit x86 PE, game and aspect-setting markers and one aligned 16:9 float in initialized non-executable data with 4:3 and 16:10 within 512 bytes. COD4 additionally rejects dense ratio tables. For other sizes require the single-player executable name marker. Reject a match at the Steam offset or with the last raw section ending at the Steam file size, since a length change could otherwise skip hash validation. The regression suites cover appended data, missing single-player markers and older patches. For an ambiguous older patch with a matching backup, allow restoration only. Disable further patching after restoration. Other scanner matches show an unverified-version warning. A scanner match alone cannot authenticate a build.

Keep the synthetic checks for ambiguous files, appended bytes and modified files.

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
