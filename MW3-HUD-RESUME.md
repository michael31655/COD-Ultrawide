# MW3 campaign HUD correction

## Release status

The player confirmed correct world and HUD proportions at 5120 x 1440 on Steam build 24615914. The [MW3-Ultrawide.exe](https://github.com/michael31655/COD-Ultrawide/releases/download/v1.0.0/MW3-Ultrawide.exe) campaign patcher now includes that correction for every preset. Only the 32:9 result has in-game confirmation.

## Upgrading and restoring

1. Close MW3. Place the current patcher beside `iw5sp.exe` and retain `iw5sp.exe.original-24615914.bak`.
2. On stock files, **Apply patch** updates the aspect ratio and HUD. With an older aspect-only patch, keep the active preset selected and click **Apply HUD fix**.
3. **Undo HUD fix** means the correction is active. This includes files patched with the successful preview. No reapplication is needed. Undoing just the HUD change keeps the world aspect ratio. Changing presets applies both edits.
4. **Restore original** removes both changes and retains the verified backup. Use the current patcher to restore, since older aspect-only tools reject the added HUD edit.

## Implementation

The correction updates a single operand in the campaign placement calculation. The original aspect edits remain at file offsets `0x1BCEF3` and `0x1BCFDC`. Earlier experiments that redirected renderer width reads caused horizontal bands. Do not reintroduce those changes.

The earlier notes dismissed the screen placement initializer at RVA `0x8DA80` as menu-only. A caller trace on the original backup links it to the crosshair.

- The initialization at `0x8DD00` sets up three layouts. The call at `0x8DE5C` passes `0x717330` with the wide flag set. The alternate layout at `0x7173A0` uses a different branch.
- `0x8D8F0` selects between those layouts. Code using the crosshair settings (`cg_drawCrosshair` and `cg_crosshairDynamic`) calls the selector at `0x3E1AC` and `0x3E32C`. The first path passes equal source width and height and alignment 2 to `0x78540`, which reaches `0x8D020` via `0x8CEF0`. Centering uses half the true width. Size uses the placement scale at offsets 0 and 4.
- The wide branch reads active aspect at `0x64FE6C`, checks for at least 1.6, then independently divides width by a fixed 16:9 value at `0x3F7EC8`. Its result feeds both the horizontal scale and inverse scale. At 5120 x 1440 the predicted scales are 6 horizontally and 3 vertically.
- The patcher changes the displacement at file offset `0x8CF0F` from `B5 A3 36 00` to `59 23 5C 00`. The existing division at RVA `0x8DB0B` then reads the active aspect already checked by the branch. The predicted horizontal scale becomes 3. The other branches and shared constants are unchanged. See [HUD-STRETCH-METHOD.md](HUD-STRETCH-METHOD.md).

## Verification

| State of 5,625,400-byte iw5sp.exe | SHA-256 |
| --- | --- |
| Original backup | `A97D2BBC7E495E4CF1A3B7E9A021E25B2C7B461D63F2B88D3CFE8782E8DC1023` |
| 32:9 aspect only | `52CE866ED5830853CD4204ADB807B7713A5BD60A795EB62FE87F1E84326C8109` |
| 32:9 with HUD fix | `384474C379A2D5CCAF16A8FCD77D153F37927B9439B67ED45A74FD85EA5EDFA1` |

The installed 32:9 game file that the player tested matched the HUD hash above. The original backup matched the stock hash. The release build passed all 45 MW3 checks on disposable copies. Never distribute the campaign EXE or backup.

Run from PowerShell 7 with an original file or backup. Omit `-UseRelease` to test a fresh build.

```powershell
$stock = 'C:\path\to\iw5sp.exe.original-24615914.bak'
pwsh -NoProfile -File .\test-mw3.ps1 -OriginalFile $stock -UseRelease
pwsh -NoProfile -File .\test-backup.ps1 -Game MW3 -OriginalFile $stock -UseRelease -Preview
```
