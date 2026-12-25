# Modern Warfare 2 Campaign Remastered (2020) DLL test build

Built for Battle.net version 1.1.3.1279292. **It has never run in the game.** Everything below about the running game is an inference until the first Check only log exists. Not released, and not part of the project's `build.ps1` or `release.ps1`. Do not offer it as a download.

It is an adapted copy of [the Modern Warfare Remastered build](../MWR-DLL-test/README.md), because both EXEs have the same layout: readable data, encrypted code and one 64:27 value among the renderer's start-up constants.

## Ban risk

[Activision's policy](https://support.activision.com/codpolicy), dated July 31, 2026, covers Call of Duty games released from Modern Warfare (2019) on, which includes this one by date. It bars unauthorized software that changes game data on disk or in memory. Bans can be temporary or permanent, permanent ones can apply to other Call of Duty games, and hardware bans are possible. It gives no exemption for a campaign. This is a wider risk than with the older games in this project. [PCGamingWiki](https://www.pcgamingwiki.com/wiki/Call_of_Duty:_Modern_Warfare_2_Campaign_Remastered) says the PC version needs Battle.net and an internet connection, and the EXE contains names such as `AntiCheatBanCheck`. How the game detects changes, if at all, is not known.

If the game rejects the DLL or closes itself, stop there. Do not look for ways around the protection.

## What the player saw without a mod

On December 25, 2026 the player reported no 32:9 choice, no way to select 5120 x 1440, and black bars.

The game's own `config.cfg` from that session holds `5120x1440`, `120 Hz`, `5120`, `1440` and `auto`. Its setting names are hidden, so what each value controls is a guess. It suggests that the game had the full window and drew a narrower picture inside it. That fits a limit in Auto, which this build raises. It does not explain why the resolution could not be selected. The menu may list only sizes that fit the shapes it knows, but that has not been checked.

**Display scaling** is another possible cause. The player's display is at 125% and this EXE does not declare that it handles scaling, so Windows may tell it that the screen is 4096 x 1152. The player already has the high DPI override set for Advanced Warfare, World at War, Modern Warfare 2, Modern Warfare 3, WWII and Call of Duty 2, but not for this game. It carries no ban risk, so try it first.

## What the mod does

| Part | Detail |
|---|---|
| File | `hid.dll`, beside `MW2CR.exe`, which imports 12 functions from it by name. All 47 functions Windows exports are passed on. |
| Change | One float in `.rdata` at `0x9A0178`, from 64:27 to the chosen ratio. The page is made read-only again. |
| Conditions | 64:27 occurs exactly once, at that address, the unpacked code refers to it, and two scans about 200 ms apart agree. Otherwise nothing is changed. |
| Never changed | Code, `MW2CR.exe`, and the two 16:9 values at `0x934AC0` and `0xA596B0`. |
| Check only | Preselected. Writes the same log but changes nothing. |
| Log | `COD-Ultrawide-MW2CR.log` in the game folder, overwritten at each start. |

The launcher does not import `hid.dll`. In any program other than `MW2CR.exe` the mod stays idle.

## Supported sizes

The mod stores a shape, not a resolution. Nothing in the DLL or installer is tied to the player's screen. The installer's **32:9** entry covers every exact 32:9 size:

| Size | Stored value | Checked how |
|---|---|---|
| 3840 x 1080 | 3.555556 | Stand-in program only |
| 5120 x 1440 | 3.555556, the same bytes | Stand-in program. The player can also test it in the game |
| 7680 x 2160 | 3.555556, the same bytes | Stand-in program only |

The player's screen is 5120 x 1440, so the other two cannot be confirmed in the game here. Someone with such a screen would have to do that. Whether the game lists each size in its resolution menu is not known for any of them. The installer also has 21:9, 24:10 and 32:10 entries.

## Test plan for the player

These steps are for the player's own 5120 x 1440 screen. On another screen, use its native size.


1. **No mod.** Right-click `MW2CR.exe`, then Properties, Compatibility, Change high DPI settings. Tick the override, choose Application, and start the game. If 5120 x 1440 can now be selected and the bars are gone, stop. No mod is needed.
2. **Check only.** Close the game, open `MW2CR-DLL-test-installer.exe`, keep **Check only** and click **Install mod**. Start the game from Battle.net, load a mission with Aspect Ratio on Auto, stay 30 seconds and quit. Read the log before going on.
3. **32:9.** Only if the log says `Check only: the one at 0x009A0178 would be changed`. Choose **32:9** and click **Change ratio**. Check the bars, the resolution list, the HUD, the pause menu and a cutscene.
4. Click **Remove mod** when done. Without the installer, delete `hid.dll`.

## Reading the log

- `Screen as the game sees it`: a size smaller than the real screen means that display scaling is in the way. For 5120 x 1440 at 125% that is 4096 x 1152.
- `narrower picture`: sizes with the full height but less width. The width shows which limit is in use:

  | Screen | 64:27 limit, the mod has the right target | 16:9 limit, the target is probably wrong |
  |---|---|---|
  | 3840 x 1080 | 2560 | 1920 |
  | 5120 x 1440 | about 3413 | 2560 |
  | 7680 x 2160 | 5120 | 3840 |

- `code references to 0x00934AC0`: shows whether code reads the unexplained 16:9 value. Look there next if 32:9 changes nothing.
- The rest is explained in [the Modern Warfare Remastered notes](../MWR-DLL-test/README.md#reading-the-log).

## Building and testing

```powershell
python profile.py "<game folder>\MW2CR.exe" --write mod\profile.rs
.\build.ps1
.\test\all.ps1 -Real "<game folder>\MW2CR.exe"
```

The game is never started. The stand-in is a made-up program with the same kind of layout, so the tests show that the mod behaves as designed, not that it works in the game.

Results on December 25, 2026: 16 of 16 stand-in cases, including all three 32:9 sizes, 56 of 56 installer checks on the stand-in, 56 of 56 with a scratch copy of the real EXE, and 15 of 15 profiler checks. Installer SHA-256 `D71C4D1C69835FE2A9C64A9C55715F0A5AFB648FDE19DA5E062871EE339C8477`, copied to the game folder and not run.
