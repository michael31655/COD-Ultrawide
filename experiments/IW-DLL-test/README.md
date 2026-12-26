# Infinite Warfare (2016) campaign DLL test build

Test build, source only. Not released, not part of the project's `build.ps1` or `release.ps1`, and **never run in the game**. The installer, SHA-256 `5091D2F8...`, was copied to the player's game folder on December 24, 2026. Do not offer it as a download until the player has tested it.

## Test plan for the player

1. **No mod.** Start the campaign at 5120 x 1440. Take screenshots of a mission with the HUD, the mission map and a cutscene. If it looks right, no mod is needed.
2. Decide whether the [ban risk](#online-modes-and-activisions-policy) is acceptable. Close the game, open `IW-DLL-test-installer.exe`, choose **32:9** and click **Install mod**. Take the same screenshots, play at least ten minutes and die once.
3. Click **Remove mod** before playing multiplayer or Zombies.

Afterwards read the [log](#reading-the-log) and the exit code in Steam's `logs/gameprocess_log.txt`.

## Why a DLL

`iw7_ship.exe` is encrypted on disk and holds no readable 16:9 value, like Advanced Warfare. This build uses the method the player confirmed there: a DLL the game already loads by name changes one stored number after the game has unpacked itself. No game code is changed, in the file or in memory, and `iw7_ship.exe` stays original.

The EXE is 48,612,264 bytes, SHA-256 `A883EE28EE9F552C63D8ED1E352F60501B2E256D8857CA178C6DD3AAE622723B`, from Steam app 292730.

[PCGamingWiki](https://www.pcgamingwiki.com/wiki/Call_of_Duty:_Infinite_Warfare) lists Arxan anti-tamper for this game. If the game rejects the DLL or closes itself, stop there. Do not look for ways around the protection.

## What it does

| Part | Detail |
|---|---|
| File | `dsound.dll`, 64-bit, beside `iw7_ship.exe`. The game imports two functions from it, by number. `hid.dll` is not imported by this game. `dxgi.dll` stays free, because ReShade already uses it here. |
| Passed on | All 12 functions, with the same numbers as the Windows file. |
| Change | One float in `.rdata`, 16:9 to the chosen ratio. With several copies, only the one that the game's code reads. If that is not clear, nothing is changed. The page is made read-only again. |
| Timing | After at least 9 of 12 encrypted samples have changed and the area has stopped changing. Gives up after two minutes. |
| Check | EXE name, base address, time stamp and image size of Steam build 2715288. |
| Log | `COD-Ultrawide-IW.log` in the game folder, overwritten at each start. |

That the game has one such value, and that it controls the picture or HUD, is an inference from Advanced Warfare. It cannot be read on disk.

## Not known yet

- Whether the game starts and stays open with the DLL.
- Whether the mod is needed. Reports conflict. A [2016 player at 3440 x 1440](https://steamcommunity.com/app/292730/discussions/0/276237094313014839/) described a stretched HUD and stretched cutscenes, with real-time scenes right. [WSGF](https://www.wsgf.org/dr/call-duty-infinite-warfare) rates the HUD as fine but says some mission map information cannot be read. Nobody has looked at 32:9 on the player's PC. Play once without the mod to compare.
- Prerecorded movies and the mission map. This build does nothing for them.
- Display scaling. The player's display is at 125%. The log shows whether the game sees 5120 x 1440 or 4096 x 1152.
- ReShade and the other add-ons that are already in the game folder. If the game does not start, try it without the mod first, because the game had not been started since it was installed.

## Reading the log

1. `16:9 values found` and `Changed and read back correctly.` say whether the ratio was set.
2. `code references` should be at least 1 for the changed value.
3. `renderer settings` should show the window size twice, then three small fields, then the window, scene and display ratio. The address comes from the open source [iw7-mod](https://github.com/auroramod/iw7-mod) project and may not fit this build. Ignore the line if the size does not match the window.
4. `HUD layouts in game data` starts with the horizontal and vertical HUD scale. If the horizontal one is twice the vertical one at 32:9, the HUD is stretched. See the [HUD scaling notes](../../docs/HUD-STRETCH-METHOD.md). These places are the starting point for a HUD fix that only changes stored numbers.

## Online modes and Activision's policy

Campaign, multiplayer and Zombies share one EXE, so the mod cannot tell them apart and stays loaded online. Remove it before playing either online mode.

[Activision's policy for this game](https://support.activision.com/call-of-duty--infinite-warfare/articles/call-of-duty-infinite-warfare-security-enforcement-policy) bans software that deliberately modifies game data on disk or in memory. The listed penalty is a permanent online suspension and an account wipe. The page is written around online play and does not say whether the campaign is exempt. Similar wording is why Modern Warfare (2019) was left out. The player should know this before installing, and any public release needs a clear warning.

## Files

- `mod/`: DLL source and build script. Uses Rust, like `games/AW/ratio`.
- `IW-DLL-test.cs`, `build.ps1`: the installer. It uses a generated copy of `shared/Menu.cs`. The shared file is unchanged.
- `test/run.ps1 -Stock <original EXE>`: runs the DLL in a stand-in program with the game's memory layout. None of the game's code runs. `-Timeout` adds the two-minute case.
- `test/installer.ps1 -Stock <original EXE>`: tests the installer on copies. No window is shown.

Both passed on December 24, 2026: eight cases in the stand-in and 36 installer checks.
