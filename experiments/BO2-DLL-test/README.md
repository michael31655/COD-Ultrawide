# Black Ops II (2012) campaign DLL test build

**Test build 2 is confirmed in a short in-game test at 5120 x 1440.** On December 25, 2026 the player reported that it works in game, that loading a save works, and that the game reloaded the checkpoint after a death without a crash. The player also said the HUD and menus look good. The log shows test build 2, the ratio set 0.2 seconds after the start and a 5120 x 1440 picture. The installer is `BO2-Ultrawide-patcher.exe` on the project's [releases page](https://github.com/michael31655/COD-Ultrawide/releases). It is not built by the project's `build.ps1`.

## Why a DLL

`t6sp.exe` has the same Steam layout as World at War: it starts in `.bind` and its code is encrypted on disk. World at War refused an edited EXE, and its replacement `faultrep.dll` was confirmed in game. This build uses the same method. No game code is changed, in the file or in memory, and `t6sp.exe` stays original.

If the game rejects the DLL or closes itself, stop there. Do not look for ways around the copy protection. The EXE's debug path contains `codSteam_CEG_bin`, so it may have the same kind of checks as Black Ops.

## What it does

| Part | Detail |
|---|---|
| File | `faultrep.dll`, 32-bit, beside `t6sp.exe`. The game imports only `ReportFault` from it. `d3d11.dll` and `dxgi.dll` stay free for ReShade. |
| Passed on | `ReportFault` and `ReportCoreHang`, to the copy in Windows. Parts of Windows import the second one. |
| Change | One float at VA `0xB26A60` (file `0x724C60`), 16:9 to the chosen ratio. It is the only 16:9 value in the readable data, next to 16:10 and 4:3. The page is made read-only again. |
| Timing | After Steam's startup has replaced the first, middle and last code bytes. In the stand-in the write follows within about a millisecond. |
| Check | Base address, time stamp and image size of Steam build 26246181. Any other EXE, including multiplayer and Zombies, is left alone. |
| Log | `COD-Ultrawide-BO2.log` in the game folder, overwritten at each start. If that file is still held by an earlier process, the name gets the process number. |

In Black Ops the matching value is read when the renderer starts and on a video restart, and Auto uses it for every ratio wider than 16:10. Black Ops II works the same way as far as its log shows: the game takes over the ratio and holds no 16:9 value afterwards.

## Copy protection risk (reviewed December 25, 2026)

- **What crashed Black Ops:** a HUD fix that changed program code. Loading a save after a death ran a check that covers that code.
- **What this build does:** it writes to the game's memory in one place, once: the 4 bytes of the ratio. The compiled DLL has a single instruction that writes there, and the stand-in confirms that code and all other data stay the same.
- **Closest evidence:** the released Black Ops mod changes the same kind of number in read-only data, in the same way. It has been through a death, many mission loads and a session of 4 hours 34 minutes.
- **In game, December 25, 2026:** loading a save and dying both went fine. Whether Black Ops II ever checks the area that holds its ratio cannot be seen on disk.

## Not known yet

- Whether the whole campaign runs without problems.
- Whether the movies are right. The player said the HUD and menus look good.
- Whether **Windowed (Fullscreen)** needs its own check. In the logged session the game saw the full 5120 x 1440.

## Reading the log

1. `Ratio set.` and `16:9 already copied into game data: 0` mean the write came early enough, as far as can be seen.
2. `code references to the ratio` should be at least 1.
3. Each settled window size lists the size, the style, where the game keeps its size and ratio, and its display and safe area settings. The same list is written again after about 45 seconds and 3, 8, 15 and 25 minutes, because the game places its HUD again when a mission loads. These places are the starting point for a HUD fix that only changes stored numbers.
4. The last line is `The game closed.` with the time, unless Windows ended the process. That line also appears when the copy protection closes the game, so always compare with the exit code in Steam's `logs/gameprocess_log.txt`. `0x8000DEAD` was the copy protection in Black Ops.

Test build 1 listed only eight places, once, shortly after the window opened. That could have missed the HUD in a mission. Test build 2 changes the log only.

## Online modes

Multiplayer and Zombies are separate Steam apps, 202990 and 212910, that install into the same folder. Neither is installed on the player's PC. `faultrep.dll` would probably load there too. It does nothing in them, but an unknown DLL in an online game with anti-cheat still carries a ban risk. Remove the mod before playing them.

## Files

- `mod/`: DLL source and build script. Uses MSYS2 `mingw64` GCC with `-m32`. Repeat builds are identical.
- `BO2-DLL-test.cs`, `build.ps1`: the installer. It uses a generated copy of `shared/Menu.cs`. The shared file is unchanged.
- `test/run.ps1 -Stock <original EXE>`: runs the DLL in a stand-in program with the game's memory layout. None of the game's or Steam's code runs. `-Timeout` adds the two-minute case.
- `test/installer.ps1 -Stock <original EXE>`: tests the installer on copies. No window is shown.
