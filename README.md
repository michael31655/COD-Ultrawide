# COD Ultrawide

Portable aspect-ratio patchers for the original Call of Duty single-player games on Windows x64. Download the EXE for your game below or browse [all six downloads](https://github.com/michael31655/COD-Ultrawide/releases/latest). No installer or compilation required.

| Game | Download | Place beside | Status |
| --- | --- | --- | --- |
| Modern Warfare 2 (2009) | [MW2-Ultrawide.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/MW2-Ultrawide.exe) | `iw4sp.exe` | Steam build 25374375, file-tested |
| Modern Warfare 3 (2011) | [MW3-Ultrawide.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/MW3-Ultrawide.exe) | `iw5sp.exe` | Steam build 24615914, file-tested |
| Black Ops (2010) | [BO1-Ultrawide-Experimental.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/BO1-Ultrawide-Experimental.exe) | `BlackOps.exe` | **Experimental**, file-tested on Steam build 87954 |
| Black Ops II (2012), campaign | [BO2-Ultrawide-Experimental.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/BO2-Ultrawide-Experimental.exe) | `t6sp.exe` | **Experimental**, file-tested on Steam build 26246181 |
| Call of Duty 4: Modern Warfare (2007) | [COD4-Ultrawide-Experimental.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/COD4-Ultrawide-Experimental.exe) | `iw3sp.exe` | **Experimental**, file-tested on Steam build 2737681 |
| World at War (2008) | [WaW-Ultrawide-Experimental.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/WaW-Ultrawide-Experimental.exe) | `CoDWaW.exe` | **Experimental**, file-tested on Steam build 252004 |

**What file-tested means**  
All five presets, backup and restoration were checked on copies of the listed Steam executables. Launch and in-game visuals remain unverified. Keep a separate original and restore it if the game fails to launch or looks wrong. Test the campaign only. The tools do not target remasters, multiplayer or separate Zombies executables.

The updated COD4 and World at War builds check the full original hash for files of the tested size. Different sizes still use the experimental scanner and may select the wrong value. If you downloaded either tool when its menu said it had only been tested on simulated files, download the updated EXE above. Keep your existing backup.

## Installation

1. Close the game. In Steam, browse its local files.
2. Copy the matching patcher into the same folder as the single-player executable listed above.
3. Run the patcher and select your resolution. The default is 32:9 if detection is unavailable. Click **Apply patch**. If you see **Already applied**, the preset is active.
4. Launch the game, select your native resolution and leave the aspect ratio on **Auto**. If necessary, try the in-game 16:9 option, which uses the modified value.

These tools change the aspect-ratio floating-point value(s) in the game file. They do not set the resolution or adjust field of view separately. Multiplayer is outside their scope. All patchers are unsigned. Modifying a signed game file invalidates its signature until restored.

![MW2 Ultrawide showing an active 32:9 patch](MW2-Ultrawide.png)

## Presets

| Display family | Resolutions |
| --- | --- |
| 21:9 | 2560 x 1080, 5120 x 2160 |
| 21:9 | 3440 x 1440 |
| 24:10 | 3840 x 1600 |
| 32:10 | 3840 x 1200, 5120 x 1600 |
| 32:9 | 3840 x 1080, 5120 x 1440, 7680 x 2160 |

The two 21:9 entries have different pixel proportions. Use the listed resolution for the correct ratio.

## Switch or undo

Close the game and rerun the same tool. Choose another preset and click **Apply patch**, or click **Restore original**. Keep the automatic backup in the game folder.

- MW2 uses `iw4sp.exe.original-25374375.bak` and checks the entire original against a known hash.
- MW3 uses `iw5sp.exe.original-24615914.bak` and checks the entire original against a known hash.
- Black Ops uses `BlackOps.exe.original-87954.bak` and checks the entire original against a known hash.
- Black Ops II uses `t6sp.exe.original-26246181.bak` and checks the original hash. It leaves player profiles untouched.
- COD4 uses `iw3sp.exe.ultrawide.bak` and World at War uses `CoDWaW.exe.ultrawide.bak`. Both check that the current file matches the backup outside the ratio. Keep the backup beside the game even after switching presets.

If a check fails, keep your backup and verify the game version. Steam's **Verify integrity of game files** can recover the game, but may update it or replace other modifications. No game files are included in this project.

## Build and test

Use PowerShell 7 on 64-bit Windows with the .NET Framework 4.x compiler. Run each test in a fresh process. The scanner tests use synthetic data. Tests with `-OriginalFile` read your own original EXE or backup and write only to temporary copies.

```powershell
.\build.ps1
pwsh -NoProfile -File .\test-cod4.ps1
pwsh -NoProfile -File .\test-waw.ps1
pwsh -NoProfile -File .\test-steam.ps1 -Game WaW -OriginalFile 'C:\path\to\CoDWaW.exe'
pwsh -NoProfile -File .\test-steam.ps1 -Game COD4 -OriginalFile 'C:\path\to\iw3sp.exe'
pwsh -NoProfile -File .\test-steam.ps1 -Game BO2 -OriginalFile 'C:\path\to\t6sp.exe'
pwsh -NoProfile -File .\test.ps1 -OriginalFile 'C:\path\to\iw4sp.exe.original-25374375.bak'
pwsh -NoProfile -File .\test-bo1.ps1 -OriginalFile 'C:\path\to\BlackOps.exe'
pwsh -NoProfile -File .\test-mw3.ps1 -OriginalFile 'C:\path\to\iw5sp.exe'
```

The build writes every standalone tool to `bin`. See [HANDOFF.md](HANDOFF.md) for implementation details, release steps and testing limits.

The WSGF reports for [Call of Duty 4](https://www.wsgf.org/dr/call-duty-4-modern-warfare) and [World at War](https://www.wsgf.org/dr/call-duty-world-war) informed the experimental searches for the 16:9 value.
