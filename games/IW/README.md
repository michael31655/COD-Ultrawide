# Infinite Warfare (2016) campaign

`IW-Ultrawide-patcher.exe` is the released download. The game already fills an ultrawide screen by itself, but it stretches part of the HUD, such as the crosshair and the objective marker. The mod corrects only that. It adds one file, `dsound.dll`, beside `iw7_ship.exe` and never edits the EXE.

1. Close the game. Put the patcher beside `iw7_ship.exe`, run it and click **Install mod**. There is no ratio to choose, because the mod follows the resolution set in the game.
2. Start the campaign. The fix is always on. There are no keys to press.
3. If you have the first version, which had an F9 key, open the new patcher and click **Update mod**.
4. To undo, close the game and click **Remove mod**, or delete `dsound.dll`.

**Remove the mod before playing multiplayer or Zombies.** They use the same EXE, so the mod would load there too and could get you banned.

The source is in [experiments/IW-DLL-test](../../experiments/IW-DLL-test/README.md). All findings and open points are on the [Infinite Warfare page](../../docs/IW.md).
