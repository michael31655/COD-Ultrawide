# Advanced Warfare (2014) campaign

Confirmed in game at 5120 x 1440 on the Windows Steam campaign, build 24781812. See the [campaign handoff](../../docs/AW.md) for how it works and what is still unchecked.

## Install the mod

1. Close the game. Put `AW-Ultrawide-patcher.exe` beside `s1_sp64_ship.exe` and run it.
2. Choose your ratio and click **Install mod**. This adds `hid.dll`. The game EXE is not changed.
3. Start the campaign from Steam. Set the resolution to your monitor's and keep the aspect ratio on **Auto**. The mod writes `COD-Ultrawide-AW.log` in the same folder.
4. To undo, close the game and click **Remove mod**, or delete `hid.dll`.

Remove the mod before playing multiplayer. It uses the same folder.

## Compare the same scene

This separate Python tool compares a 16:9 screenshot with a wider capture to check for stretching, zoom or black bars. It reads only the two screenshots.

1. Stand still at a detailed checkpoint. Take a 2560 x 1440 screenshot, then a 5120 x 1440 screenshot without changing position, aim or zoom. Keep the full frames.
2. With Python, NumPy and Pillow installed, run this from the repository root using your screenshot paths.

```powershell
python shared/compare_view.py reference.png wide.png
```

3. Check the reported X and Y scales. If both are close to 1, look for additional scenery at the sides. If X is close to 2 and Y is close to 1, the image may be stretched horizontally. If both increase together, check for lost vertical view. Retake the pair if the match is inconclusive.

The tool cannot infer absolute FOV or confirm HUD and movie scaling. Compare those separately using the [campaign handoff](../../docs/AW.md).
