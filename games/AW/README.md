# Advanced Warfare (2014) campaign

**Experimental.** This Python tool compares a 16:9 screenshot with a wider capture to check for stretching, zoom or black bars. It reads only the two screenshots. There is no patcher for `s1_sp64_ship.exe` yet.

## Compare the same scene

1. Stand still at a detailed checkpoint. Take a 2560 x 1440 screenshot, then a 5120 x 1440 screenshot without changing position, aim or zoom. Keep the full frames.
2. With Python, NumPy and Pillow installed, run this from the repository root using your screenshot paths.

```powershell
python shared/compare_view.py reference.png wide.png
```

3. Check the reported X and Y scales. If both are close to 1, look for additional scenery at the sides. If X is close to 2 and Y is close to 1, the image may be stretched horizontally. If both increase together, check for lost vertical view. Retake the pair if the match is inconclusive.

The tool cannot infer absolute FOV or confirm HUD and movie scaling. Compare those separately using the [campaign handoff](../../docs/AW.md).
