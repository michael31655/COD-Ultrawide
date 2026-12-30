# Modern Warfare 2 Campaign Remastered (2020) at 32:9

**Not part of the project for now.** The game runs at 32:9 by itself, so it needs no mod. The player took it out on December 25, 2026 and asked to keep the findings here in case they see a problem later. It has no download and is not listed in the README or on the release page.

This page is about the remaster from 2020. The original [Modern Warfare 2 (2009)](MW2.md) has its own patcher.

## What the player saw

Both times without a mod, on a 5120 x 1440 screen:

| When, December 25, 2026 | Result |
| --- | --- |
| Early morning, about 5:30 | No 32:9 choice, 5120 x 1440 could not be selected, black bars. Not reported: whether the bars were in the menus, in a mission or both. |
| Late evening, about 23:50 | "it is rendering in 32:9 resolution without issue" |

Not reported: the HUD, cutscenes, a full mission or a full playthrough. No other screen size was tried.

## What changed in between

**The cause is not known.** Only one relevant difference was found.

| Checked | Result |
| --- | --- |
| Display scaling | **Different.** Windows had no compatibility entry for `MW2CR.exe` in the morning. In the evening it had `HIGHDPIAWARE`, which turns display scaling off for the game. The registry key that holds these entries last changed at 23:50:44, one second before the game created a folder in `players2`. That fits something setting it as the game started, but what set it is not known. |
| Does scaling explain it? | Not proven. [Modern Warfare Remastered](MWR.md) reached 5120 x 1440 while Windows still told it that the screen was 4096 x 1152. |
| The game's display settings | The same: `5120x1440`, `120 Hz` and `auto` in the player's `config.cfg`, before and after. |
| Graphics driver | The NVIDIA driver was installed on December 12. No update in between. |
| Windows restart | None. The PC had been running since December 24. |
| Monitor | Windows lost it at 6:13 and found it again at 14:12. So it was reconnected between the two tries, which also happens when a screen is switched off. |

**A lead that does not hold up:** at 8:57 that morning, Windows reported only 24 to 26 resolutions, without 5120 x 1440. In the evening it reported 346, with 5120 x 1440 near the end. But the monitor was disconnected at 8:57, which explains the short list. It was connected during the player's morning try, so the short list says nothing about that try. What the list looked like then was not recorded.

**Still possible:** the EXE has the text "More than %d display resolutions returned by the device", so it keeps a limited number. With 346 reported, the largest could be lost. The limit is not known, and the evening run worked with that long list.

## Findings from the files

- **EXE:** `MW2CR.exe`, 14,803,144 bytes, SHA-256 `9D554376FBE78248A423F6B776634453142FAFA1218645CD64B2499967512AAE`. Battle.net version 1.1.3.1279292. Its code is encrypted on disk and its stored data is readable. It imports `hid.dll`, `dxgi.dll` and `d3d11.dll` by name and draws with Direct3D 11.
- **64:27 at `0x9A0178`: leave it alone.** It looked like a 21:9 limit. Modern Warfare Remastered has the same value with the same numbers around it, and reaches 32:9 without a change. It may belong to the render resolution setting.
- **16:9 values:** `0x934AC0` is used for an unknown purpose. `0xA596B0` is an entry in a maths table. Leave both alone.
- **Aspect menu:** the choices are Auto, 4:3, 16:10, 16:9 and 21:9. There is no 32:9 choice, and **Auto** is the one to use.
- **Settings file:** `players2/<account number>/config.cfg`. The names of the settings are hidden, so what each value controls is a guess.
- **Menus:** black sides there may be normal, as in Modern Warfare Remastered.

## The mod that was not needed

**Test build 3 has never run in the game.** The same is true of builds 1 and 2. Source, tests and notes are in [experiments/MW2CR-DLL-test](../experiments/MW2CR-DLL-test/README.md). The finished installer is on the player's PC only. Build 3 adds one file, `hid.dll`, and never edits the EXE. It does the following:

