# COD Ultrawide

Portable aspect-ratio patchers for the original Call of Duty single-player games on Windows x64. Choose the patcher for your game below. All seven tools are available in the [latest public release](https://github.com/michael31655/COD-Ultrawide/releases/latest). No installer or compilation required.

**Backups are automatic.** The first time you click **Apply patch**, the tool saves and verifies the original EXE in the same folder before changing the game. The menu shows the exact backup name. To undo a patch, close the game and click **Restore original**.

**Campaign only.** Place the patcher beside the listed single-player EXE. Leave multiplayer and separate Zombies executables untouched.

| Game | Download | Single-player EXE | Status |
| --- | --- | --- | --- |
| Modern Warfare 2 (2009), campaign | [MW2-Ultrawide.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/MW2-Ultrawide.exe) | `iw4sp.exe` | Steam build 25374375, file-tested |
| Modern Warfare 3 (2011), campaign | [MW3-Ultrawide.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/MW3-Ultrawide.exe) | `iw5sp.exe` | Steam build 24615914, confirmed in game at 5120 x 1440 |
| Black Ops (2010), campaign | [BO1-Ultrawide-Experimental.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/BO1-Ultrawide-Experimental.exe) | `BlackOps.exe` | **Experimental**, file-tested on Steam build 87954 |
| Black Ops II (2012), campaign | [BO2-Ultrawide-Experimental.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/BO2-Ultrawide-Experimental.exe) | `t6sp.exe` | **Experimental**, file-tested on Steam build 26246181 |
| Ghosts (2013), campaign | [Ghosts-Ultrawide-Experimental.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/Ghosts-Ultrawide-Experimental.exe) | `iw6sp64_ship.exe` | **Experimental**, file-tested on Steam build 24723416 |
| Call of Duty 4: Modern Warfare (2007), campaign | [COD4-Ultrawide-Experimental.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/COD4-Ultrawide-Experimental.exe) | `iw3sp.exe` | **Experimental**, file-tested on Steam build 2737681 |
| World at War (2008), campaign | [WaW-Ultrawide-Experimental.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/WaW-Ultrawide-Experimental.exe) | `CoDWaW.exe` | **Experimental**, file-tested on Steam build 252004 |

**World at War (2008) is Experimental.** A player reported that the campaign would not launch after patching. If this happens, close the game and select **Restore original**. The cause is still unknown.

**MW3 HUD correction** is included in `MW3-Ultrawide.exe` and was confirmed in the campaign at 5120 x 1440. **Apply patch** sets both the aspect ratio and HUD scale. If you already have an aspect-only patch, keep your backup, select the active preset and click **Apply HUD fix**. If you see **Undo HUD fix**, the correction is already active. That button keeps the aspect ratio. **Restore original** removes both changes.

**What file-tested means**  
All five presets, backup and restoration were checked on copies of the listed Steam executables. These checks do not verify in-game visuals. Use **Restore original** if the game fails to launch or looks wrong. Remastered editions are unsupported.

**COD4 and World at War** check the full original hash for the tested file sizes. The updated tools also reject files with an altered length that still match the tested layout. Other builds must pass additional single-player checks. The experimental scanner can still select the wrong value on unverified builds. If an older tool patched a file the new scanner rejects, keep the matching backup. The menu may offer **Restore original** as the only action.

**Ghosts campaign**  
Place `Ghosts-Ultrawide-Experimental.exe` beside `iw6sp64_ship.exe` in the Call of Duty Ghosts folder. Choose **32:9** for 5120 x 1440. The tool checks the full campaign file against Steam build 24723416. It leaves multiplayer and player settings alone. Try Auto or Wide 16:9 at your native resolution. Use **Restore original** if the game fails to launch or the image looks wrong.

## Installation

1. Close the game. In Steam, browse its local files.
2. Copy the matching patcher into the same folder as the single-player executable listed above.
3. Run the patcher and select your resolution. The default is 32:9 if detection is unavailable. Click **Apply patch**. Look for **Backup verified** and leave the `.bak` file beside the game EXE. For MW3, follow the HUD instructions above if the preset is already active. Other games show **Already applied**.
4. Launch the single-player campaign, select your native resolution and leave the aspect ratio on **Auto**. If necessary, try the in-game 16:9 option, which uses the modified value.

The patchers change aspect-ratio values in the game file. MW3 also adjusts HUD scaling. They do not set the resolution or adjust field of view separately. Multiplayer is outside their scope. All patchers are unsigned. Modifying a signed game file invalidates its signature until restored.

![MW2 Ultrawide showing an active 32:9 patch](MW2-Ultrawide.png)

## Presets

All seven patchers share one menu, preview and set of five presets. The title, file names and help text depend on the game. The menu selects the active preset when you reopen it. For an unpatched game, MW2, MW3 and Black Ops can select a preset from your saved resolution. Otherwise the default is 32:9.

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

| Game | Single-player EXE | Automatic backup in the same folder |
| --- | --- | --- |
| Modern Warfare 2 | `iw4sp.exe` | `iw4sp.exe.original-25374375.bak` |
| Modern Warfare 3 | `iw5sp.exe` | `iw5sp.exe.original-24615914.bak` |
| Black Ops | `BlackOps.exe` | `BlackOps.exe.original-87954.bak` |
| Black Ops II | `t6sp.exe` | `t6sp.exe.original-26246181.bak` |
| Ghosts | `iw6sp64_ship.exe` | `iw6sp64_ship.exe.original-24723416.bak` |
| Call of Duty 4 | `iw3sp.exe` | `iw3sp.exe.ultrawide.bak` |
| World at War | `CoDWaW.exe` | `CoDWaW.exe.ultrawide.bak` |

**If the patcher won't open**, close the game and enable file name extensions in Explorer. For the same game build, move the patched EXE aside, copy the verified backup in that folder and rename the copy to the game filename above. Keep the `.bak` file.

**If the backup is missing or fails verification**, the tool stops. Return a misplaced backup to the same folder under its original name. If you cannot recover it or Steam has updated the game, use Steam's **Verify integrity of game files**. Steam may replace other modifications. Never rename a patched EXE to stand in for the original.

No game files are included in this project.

## Build and test

Use PowerShell 7 on 64-bit Windows with the .NET Framework 4.x compiler. Run each test in a fresh process. The scanner tests and `test-ghosts.ps1` use synthetic data. Use `test-steam.ps1 -Game Ghosts` with your campaign EXE for the real file checks. Tests with `-OriginalFile` read your own original EXE or backup and write only to temporary copies.

```powershell
.\build.ps1
pwsh -NoProfile -File .\test-cod4.ps1
pwsh -NoProfile -File .\test-waw.ps1
pwsh -NoProfile -File .\test-ghosts.ps1
pwsh -NoProfile -File .\test-steam.ps1 -Game Ghosts -OriginalFile 'C:\path\to\iw6sp64_ship.exe'
pwsh -NoProfile -File .\test-steam.ps1 -Game WaW -OriginalFile 'C:\path\to\CoDWaW.exe'
pwsh -NoProfile -File .\test-steam.ps1 -Game COD4 -OriginalFile 'C:\path\to\iw3sp.exe'
pwsh -NoProfile -File .\test-steam.ps1 -Game BO2 -OriginalFile 'C:\path\to\t6sp.exe'
pwsh -NoProfile -File .\test.ps1 -OriginalFile 'C:\path\to\iw4sp.exe.original-25374375.bak'
pwsh -NoProfile -File .\test-bo1.ps1 -OriginalFile 'C:\path\to\BlackOps.exe'
pwsh -NoProfile -File .\test-mw3.ps1 -OriginalFile 'C:\path\to\iw5sp.exe'
pwsh -NoProfile -File .\test-backup.ps1 -Game MW2 -OriginalFile 'C:\path\to\iw4sp.exe.original-25374375.bak'
```

To run all 17 suites, substitute your original file paths below. The runner starts a fresh process for each suite. Add `-UseRelease` to check the EXEs in the project root. The Ghosts simulation always builds a separate test tool.

```powershell
$originals = @{
    MW2 = 'C:\path\to\iw4sp.exe'
    MW3 = 'C:\path\to\iw5sp.exe'
    BO1 = 'C:\path\to\BlackOps.exe'
    BO2 = 'C:\path\to\t6sp.exe'
    Ghosts = 'C:\path\to\iw6sp64_ship.exe'
    COD4 = 'C:\path\to\iw3sp.exe'
    WaW = 'C:\path\to\CoDWaW.exe'
}
.\test-all.ps1 -Originals $originals -Preview
.\test-all.ps1 -Originals $originals -Preview -UseRelease
```

`-Preview` saves menu images under `bin` without launching any games. The build writes every standalone tool to `bin`. See [HANDOFF.md](HANDOFF.md) for implementation details, release steps and testing limits.

The WSGF reports for [Ghosts](https://www.wsgf.org/dr/call-duty-ghosts), [Call of Duty 4](https://www.wsgf.org/dr/call-duty-4-modern-warfare) and [World at War](https://www.wsgf.org/dr/call-duty-world-war) describe the 16:9 value used by these experimental tools.
