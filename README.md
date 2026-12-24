# COD Ultrawide

Portable aspect-ratio patchers for the original Call of Duty single-player games on Windows x64. Download the EXE for your game below or browse [all six downloads](https://github.com/michael31655/COD-Ultrawide/releases/latest). No installer or compilation required.

**Backups are automatic.** The first time you click **Apply patch**, the tool saves and verifies the original EXE in the same folder before changing the game. The menu shows the exact backup name. To undo a patch, close the game and click **Restore original**.

| Game | Download | Place beside | Status |
| --- | --- | --- | --- |
| Modern Warfare 2 (2009) | [MW2-Ultrawide.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/MW2-Ultrawide.exe) | `iw4sp.exe` | Steam build 25374375, file-tested |
| Modern Warfare 3 (2011) | [MW3-Ultrawide.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/MW3-Ultrawide.exe) | `iw5sp.exe` | Steam build 24615914, file-tested |
| Black Ops (2010) | [BO1-Ultrawide-Experimental.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/BO1-Ultrawide-Experimental.exe) | `BlackOps.exe` | **Experimental**, file-tested on Steam build 87954 |
| Black Ops II (2012), campaign | [BO2-Ultrawide-Experimental.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/BO2-Ultrawide-Experimental.exe) | `t6sp.exe` | **Experimental**, file-tested on Steam build 26246181 |
| Call of Duty 4: Modern Warfare (2007) | [COD4-Ultrawide-Experimental.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/COD4-Ultrawide-Experimental.exe) | `iw3sp.exe` | **Experimental**, file-tested on Steam build 2737681 |
| World at War (2008) | [WaW-Ultrawide-Experimental.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/WaW-Ultrawide-Experimental.exe) | `CoDWaW.exe` | **Experimental**, file-tested on Steam build 252004 |

**What file-tested means**  
All five presets, backup and restoration were checked on copies of the listed Steam executables. Launch and in-game visuals remain unverified. Use **Restore original** if the game fails to launch or looks wrong. Test the campaign only. The tools do not target remasters, multiplayer or separate Zombies executables.

The updated COD4 and World at War builds check the full original hash for files of the tested size. Different sizes still use the experimental scanner and may select the wrong value. If you downloaded either tool when its menu said it had only been tested on simulated files, download the updated EXE above. Keep your existing backup.

## Installation

1. Close the game. In Steam, browse its local files.
2. Copy the matching patcher into the same folder as the single-player executable listed above.
3. Run the patcher and select your resolution. The default is 32:9 if detection is unavailable. Click **Apply patch**. Look for **Backup verified** and leave the `.bak` file beside the game EXE. **Already applied** means the selected preset is active.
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

Close the game and reopen the patcher. Choose another preset and click **Apply patch**, or click **Restore original** to put the original EXE back. Switching presets, restoring and reapplying all reuse the same backup. The patcher never overwrites it.

| Game | Game file | Automatic backup in the same folder |
| --- | --- | --- |
| Modern Warfare 2 | `iw4sp.exe` | `iw4sp.exe.original-25374375.bak` |
| Modern Warfare 3 | `iw5sp.exe` | `iw5sp.exe.original-24615914.bak` |
| Black Ops | `BlackOps.exe` | `BlackOps.exe.original-87954.bak` |
| Black Ops II | `t6sp.exe` | `t6sp.exe.original-26246181.bak` |
| Call of Duty 4 | `iw3sp.exe` | `iw3sp.exe.ultrawide.bak` |
| World at War | `CoDWaW.exe` | `CoDWaW.exe.ultrawide.bak` |

**If the patcher won't open**, close the game and enable file name extensions in Explorer. For the same game build, move the patched EXE aside, copy the verified backup in that folder and rename the copy to the game filename above. Keep the `.bak` file.

**If the backup is missing or fails verification**, the tool stops. Return a misplaced backup to the same folder under its original name. If you cannot recover it or Steam has updated the game, use Steam's **Verify integrity of game files**. Steam may replace other modifications. Never rename a patched EXE to stand in for the original.

No game files are included in this project.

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
pwsh -NoProfile -File .\test-backup.ps1 -Game MW2 -OriginalFile 'C:\path\to\iw4sp.exe.original-25374375.bak'
```

Run `test-backup.ps1` once for each game using its original file and the matching `-Game` value (`MW2`, `MW3`, `BO1`, `BO2`, `COD4` or `WaW`). The build writes every standalone tool to `bin`. See [HANDOFF.md](HANDOFF.md) for implementation details, release steps and testing limits.

The WSGF reports for [Call of Duty 4](https://www.wsgf.org/dr/call-duty-4-modern-warfare) and [World at War](https://www.wsgf.org/dr/call-duty-world-war) informed the experimental searches for the 16:9 value.
