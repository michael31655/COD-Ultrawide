# Modern Warfare 2 Campaign Remastered (2020) DLL test build

**Not needed. The game runs at 32:9 by itself, and the player took it out of the project on December 25, 2026.** What they saw, what changed, all findings and how to pick the game back up are in [docs/MW2CR.md](../../docs/MW2CR.md). This page only describes the build.

**Test build 3, December 25, 2026. It has never run in the game.** Built for Battle.net version 1.1.3.1279292, source only, never released. Everything below about the running game is an inference. Do not suggest changing the high DPI setting in Windows, because the player ruled that out.

The DLL started as a copy of [the Modern Warfare Remastered build](../MWR-DLL-test/README.md), because both EXEs have the same layout: readable data, encrypted code and one 64:27 value among the renderer's start-up constants. The measuring part follows the [Black Ops III mod](../../docs/BO3.md).

## Ban risk

[Activision's policy](https://support.activision.com/codpolicy), dated July 31, 2026, covers Call of Duty games released from Modern Warfare (2019) on, which includes this one by date. It bars unauthorized software that changes game data on disk or in memory. Bans can be temporary or permanent, permanent ones can apply to other Call of Duty games, and hardware bans are possible. It gives no exemption for a campaign. This is a wider risk than with the older games in this project. [PCGamingWiki](https://www.pcgamingwiki.com/wiki/Call_of_Duty:_Modern_Warfare_2_Campaign_Remastered) says the PC version needs Battle.net and an internet connection, and the EXE contains names such as `AntiCheatBanCheck`. How the game detects changes, if at all, is not known.

If the game rejects the DLL or closes itself, stop there. Do not look for ways around the protection.

## What the player saw without a mod

That evening the game ran at 32:9 without a mod. This section describes the first try, in the early morning, which the mod was made for.

On December 25, 2026 the player reported no 32:9 choice, no way to select 5120 x 1440, and black bars.

The game's own `config.cfg` from that session holds `5120x1440`, `120 Hz`, `5120`, `1440` and `auto`. Its setting names are hidden, so what each value controls is a guess. It suggests that the game had the full window and drew a narrower picture inside it.

**What Modern Warfare Remastered showed the same evening:** it reached 32:9 by itself on Auto, with its 64:27 value unchanged and only its menus at 16:9 with black sides. See [its findings page](../../docs/MWR.md). The values around 64:27 are identical in both EXEs. So that value is now a weak suspect here, and it may belong to something else, such as the render resolution. The player's report did not say whether the bars were in the menus, in a mission or both.

**Possible causes:**

| Cause | What supports it | What the mod does |
|---|---|---|
| 5120 x 1440 is lost from the resolution list | The EXE has the text "More than %d display resolutions returned by the device", so it keeps a limited number. In the evening of December 25 Windows reported 346 modes to a test program, with 5120 x 1440 at place 342. The game's limit is not known. | Gives the game a short list that always has the desktop's own size |
| Display scaling | At 125%, a program like this one is told that the screen is 4096 x 1152. The EXE does not say that it handles scaling. | Turns scaling off for this program while it runs. Modern Warfare Remastered reached 5120 x 1440 without this. |
| Auto stops at 64:27, about 21:9. Weak. | One 64:27 value beside the renderer's constants. The menu ends at "wide 21:9". | Nothing by itself. **F9** switches the value to the chosen ratio and back. |

## What the mod does

| Part | Detail |
|---|---|
| File | `hid.dll`, beside `MW2CR.exe`, which imports 12 functions from it by name. All 47 functions Windows exports are passed on. |
| F9 | Switches one float in `.rdata` at `0x9A0178`, from 64:27 to the chosen ratio and back. Works only while the game is in front. The game may need a change of resolution before it reads the value again. The page is made read-only again. |
| Conditions for it | 64:27 occurs exactly once, at that address, the unpacked code refers to it, and two scans about 200 ms apart agree. Otherwise it is left alone. |
| Resolution list | Each size and refresh rate once, the 16 largest sizes, at most 128 entries, in Windows' order. The desktop's current size is added if Windows leaves it out. Done by replacing one entry in the method table of Windows' own DXGI output object. |
| Display scaling | `SetProcessDPIAware`, before the game's first window |
| Measuring | Copies one finished frame every two seconds, measures its black edges and writes them to the log. Stops after 30 minutes. |
| Saved frames | Up to 10 small pictures, the first after 25 seconds and then one every 40 seconds. **F10** saves one more. `COD-Ultrawide-MW2CR-frame-01.bmp` and so on, overwritten by the next start. |
| Log | `COD-Ultrawide-MW2CR.log` in the game folder. The one before it is kept as `COD-Ultrawide-MW2CR-previous.log`. |
| Never changed | Game code, `MW2CR.exe`, settings, saves, and the two 16:9 values at `0x934AC0` and `0xA596B0` |
| Check only | The last entry in the installer. It logs and measures but changes nothing. |

The launcher does not import `hid.dll`. In any program other than `MW2CR.exe` the mod stays idle. Source: `mod/hid.rs` and `mod/graphics.rs`.

## Supported sizes

The mod stores a shape, not a resolution, and reads the screen's size from Windows. Nothing is tied to the player's screen. The installer's **32:9** entry covers every exact 32:9 size:

| Size | Checked how |
|---|---|
| 3840 x 1080 | Stand-in program only |
| 5120 x 1440 | Stand-in program. The player can also test it in the game |
| 7680 x 2160 | Stand-in program only, also as a desktop size that Windows leaves out of its list |

The other two sizes need a report from someone with such a screen. The installer also has 21:9, 24:10 and 32:10 entries.

## Test plan for the player

One start is meant to be enough to see what works and to give the next build what it needs.

1. Close the game. Open `MW2CR-DLL-test-installer.exe`, keep **32:9** and click **Install mod**.
2. Start the game from Battle.net with Aspect Ratio on Auto. Look in the video settings whether 5120 x 1440 is there.
3. Load a mission and play for about two minutes. Open the pause menu once. Press **F10** wherever something looks wrong.
4. Only if black bars are there during the mission itself, press **F9** once and see whether they change. Then quit and say what they saw. If the game does not start or closes itself, click **Remove mod**. Without the installer, delete `hid.dll`.

## Reading the log

| Line | Meaning |
|---|---|
| `F9 pressed` | When the 64:27 value was switched, and to what. Compare the `MEASURED PICTURE` lines before and after. |
| `MEASURED PICTURE` | The real result. 5120 x 1440 with no black edges means that the bars are gone. Each line covers about 16 seconds, so a dark scene can still look like bars. |
| `Resolution list` | What Windows reported and what the game got. If the size was in the list and the game still does not offer it, the menu filters by shape. |
| `Picture buffer created` | The size the game draws at. |
| `Screen as the game sees it` | Should be the real screen size |
| `Saved frame` | When each picture was taken |

If bars remain, their size tells which limit is in use:

| Screen | Picture at a 64:27 limit | Picture at a 16:9 limit |
|---|---|---|
| 3840 x 1080 | 2560 | 1920 |
| 5120 x 1440 | about 3413 | 2560 |
| 7680 x 2160 | 5120 | 3840 |

- **Still 64:27 after F9:** the game read the value earlier, keeps a copy or does not use it for this. The log lists where working data holds 64:27 and the narrower size.
- **16:9 only in menus:** normal, as in Modern Warfare Remastered.
- **16:9 in a mission:** look at `0x934AC0` next. The log shows whether code refers to it.
- **No bars but wide shapes in the saved frames:** the HUD or a scene is stretched. The methods of the [Black Ops III mod](../../docs/BO3.md) are the next step.
- The rest is explained in [the Modern Warfare Remastered notes](../MWR-DLL-test/README.md#reading-the-log).

## Building and testing

```powershell
python profile.py "<game folder>\MW2CR.exe" --write mod\profile.rs
.\build.ps1
.\test\all.ps1 -Real "<game folder>\MW2CR.exe"
```

The game is never started. The stand-in is a made-up program with the same kind of layout, so the tests show that the mod behaves as designed, not that it works in the game.

Results for build 3 on December 25, 2026: 18 of 18 stand-in cases, including all three 32:9 sizes, F9, F10, a shortened resolution list, a desktop size missing from Windows' list, measured black edges and a saved frame. Key presses were simulated for the mod alone. 56 of 56 installer checks on the stand-in, 56 of 56 with a scratch copy of the real EXE, and 15 of 15 profiler checks. The drawing tests used Windows' software renderer. Installer SHA-256 `04D8B76DA81A4739AF59BF3CD4C335F3BD9A8C2ECCC2990D19F428883A1598A5`, copied to the game folder and not run.

Builds 1 and 2 were never run in the game. Build 1 changed only the ratio, build 2 changed it at every start. Both are in `archive` on the player's PC.
