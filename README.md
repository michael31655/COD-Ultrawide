# COD Ultrawide

Portable aspect-ratio patchers for the original Call of Duty single-player games on Windows x64. Choose the patcher for your game below. Each of the seven patchers is a standalone Windows EXE from the [latest release](https://github.com/michael31655/COD-Ultrawide/releases/latest). No installer or compilation required.

**Backups are automatic.** The first time you click **Apply patch**, the tool saves and verifies the original EXE in the same folder before changing the game. The menu shows the exact backup name. To undo a patch, close the game and click **Restore original**.

**Campaign only.** Place the patcher beside the listed single-player EXE. Leave multiplayer and separate Zombies executables untouched.

| Game | Download or guide | Single-player EXE | Status |
| --- | --- | --- | --- |
| Call of Duty 4: Modern Warfare (2007), campaign | [COD4-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/COD4-Ultrawide-patcher.exe) | `iw3sp.exe` | Confirmed in game, file-tested on Steam build 2737681 |
| World at War (2008), campaign | [WaW-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/WaW-Ultrawide-patcher.exe) | `CoDWaW.exe` | **Experimental**, file-tested on Steam build 252004 |
| Modern Warfare 2 (2009), campaign | [MW2-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/MW2-Ultrawide-patcher.exe) | `iw4sp.exe` | Steam build 25374375, file-tested |
| Black Ops (2010), campaign | [BO1-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/BO1-Ultrawide-patcher.exe) | `BlackOps.exe` | **Experimental**, file-tested on Steam build 87954 |
| Modern Warfare 3 (2011), campaign | [MW3-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/MW3-Ultrawide-patcher.exe) | `iw5sp.exe` | Steam build 24615914, confirmed in game at 5120 x 1440 |
| Black Ops II (2012), campaign | [BO2-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/BO2-Ultrawide-patcher.exe) | `t6sp.exe` | **Experimental**, file-tested on Steam build 26246181 |
| Ghosts (2013), campaign | [Ghosts-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/Ghosts-Ultrawide-patcher.exe) | `iw6sp64_ship.exe` | Confirmed in game, file-tested on Steam build 24723416 |
| Advanced Warfare (2014), campaign | [Screenshot comparison](games/AW) | `s1_sp64_ship.exe` | **Experimental**, diagnostics only. No patcher yet. |
| Black Ops III (2015), campaign | [Screenshot comparison](games/BO3) | `BlackOps3.exe` (shared) | **Experimental**, diagnostics only. No patcher yet. |

**World at War (2008) is Experimental.** A player reported that the campaign would not launch after patching. If this happens, close the game and select **Restore original**. The cause is still unknown.

**MW3 HUD correction** is included in `MW3-Ultrawide-patcher.exe` and was confirmed in the campaign at 5120 x 1440. **Apply patch** sets both the aspect ratio and HUD scale. If you already have an aspect-only patch, keep your backup, select the active preset and click **Apply HUD fix**. If you see **Undo HUD fix**, the correction is already active. That button keeps the aspect ratio. **Restore original** removes both changes.

**What file-tested means**  
All five presets, backup and restoration have been checked on copies of the listed Steam executables. The latest COD4 build used simulated files for regression checks because the original was unavailable. These checks do not verify in-game visuals. Use **Restore original** if the game fails to launch or looks wrong. Remastered editions are unsupported.

**COD4 and World at War** check the full original hash for the tested file sizes. The updated tools also reject files with an altered length that still match the tested layout. Other builds must pass additional single-player checks. The scanner may select the wrong value on unverified builds. If an older tool patched a file the new scanner rejects, keep the matching backup. The menu may offer **Restore original** as the only action.

**Ghosts campaign**  
Place `Ghosts-Ultrawide-patcher.exe` beside `iw6sp64_ship.exe` in the Call of Duty Ghosts folder. Choose **32:9** for 5120 x 1440. The tool checks the full campaign file against Steam build 24723416. It leaves multiplayer and player settings alone. Try Auto or Wide 16:9 at your native resolution. Use **Restore original** if the game fails to launch or the image looks wrong.

## Installation

1. Close the game. In Steam, browse its local files.
2. Copy the matching patcher into the same folder as the single-player executable listed above.
3. Run the patcher and select your resolution. The default is 32:9 if detection is unavailable. Click **Apply patch**. Look for **Backup verified** and leave the `.bak` file beside the game EXE. For MW3, follow the HUD instructions above if the preset is already active. Other games show **Already applied**.
4. Launch the single-player campaign, select your native resolution and leave the aspect ratio on **Auto**. If necessary, try the in-game 16:9 option, which uses the modified value.

The patchers change aspect-ratio values in the game file. MW3 also adjusts HUD scaling. They do not set the resolution or adjust field of view separately. Multiplayer is outside their scope. All patchers are unsigned. Modifying a signed game file invalidates its signature until restored.

![MW2 Ultrawide showing an active 32:9 patch](games/MW2/MW2-Ultrawide.png)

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
| Call of Duty 4 (2007) | `iw3sp.exe` | `iw3sp.exe.bak` |
| World at War (2008) | `CoDWaW.exe` | `CoDWaW.exe.bak` |
| Modern Warfare 2 (2009) | `iw4sp.exe` | `iw4sp.exe.bak` |
| Black Ops (2010) | `BlackOps.exe` | `BlackOps.exe.bak` |
| Modern Warfare 3 (2011) | `iw5sp.exe` | `iw5sp.exe.bak` |
| Black Ops II (2012) | `t6sp.exe` | `t6sp.exe.bak` |
| Ghosts (2013) | `iw6sp64_ship.exe` | `iw6sp64_ship.exe.bak` |
| Advanced Warfare (2014) | `s1_sp64_ship.exe` | None. The comparison tool reads screenshots only. |
| Black Ops III (2015) | `BlackOps3.exe` (shared) | None. The comparison tool reads screenshots only. |

**Upgrading from an older patcher?** Leave your `.ultrawide.bak` or `.original-<build>.bak` beside the game. If the new `.exe.bak` is missing, the next change copies the verified older backup to the new name. The older file stays intact. If both exist, the patcher checks the new file and stops if it fails verification.

**If the patcher won't open**, close the game and enable file name extensions in Explorer. For the same game build, move the patched EXE aside, copy the verified backup in that folder and rename the copy to the game filename above. Keep the `.bak` file.

**If the backup is missing or fails verification**, the tool stops. Return a misplaced backup to the same folder under its original name. If you cannot recover it or Steam has updated the game, use Steam's **Verify integrity of game files**. Steam may replace other modifications. Never rename a patched EXE to stand in for the original.

No game files are included in this project.

## Build and test

Use PowerShell 7 on Windows x64 with the .NET Framework 4.x compiler. Run `.\build.ps1` for all seven tools or `.\build.ps1 -Game MW3` for one game. Builds go to `bin/<ID>/`. The standalone release copies live under `games/<ID>/`.

Substitute paths to your original EXEs or verified backups. Each suite runs in a separate process and works on temporary copies. Use `-UseRelease` to test the game-folder downloads. The Ghosts simulation always builds a separate test tool.

```powershell
$originals = @{
    COD4 = 'C:\path\to\iw3sp.exe'
    WaW = 'C:\path\to\CoDWaW.exe'
    MW2 = 'C:\path\to\iw4sp.exe'
    BO1 = 'C:\path\to\BlackOps.exe'
    MW3 = 'C:\path\to\iw5sp.exe'
    BO2 = 'C:\path\to\t6sp.exe'
    Ghosts = 'C:\path\to\iw6sp64_ship.exe'
}
.\test-all.ps1 -Originals $originals -Preview
.\test-all.ps1 -Originals $originals -Preview -UseRelease
```

`-Preview` saves menu images in `bin/<ID>/` without launching a game. Add `-AllowMissing` for partial checks. This skips missing originals and uses simulated files for any missing COD4 or World at War menu tests. See the [maintainer guide](HANDOFF.md) for the [per-game handoffs](docs), test details and release procedure.

The WSGF reports for [Ghosts](https://www.wsgf.org/dr/call-duty-ghosts), [Call of Duty 4](https://www.wsgf.org/dr/call-duty-4-modern-warfare) and [World at War](https://www.wsgf.org/dr/call-duty-world-war) describe the 16:9 value used by these tools.
