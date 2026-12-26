# Black Ops III (2015) campaign

`BO3-Ultrawide-patcher.exe` is the released download. It adds one mod file, `d3d11.dll`, beside `BlackOps3.exe` and never edits the EXE. It also sets **Field of View** to 120 in the game's settings file and puts the old value back on **Remove mod**. **Remove the mod before playing multiplayer or Zombies**, which use the same EXE and could get you banned. The source is in [experiments/BO3-D3D11-test](../../experiments/BO3-D3D11-test/README.md).

The [screenshot comparison tool](../../shared/compare_view.py) checks the scale of the game world at 32:9. It runs outside the game and only reads screenshots.

1. In the solo campaign, stand still and capture a detailed scene at 2560 x 1440 and 5120 x 1440. Keep the same aim, field of view and zoom. Use full, uncropped frames.
2. With Python, NumPy and Pillow installed, run the following command from the repository root using your screenshot paths.

```powershell
python shared/compare_view.py reference.png wide.png
```

3. If both scales are near 1 and the sides show more scenery, the center view is likely correct. Compare a circular HUD element and the pause menu separately. The tool deliberately excludes much of the HUD. It cannot diagnose menu or movie stretching.

See the [BO3 handoff](../../docs/BO3.md) for Steam build details and the campaign test plan.