- Turns display scaling off for the game while it runs.
- Gives the game a short resolution list that always has the desktop's own size.
- Measures the black edges of the picture, writes them to a log and saves a few small pictures.
- **F9** switches the 64:27 value, to see whether it matters. It does nothing to it by itself.

It has one 32:9 setting for 3840 x 1080, 5120 x 1440 and 7680 x 2160, as the player asked. All three passed on a stand-in program only.

## Ban risk of any mod

[Activision's policy](https://support.activision.com/codpolicy), dated July 31, 2026, covers Call of Duty games released from Modern Warfare (2019) on, which includes this one by date. It bars software that changes game data on disk or in memory and gives no exemption for a campaign. Bans can be permanent and can apply to other Call of Duty games. The player does not want this raised with them again, because the game has no multiplayer. Keep it in anything public.

## If the player sees a problem

1. Ask for a screenshot, and whether it is in the menus, a mission or a cutscene. Aspect Ratio should be on **Auto**.
2. **Do not ask them to change the high DPI setting in Windows.** They ruled that out. Look at the compatibility entry for `MW2CR.exe` under `HKCU\Software\Microsoft\Windows NT\CurrentVersion\AppCompatFlags\Layers` yourself, without changing it. If it is gone, scaling becomes the first suspect.
3. **Resolution missing or bars during a mission:** check which resolutions Windows reports while the monitor is on, before anything is restarted.
4. If a mod is needed, start with test build 3. Its README has the test plan and explains the log. First compare the EXE with the SHA-256 above. After a game update, run `profile.py` again.
5. **HUD stretched:** see the [HUD scaling notes](SHARED-CODE.md#diagnosing-a-stretched-hud). **Cutscene stretched:** see the [cutscene notes](CUTSCENES.md).
6. If a fix is made, put the game back in the README, the to-do list, the status table and the release text.

## Notes on the code

These cover `experiments/MW2CR-DLL-test`. The shared parts (passing calls on, reading memory, profile, installer, tests) are explained in the [Modern Warfare Remastered notes](MWR.md#notes-on-the-code). The settings tag here is `COD-ULTRAWIDE-H2`.

- **Check only still hooks:** it leaves the 64:27 value, display scaling and the resolution list alone, but `graphics()` still replaces entries in the DXGI method tables, because measuring needs them.
- **Order at start:** display scaling is turned off in `DllEntry`, because it has to happen before the game's first window. `graphics()` runs first in `work()`, before the log is opened, so that the game's first look at the display already gets the short list.
- **Threads:** the functions in `mod/graphics.rs` that replace Windows' own run on the game's threads. They may only leave a `note()`. The worker thread writes the log in `flush()`, because the log's line buffer is not shared safely.
- **`original()`:** another mod may have copied a method table. If the table is not known, any saved entry for the same slot is used.
- **Method table slots:**

| Object | Slots used |
| --- | --- |
| Factory | 7 `EnumAdapters`, 10 `CreateSwapChain` |
| Adapter | 7 `EnumOutputs` |
| Output | 7 `GetDesc`, 8 `GetDisplayModeList` |
| Swap chain | 8 `Present`, 9 `GetBuffer`, 10 `SetFullscreenState`, 13 `ResizeBuffers`, 14 `ResizeTarget` |
| Device | 5 `CreateTexture2D`, 40 `GetImmediateContext` |
| Context | 14 `Map`, 15 `Unmap`, 46 `CopySubresourceRegion` |
| Texture | 3 `GetDevice`, 10 `GetDesc` |

- **`desktop()`:** the array is a `DEVMODEW` of 220 bytes. The size field is at byte 68, the picture size at 172 and 176, the refresh rate at 184.
- **`look()`:** `Map` is called with `0x100000` (do not wait), so the game is never held up. `0x887A000A` means "still drawing", and the next frame tries again.
- **Extra cases in `test/run.ps1`:** `a` 3840 x 1080, `b` 7680 x 2160, `g` the graphics part, `k` the graphics part with check only.
