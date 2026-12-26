# Call of Duty (2003), United Offensive (2004) and Call of Duty 2 (2005) campaign handoff

**All three are released and confirmed in short in-game tests at 5120 x 1440, on December 25, 2026.** No full campaign has been played. They are part of [version 1.0](TODO.md#version-10).

This page holds the state and history of all three. How each patcher works, its tests and its sources are in the notes beside the source.

| Game | Single-player EXE | Steam app / build | Files edited | Released file, SHA-256 | Full notes |
| --- | --- | --- | --- | --- | --- |
| Call of Duty (2003) | `CoDSP.exe` | 2620 / 60145 | `cgamex86.dll`, `uix86.dll`, settings | Build 5, `24CAB44E...` | [COD1-test](../experiments/COD1-test/README.md) |
| United Offensive | `CoDUOSP.exe`, in the same folder | 2640 / 1024 | `uo_cgamex86.dll`, `uo_uix86.dll`, settings | Build 5, `07B468F0...` | [UO-test](../experiments/UO-test/README.md) |
| Call of Duty 2 | `CoD2SP_s.exe` | 2630 / 76657 | `gfx_d3d_x86_s.dll`, settings | Build 3, `73EE2095...` | [COD2-test](../experiments/COD2-test/README.md) |

## How they work

- **Method:** each patcher edits the game's own unpacked DLL files and a few lines of its settings. It saves backups first and has a one-click undo. It adds no file that the game loads and does not touch the EXE or multiplayer.
- **EXEs are off limits.** All three are packed and contain a Steam ownership check. Do not unpack or change them.
- **Resolution:** the patchers set it themselves, because the first two games list only 4:3 sizes and Call of Duty 2 crashes when it changes resolution. Leave the Steam launch options empty.
- **Call of Duty (2003) and United Offensive:** the edit corrects the view, HUD, menus, messages, subtitles and crosshair, and adds the installed size to the Video Mode list. If Windows display scaling is above 100%, the patcher turns it off for that EXE.
- **Call of Duty 2:** the edit changes the ratio and the distance for model detail. It also moves the address where the DLL loads, which stops the game's own crash when graphics options change. The subtitles sit near the middle, at the player's request.
- **A separate mod is the fallback,** for example if the player wants movies fixed too.

## Known limits

- **Saving at high resolutions, first two games:** after a save by hand the game takes a picture of the screen, which did not fit in its 128 MB memory pool beside some missions. The patchers raise the pool to 256 MB with `com_hunkmegs`.
- **First two games:** a few rare messages, menu backgrounds and loading screens may stay stretched. Intro movies may stay black.
- **Call of Duty 2, released build 3:** at 32:9, **Restore original** leaves the subtitles in the middle. To put them back by hand, set `cg_subtitlePosX` to `120` in `main\players\<profile>\config.cfg`.
- **Call of Duty 2:** the player found no way to save by hand, so do not ask for it.
- **Not reported on:** scopes, mounted guns, movies, borderless and other screen sizes.

## Next version

Build 6 of Call of Duty (2003), SHA-256 `1AFE9A1C...`, and of United Offensive, `C1AC2BCF...`, and build 4 of Call of Duty 2, `096E48D7...`, are finished. **They have not been used in the games yet.**

- **New:** a screen with another wide size gets its own line in the list, Call of Duty 2 lists single sizes, "test" is gone from names and titles, and **Restore original** puts the Call of Duty 2 subtitles back.
- **Unchanged:** the edits to the game files, for the sizes the released builds had.
- **Where:** in the game folders, as `<ID>-Ultrawide-patcher.exe`. The confirmed builds beside them are still named `*-test-installer.exe`.
- **After the player confirms them in game:** replace the released files, push the local source and notes, and update this page.

Until then their source and notes stay on the player's PC. The notes on GitHub describe the released builds, whose source is in commit `e1c1b6d`.

## What each build showed

All on December 25, 2026, at 5120 x 1440.

| Game and build | Result |
| --- | --- |
| Call of Duty (2003), build 1 | Started normally, but at a 4:3 size. It needed Steam launch options that were not set. |
| United Offensive, build 1 | Never installed. The unmodified game does not list 5120 x 1440. |
| Call of Duty 2, build 1 | The player remembers applying it, but the files show it was not active. Why is not known. The unmodified game crashed on the change to 5120 x 1440. |
| Call of Duty (2003), build 2 | View, compass, health and ammo were right. Messages and subtitles were stretched and the crosshair was very thin. |
| Call of Duty (2003), build 3 | The player said the HUD, text and crosshair look great. |
| United Offensive, build 3 | The player said it looks correct. A save by hand stopped the game with a memory error. |
| Both, build 4 | **Do not use.** A wrong call in the mod crashed both games after every save by hand. |
| **Both, build 5, released** | The player confirmed that saving by hand works. The logs show build 5, 5120 x 1440 and the 256 MB pool, and both runs closed normally after less than a minute. The United Offensive save was in Bastogne, where build 3 had failed. The Call of Duty (2003) save was in the training mission, which is small enough for the old limit. |
| Call of Duty 2, build 2 | The player said it works. The log shows 5120 x 1440, the compass is round in a screenshot and four checkpoints saved without errors. |
| **Call of Duty 2, build 3, released** | The player confirmed centered subtitles and no crash when changing graphics options. |
