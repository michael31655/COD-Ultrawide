# Modern Warfare Remastered (2017) at 32:9

**Not part of the project for now.** The game runs at 32:9 by itself, so it needs no mod. The player took it out on December 25, 2026 and asked to keep the findings here in case they see a problem later. It has no download and is not listed in the README or on the release page.

This page is about the remaster from 2017. The original [Call of Duty 4 (2007)](COD4.md) has its own patcher.

## What the player saw

On December 25, 2026, at 5120 x 1440:

- The game was at 32:9 and "all hud looked good".
- The menus stay 16:9 with black bars. The player accepts that if there is nothing to draw at the sides.
- Not reported: cutscenes, a full mission or a full playthrough. Only 5120 x 1440 was tested.

The installed test build was set to **Check only**, which changes nothing, so this is the original game. Steam logged two starts, about 7 minutes and 1 minute, both with exit code 0. The mod wrote no new log for the second start, and its `hid.dll` was gone from the game folder when checked afterwards, so that start was most likely without it.

## Evidence from the log

The full log of the first start is in `experiments/MWR-DLL-test/archive/2026-12-25-check-only.log`, on the player's PC only. Addresses are offsets from the start of the EXE in memory.

| What the log shows | What it means |
| --- | --- |
| `Check only: the one at 0x007F0158 would be changed. Nothing was changed.` | Nothing was modified. |
| Window 5120 x 1440, stored ratio 3.555556, at `0x0215B088` and `0x0239F4CC` | The game uses the real shape of the window. It does not stop at 21:9. |
| Scale 3.0 by 3.0 and a layout of 1706.67 x 480 at `0x0255CD30` | The layout has the same scale both ways, which fits the good HUD report. |
| Scene size 1354 x 381 up to second 37, then 5120 x 1440 by second 57 | The 3D picture started at a very low resolution and was at full size later. What changed it is not known. |
| Code reads `0x007F0158` (64:27) in 2 places and `0x0078398C` (16:9) in 10 | Both values are in use. Neither held the picture to a narrower shape. |
| Screen as the game sees it: 4096 x 1152 | Windows display scaling at 125%. The window still reached 5120 x 1440. |

## Findings from the files

- **EXE:** `h1_sp64_ship.exe`, 20,213,128 bytes, SHA-256 `3D23E86930668244D43A026552D5E1298A7C8CC63B82A54A7AD857E7B41F9190`. Steam app 393080, build 4038607. Its code is encrypted on disk and its stored data is readable. It imports `hid.dll` by name.
- **64:27 at `0x7F0158`: do not change it.** The test build was made on the guess that this was a 21:9 limit. That was wrong. It sits beside 0.3072, which is 640 x 480 in megapixels, and `players2/config.cfg` stores 7.3728, which is 5120 x 1440 in megapixels. It probably belongs to the render resolution setting. That part is an inference.
- **16:9 values:** `0x78398C` is used by code for an unknown purpose. `0x8AF380` is an entry in a maths table. Leave both alone.
- **Other ratios:** 32:9 at `0x79797C` and 4:3 at `0x7987EC` look like HUD drawing constants. 21:9 (2.3333) and 43:18 do not occur.
- **Menus:** the backgrounds of the main menu, campaign, options, mission select and mission loading are movie files of 1920 x 1080 or smaller, in 16:9 or narrower. There is nothing to show at the sides. A mod could only stretch them, cut off half their height or invent a fill. This comes from the files, not from screenshots.
- **Aspect menu:** the choices are Auto, 4:3, 16:10, 16:9 and 21:9. There is no 32:9 choice, and **Auto** is the one to use.

## Public sources

