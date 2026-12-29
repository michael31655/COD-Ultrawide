# Ghosts (2013) campaign handoff

**Confirmed working in game. The player did not specify the resolution or preset. The EXE in their game folder matches the 32:9 hash below.**

**Still open:** a full playthrough, which the player plans to do at some point. They do not recall any HUD issues and will check again then. The logged run with the current patch was about 7 minutes and closed normally. The EXE patch stays the method for this game. See [EXE patch or DLL](../HANDOFF.md#exe-patch-or-dll).

[Game profile](../games/Ghosts/Ghosts-Ultrawide.cs) / [Shared behavior and release steps](../HANDOFF.md)

Place `Ghosts-Ultrawide-patcher.exe` beside `iw6sp64_ship.exe`. The game must be closed before changes. The automatic backup is `iw6sp64_ship.exe.bak`. Keep the older `iw6sp64_ship.exe.original-24723416.bak` if present. When the new backup is absent, the next change copies the verified original to the new name and preserves the old file.

The [shared one-offset implementation](../shared/SingleOffset.cs) defaults to 32:9. Keep multiplayer and player profiles untouched.

| Property | Value |
| --- | --- |
| Campaign | Steam app 209160, build 24723416, x64 |
| File size | 13,016,568 bytes |
| Original SHA-256 | `E9F62F2B780D2DCE8180F4B5FD9F0022E10C9F2596CC8066128C21169B74F110` |
| 32:9 SHA-256 | `FCA02545D2A117ECF61C7AFA475363299805A01DD0BB2F162F40E354A07E308B` |
| Candidate aspect ratio | File offset `0x6C27C0` in `.rdata`, VA `0x1406C43C0` |
| Stock to 32:9 | `39 8E E3 3F` to `39 8E 63 40` |

The signed campaign file contains one exact 16:9 single matching the [WSGF Ghosts report](https://www.wsgf.org/dr/call-duty-ghosts). That report describes a 21:9 fix. Never search and replace all matches in a newer build. Verify the layout, original hash and exact outputs independently before supporting it.

The 26 real-file checks exercise direct 32:9, all five presets, backup, rejection of unknown changes, missing and corrupt files, stale state, decoys and exact restore. The 19 menu checks also cover blocked backup paths and preservation across switch, restore and reapply. The installed file was only read.

[test-ghosts.ps1](../games/Ghosts/test-ghosts.ps1) defines `GHOSTS_TEST` as well as `GHOSTS` for 18 synthetic checks using an 8 KiB non-executable sample. Its offset and hash are unrelated to Steam. Never distribute the synthetic tool.

For future builds, compare Auto and Wide 16:9 at the same checkpoint and record the preset, resolution and HUD behavior.

## Reproduce the checks

Run from the project root in PowerShell 7. Supply a clean original or its verified backup. Omit `-UseRelease` to test a fresh build. The tests work on disposable copies.

```powershell
.\build.ps1 -Game Ghosts
$stock = 'C:\path\to\iw6sp64_ship.exe'
pwsh -NoProfile -File tests/test-steam.ps1 -Game Ghosts -OriginalFile $stock -UseRelease
pwsh -NoProfile -File tests/test-backup.ps1 -Game Ghosts -OriginalFile $stock -UseRelease -Preview
# Synthetic input only
pwsh -NoProfile -File games/Ghosts/test-ghosts.ps1
```

## Notes on the code

- **`EXTRA`, the space helmet:** the 8 bytes at `+8` of the model record are bone counts 1 and 1, two surfaces and the scale 1.0. The pointer at `+88` leads to the root bone: four floats of rotation, three of place, one of weight. The mod writes the second place number, at `+20`, as a negative value.
