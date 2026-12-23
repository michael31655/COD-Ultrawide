# MW2 Ultrawide

A portable Windows patcher for **Call of Duty: Modern Warfare 2 (2009)** single-player. It corrects the aspect ratio when the game renders at an ultrawide resolution but stretches the scene. It changes one floating-point value in `iw4sp.exe`. You still choose your resolution in the game.

**Supported build** — Steam app 10180, build 25374375, Windows x64. Other builds and unrecognized modifications are rejected. Multiplayer is outside the scope of this tool.

![MW2 Ultrawide showing an active 32:9 patch](MW2-Ultrawide.png)

## Use the patcher

1. Close MW2. Download [MW2-Ultrawide.exe](MW2-Ultrawide.exe?raw=true) or build it from source.
2. In Steam, open the game's local files. Place the patcher in the folder containing `iw4sp.exe`.
3. Run the patcher. Pick the entry matching your resolution and click **Apply patch**. If it says **Already applied**, you are set.
4. Launch the game through Steam. Set your native resolution and leave the aspect ratio on **Auto**.

The patcher is unsigned. Applying a patch invalidates the game's digital signature until you restore the original. The tool checks the entire game file and creates `iw4sp.exe.original-25374375.bak` beside it on first use. Keep that backup.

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

Close the game and rerun the tool. Choose another preset and click **Apply patch**, or click **Restore original**. Both actions use the verified original backup. An earlier 32:9 patch from this project is recognized automatically.

If the backup is missing or damaged, use Steam's **Verify integrity of game files** to recover the game. Steam may install a newer build that requires an update to this tool. Keep unrelated mods backed up before verifying.

## Build and test

Use 64-bit Windows with the .NET Framework 4.x compiler. Run these commands from the project root in a fresh PowerShell 7 session. The test requires your own original executable or its verified backup.

```powershell
.\build.ps1
.\test.ps1 -OriginalFile 'C:\path\to\iw4sp.exe.original-25374375.bak'
```

The build writes `bin\MW2-Ultrawide.exe`. Tests build a fresh copy and work in a temporary folder. No game files are distributed. File changes and restoration have been tested on copies. In-game visuals still need confirmation.

See [HANDOFF.md](HANDOFF.md) for the implementation, test history and next steps.