- A [player in 2022](https://steamcommunity.com/app/393080/discussions/0/5239403117933363918/) said that 21:9 is the widest setting. That is true of the menu, but Auto goes wider.
- [PCGamingWiki](https://www.pcgamingwiki.com/wiki/Call_of_Duty:_Modern_Warfare_Remastered) says that prerecorded cutscenes have bars at the sides. A [campaign video at 3440 x 1440](https://www.youtube.com/watch?v=qjI78XR9d48) shows briefings as a 16:9 picture in the middle with blurred sides. Expect the same at 32:9.
- No earlier test at 5120 x 1440 and no 32:9 fix were found.

## Ban risk of any mod

[Activision's policy for this game](https://support.activision.com/call-of-duty--modern-warfare-remastered/articles/call-of-duty-modern-warfare-remastered-security-enforcement-policy) bars software that changes game data on disk or in memory. The stated penalty for a first offense is a permanent online suspension and a stats reset, and the campaign is not mentioned. Multiplayer is Steam app 393100, in the same folder, so it would load the same mod file. Remove any mod before playing it.

## If the player sees a problem

1. Ask for a screenshot, the mission, and the Aspect Ratio and render resolution settings. Set Aspect Ratio to **Auto** first.
2. **Picture blurry or blocky:** check the render resolution setting before anything else, because of the low scene size at the first start.
3. **Picture narrower than the screen:** install **Check only**, start the game once and compare its log with the table above. The stored ratio should be 3.555556.
4. **HUD stretched:** compare the two scale numbers at `0x0255CD30`. They should be equal. See the [HUD scaling notes](SHARED-CODE.md#diagnosing-a-stretched-hud).
5. **Cutscene stretched:** see the [cutscene notes](CUTSCENES.md). The game uses Bink 2, like Ghosts and Advanced Warfare.
6. Do not install the test build's 32:9 setting. It changes the value that should be left alone. A real fix needs a new target.
7. If a fix is made, put the game back in the README, the to-do list, the status table and the release text.

The source of the test build is kept in [experiments/MWR-DLL-test](../experiments/MWR-DLL-test/README.md), with build steps and tests. Two other test builds use its notes or its `profile.py`, so leave the folder where it is.

## Notes on the code

These cover `experiments/MWR-DLL-test`. Everything except the `CAMPAIGN` point also holds for `experiments/MW2CR-DLL-test`, which started as a copy.

- **`CAMPAIGN` in `mod/hid.rs`:** must stay in lower case and must not move into `profile.rs`. Multiplayer (`h1_mp64_ship.exe`) sits in the same folder and loads the same `hid.dll`, so this name is what keeps the mod idle there.
- **`CONFIG` in `mod/hid.rs`:** the installer finds the 20-byte tag (`COD-ULTRAWIDE-H1`, padded with zeros) and writes the ratio as a float directly after it. The tests do the same. A ratio of 64:27 or less, or of 8 or more, means check only.
- **`resolve()`:** Windows' own `hid.dll` is loaded at the first call of a function, not in `DllEntry`, because of the loader lock.
- **`pass_on()`:** `eax` holds the function number. All argument registers and the stack must be preserved.
- **`read()`:** uses `ReadProcessMemory` on the game's own process, because that fails cleanly on unreadable memory where a direct read would crash.
- **`references()`:** also counts a match one byte further on, for instructions with one more byte after the address. `walk()` reads 16 bytes past each 64 KB block, so a reference across the edge is not missed.
- **`ENOUGH`:** 9 of 12 code samples, because a few may never change. Do not wait for all 12.
- **`samples()` in `profile.py`:** padding and some code are plain in the encrypted `.text`. The 256 bytes around a sample must therefore all look encrypted, and a sample must not hold an address that Windows relocates.
- **`show_ratios()` in `profile.py`:** four-byte ratio values also turn up by chance in tens of megabytes. Hits marked "(unaligned)" are not real constants.
- **Installer, `Running()` and `PathOf()`:** while a program starts or closes, Windows cannot say where it runs from, and .NET can return an empty module. That is why it asks again for up to a second and then assumes the game's folder.
- **Installer, `Publish()`:** `File.Replace` can fail after it has already taken the old file away. The temporary file is then the only complete copy and must not be deleted.
- **`build.ps1`:** makes its menu by replacing exact texts from `shared/Menu.cs`. A change to one of those texts there stops this build with "Menu text not found exactly once".
- **Build tools:** `mod/build.ps1` needs Rust for `x86_64-pc-windows-msvc`, but no Visual Studio or Windows SDK. The tests also need Python and the MSYS2 mingw64 tools. `-Tools` in `test/prepare.ps1` names their folder.
- **`test/all.ps1`:** starts its parts with `-EncodedCommand`, because `-File` passes a list of cases as one text.
- **`test/make-standin.py`:** the empty relocation block at the end is needed. It lets Windows load the stand-in at a random address, which tests `BASE`.
- **Cases in `test/run.ps1`:** `n` normal, `c` check only, `u` no code reads the value, `z` no 64:27, `d` two of them, `w` wrong address, `l` read only by the code that unpacks last, `h` two samples never change, `x` other time stamp, `i` other image size, `o` other program name, `p` multiplayer's name (the launcher's in MW2CR), `e` no profile, `t` code never unpacks.
