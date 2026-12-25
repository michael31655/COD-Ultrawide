# Call of Duty: WWII (2017) campaign at 32:9

**Being checked. It may not need a fix.** On December 25, 2026 the player checked it at 5120 x 1440 without a mod. The settings have no 32:9 option, but there were no black bars in the game and the picture did not look stretched. It may adapt automatically. The findings below are from before that check. They come from files and public reports.

## Findings

| Question | Finding | How sure |
| --- | --- | --- |
| Picture shape | Probably right without a mod. Gameplay fills the width in stills from a [32:9 campaign video](https://www.youtube.com/watch?v=h_0JcYXpt_I). | Small stills. The video does not show whether a mod was used. |
| HUD | In the same stills it sits in the corners and does not look stretched. A [player in December 2017](https://steamcommunity.com/app/476600/discussions/0/1479857071256870690/) said it was off-center. | Conflicting |
| Movies | One still shows a cutscene in its 16:9 shape with black side bars. All full-size movies in the folder are 1920 x 1080. | One still |
| Menus | One player in November 2017 reported black bars. | One report |
| Field of view | Limited on wide screens. The official specs give 70 above 21:9 and 95 at 16:9. Players in 2017 reported 70 to 80. | Good, but from 2017 |

The field of view limit is the most likely fault. No report of a patch removing it was found.

## Files

Steam app 476600, build 22081346. `s2_sp64_ship.exe` is 24,392,176 bytes, version 2.0.0.1, time stamp `0x6963A4A1` (January 11, 2026), image size `0x0F59EE00`, base `0x140000000`, SHA-256 `733A82C79B332F2A0470FBEE4A2B14238EF83E6AFE6413F27455216A9DB7B12B`. Its signature is valid.

- **Encrypted on disk:** `.text` and almost all of `.rdata` and `.data`. The file holds no 16:9 value and no readable setting names. [PCGamingWiki](https://www.pcgamingwiki.com/wiki/Call_of_Duty:_WWII) lists Arxan. An EXE edit is not practical.
- **DLL name:** the EXE imports `HID.DLL` directly (12 functions), as Advanced Warfare does, so the `hid.dll` method could be adapted. `dxgi.dll` is also imported but stays reserved.
- **Not known:** whether one 16:9 value exists after unpacking, whether changing it would help, and where the field of view limit is kept.
- **Multiplayer:** a separate Steam app, 476620. Only its shared data is installed. The campaign has its own EXE, but both use this folder.
- **Settings:** `players2/user_config.cfg` is plain text and holds `cg_fov`, `r_aspectRatio`, `r_mode`, `vid_width` and `vid_height`. The saved values were from an older 2560 x 1440 setup: `cg_fov "90"`, `r_aspectRatio "auto"`. `system_config.cfg` is not readable.

## Policy

[Activision's policy for this game](https://support.activision.com/call-of-duty--wwii/articles/call-of-duty-wwii-security-enforcement-policy), dated September 27, 2019, bars software that modifies game data on disk or in memory. A first offense brings a permanent online suspension and an account wipe. It does not mention the campaign or offline play. A separate campaign EXE lowers the risk of a mod loading online but does not remove the policy risk.

## Next steps

1. Player starts the campaign without a mod at 5120 x 1440 with the aspect ratio on Auto. Note the highest field of view the slider allows. Take screenshots of a mission with the HUD, the main menu and a cutscene.
2. If the picture and HUD are right, no ratio mod is needed.
3. If only the field of view is too narrow, try `cg_fov` in `user_config.cfg` first, on a backed-up copy. One player in 2018 said the campaign could go past the limit but did not say how. Editing the multiplayer config did not work for another player.
4. If the picture or HUD is wrong, discuss a `hid.dll` test build with the player, including the policy risk.
