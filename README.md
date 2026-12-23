# COD Ultrawide

Portable aspect-ratio patchers for Call of Duty single-player games on Windows x64. **Download just the EXE for your game** from the [latest release](https://github.com/michael31655/COD-Ultrawide/releases/latest). No installer or compilation required.

| Game | Download | Place beside | Status |
| --- | --- | --- | --- |
| Modern Warfare 2 (2009) | [MW2-Ultrawide.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/MW2-Ultrawide.exe) | `iw4sp.exe` | Steam build 25374375, file-tested |
| Modern Warfare 3 (2011) | [MW3-Ultrawide.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/MW3-Ultrawide.exe) | `iw5sp.exe` | Steam build 24615914, file-tested |
| Call of Duty 4: Modern Warfare (2007) | [COD4-Ultrawide-Experimental.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/COD4-Ultrawide-Experimental.exe) | `iw3sp.exe` | **Experimental**, simulated files only |
| World at War (2008) | [WaW-Ultrawide-Experimental.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/WaW-Ultrawide-Experimental.exe) | `CoDWaW.exe` | **Experimental**, simulated files only |

**COD4 and World at War are experimental.** Both tools were tested only on simulated files. Each searches for one plausible aspect-ratio value and could reject a real installation or select the wrong value. Keep an independent copy of the original EXE before applying either patch. Restore it if the game fails to launch or looks wrong.

MW2 and MW3 passed file-level tests using copies of original Steam executables. In-game visuals remain unverified for all four games. These tools target the original single-player releases. Remasters and multiplayer executables are unsupported.

## Installation

1. Close the game. In Steam, browse its local files.
2. Copy the matching patcher into the same folder as the single-player executable listed above.
3. Run the patcher. Check the selected preset. The default is 32:9 if the tool cannot detect your resolution. Pick your resolution and click **Apply patch**. If you see **Already applied**, the preset is active.
4. Launch the game, select your native resolution and leave the aspect ratio on **Auto**. If necessary, try the in-game 16:9 option, which uses the modified value.

These tools change the aspect-ratio floating-point value(s) in the game file. They do not set the resolution or adjust field of view separately. Multiplayer is outside their scope. All patchers are unsigned. Modifying a signed game file invalidates its signature until restored.

![MW2 Ultrawide showing an active 32:9 patch](MW2-Ultrawide.png)

## Presets

| Display family | Resolutions |
| --- | --- |
| 21:9 | 2560 Ã— 1080, 5120 Ã— 2160 |
| 21:9 | 3440 Ã— 1440 |
| 24:10 | 3840 Ã— 1600 |
| 32:10 | 3840 Ã— 1200, 5120 Ã— 1600 |
| 32:9 | 3840 Ã— 1080, 5120 Ã— 1440, 7680 Ã— 2160 |

The two 21:9 entries have different pixel proportions. Use the listed resolution for the correct ratio.

## Switch or undo

Close the game and rerun the same tool. Choose another preset and click **Apply patch**, or click **Restore original**. Keep the automatic backup in the game folder.

- MW2 uses `iw4sp.exe.original-25374375.bak` and checks the entire original against a known hash.
- MW3 uses `iw5sp.exe.original-24615914.bak` and checks the entire original against a known hash.
- COD4 uses `iw3sp.exe.ultrawide.bak` and World at War uses `CoDWaW.exe.ultrawide.bak`. Both check that the current file matches the backup outside the ratio. Neither can authenticate a retail build.

If a check fails, keep your backup and verify the game version. Steam's **Verify integrity of game files** can recover the game, but may update it or replace other modifications. No game files are included in this project.

## Build and test

Use PowerShell 7 on 64-bit Windows with the .NET Framework 4.x compiler. Run each test in a fresh process. The COD4 and World at War tests generate synthetic data. The MW2 and MW3 tests require your own unmodified executable or original backup.

```powershell
.\build.ps1
pwsh -NoProfile -File .\test-cod4.ps1
pwsh -NoProfile -File .\test-waw.ps1
pwsh -NoProfile -File .\test.ps1 -OriginalFile 'C:\path\to\iw4sp.exe.original-25374375.bak'
pwsh -NoProfile -File .\test-mw3.ps1 -OriginalFile 'C:\path\to\iw5sp.exe'
```

The build writes every standalone tool to `bin`. See [HANDOFF.md](HANDOFF.md) for implementation details, release steps and testing limits.

The WSGF reports for [Call of Duty 4](https://www.wsgf.org/dr/call-duty-4-modern-warfare) and [World at War](https://www.wsgf.org/dr/call-duty-world-war) informed the experimental searches for the 16:9 value.
