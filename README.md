# COD Ultrawide

Portable aspect-ratio patchers for Call of Duty single-player games on Windows x64. **Download just the EXE for your game** from the [latest release](https://github.com/michael31655/COD-Ultrawide/releases/latest). No installer or compilation required.

| Game | Download | Place beside | Status |
| --- | --- | --- | --- |
| Modern Warfare 2 (2009) | [MW2-Ultrawide.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/MW2-Ultrawide.exe) | `iw4sp.exe` | Steam build 25374375, file-tested |
| World at War (2008) | [WaW-Ultrawide-Experimental.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/WaW-Ultrawide-Experimental.exe) | `CoDWaW.exe` | **Experimental**, simulated files only |

**World at War is a test build.** No real World at War executable or gameplay was tested. The tool looks for one plausible aspect-ratio value. It may reject your version or identify the wrong value. Keep an independent copy of your original game file. If the game fails to launch or looks wrong, restore the original.

## Installation

1. Close the game. In Steam, browse its local files.
2. Copy the matching patcher into the same folder as the single-player executable listed above.
3. Run the patcher. Pick your resolution and click **Apply patch**. If you see **Already applied**, the preset is active.
4. Launch the game, select your native resolution and leave the aspect ratio on **Auto**. If necessary, try the in-game 16:9 option, which uses the modified value.

These tools change one floating-point value in the game file. They do not set the resolution or adjust field of view separately. Multiplayer is outside their scope. Both patchers are unsigned. Modifying a signed game file invalidates its signature until restored.

![MW2 Ultrawide showing an active 32:9 patch](MW2-Ultrawide.png)

## Presets

| Display family | Resolutions |
| --- | --- |
| 21:9 | 2560 × 1080, 5120 × 2160 |
| 21:9 | 3440 × 1440 |
| 24:10 | 3840 × 1600 |
| 32:10 | 3840 × 1200, 5120 × 1600 |
| 32:9 | 3840 × 1080, 5120 × 1440, 7680 × 2160 |

The two 21:9 entries have different pixel proportions. Use the listed resolution for the correct ratio.

## Switch or undo

Close the game and rerun the same tool. Choose another preset and click **Apply patch**, or click **Restore original**. Keep the automatic backup in the game folder.

- MW2 uses `iw4sp.exe.original-25374375.bak` and checks the entire original against a known hash.
- World at War uses `CoDWaW.exe.ultrawide.bak` and checks that the current file matches the backup outside the ratio. It cannot authenticate a retail build.

If a check fails, keep your backup and verify the game version. Steam's **Verify integrity of game files** can recover the game, but may update it or replace other modifications. No game files are included in this project.

## Build and test

Use PowerShell 7 on 64-bit Windows with the .NET Framework 4.x compiler. Run each test in a fresh process. The World at War tests generate synthetic data. MW2 tests require your own unmodified executable or original backup.

```powershell
.\build.ps1
pwsh -NoProfile -File .\test-waw.ps1
pwsh -NoProfile -File .\test.ps1 -OriginalFile 'C:\path\to\iw4sp.exe.original-25374375.bak'
```

The build writes both standalone tools to `bin`. See [HANDOFF.md](HANDOFF.md) for implementation details, release steps and testing limits.

The [WSGF World at War report](https://www.wsgf.org/dr/call-duty-world-war) documents the 16:9 constant used as the starting point for the experimental patcher.
