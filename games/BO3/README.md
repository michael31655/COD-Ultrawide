# Black Ops III (2015) campaign

**Experimental.** The [screenshot comparison tool](../../shared/compare_view.py) checks the scale of the game world at 32:9. It runs outside the game and only reads screenshots. A [DLL test build](../../experiments/BO3-DLL-test/README.md) crashed the game in its first test on December 25, 2026 and was dropped. A Steam Workshop mod was tried and dropped too. A mod of our own that corrects the picture as the game draws it is in a trial stage.

1. In the solo campaign, stand still and capture a detailed scene at 2560 x 1440 and 5120 x 1440. Keep the same aim, field of view and zoom. Use full, uncropped frames.
2. With Python, NumPy and Pillow installed, run the following command from the repository root using your screenshot paths.

```powershell
python shared/compare_view.py reference.png wide.png
```

3. If both scales are near 1 and the sides show more scenery, the center view is likely correct. Compare a circular HUD element and the pause menu separately. The tool deliberately excludes much of the HUD. It cannot diagnose menu or movie stretching.

See the [BO3 handoff](../../docs/BO3.md) for Steam build details and the campaign test plan.
