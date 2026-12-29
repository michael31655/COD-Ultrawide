# Call of Duty 2 (2005) campaign: build 5

The installer is on the project's [releases page](https://github.com/michael31655/COD-Ultrawide/releases). It is not built by the project's `build.ps1` or `release.ps1`.

**Status, December 25, 2026:** build 1 was copied into the game folder but never applied. The first test was of the **unmodified** game: it crashed when the player applied 5120x1440 in the graphics options. **Build 3 is confirmed in game at 5120x1440:** the subtitles are centred and changing the graphics options no longer crashes. The game's log shows it loading the renderer twice in that run. Already with build 2, Moscow loaded from the config's resolution, the compass was round (270 x 270 pixels in a screenshot), text had its normal shape, and four checkpoints saved without errors. Not reported on separately: scopes, movies, a full playthrough.

**Build 5 gives movies their 4:3 shape with black sides. The player confirmed the intro movies in game on December 26, 2026.** The DLL had the same fault that hides the movies of the first two games. Whether they were hidden before is not known. See [Movies](#movies).

**Test for build 5:** click **Update patch**, start the game and press nothing. Activision, Infinity Ward and the intro should play in their 4:3 shape with black at both sides. Then load a mission, apply a graphics option and look at the subtitles once more.

**Build 4 changed only the installer and was never used on the game.** The list now shows single sizes, and a screen with another wide size gets its own line, marked "this screen". It has to be wider than 16:9 and at most 32:9. **Restore original** also puts the subtitles back, which build 3 did not do at 32:9: the game changed the number 653 to its limit of 640, and the installer took that for the player's own choice.

## Player test

1. Close the game. Put `COD2-Ultrawide-patcher.exe` in the Call of Duty 2 folder, open it, check that it shows the size of your screen and click **Apply patch**. The window says which resolution it set.
2. Start the campaign from Steam and load a mission. If the game offers **Safe Mode** or **optimal settings**, choose **No**.
3. Look:

| Look at | Right | Wrong |
| --- | --- | --- |
| Compass, bottom left | Round | Oval |
| World | Same height as before, more at the sides | Top and bottom cut off, or stretched |
| Subtitles | Near the middle | Far left, or missing |
| Scope, damage, fades | Cover the whole screen | The game is visible beside them |

4. **Last, after a checkpoint** (the player found no way to save by hand): in the graphics options, change a setting and apply it. This is what crashed before.

To undo, close the game, open the installer and click **Restore original**.

If something fails, the installer window shows whether the game kept the resolution, and `main\console.log` should hold the game's own start-up messages.

## Is editing the game's DLL the right approach?

**Yes for Call of Duty 2, together with a few lines in the game's config.** A separate mod would only be needed if the HUD turns out wrong.

| Option | Verdict |
| --- | --- |
| Config only | Sets 5120x1440 without the crash, but the game treats every wide screen as 16:9, so the picture stays stretched. |
| **Edit `gfx_d3d_x86_s.dll` and the config** | **Chosen.** The DLL is not packed or signed. The ratio, the detail distances and the cause of the crash are all in it. No extra code runs. |
| Proxy DLL | Would let us move HUD items, which plain edits cannot. It needs code running in the game, and its HUD hooks would be in the EXE, which is off limits here. |
| Menu mod | Not needed. The Video Mode list is built by the DLL from the display's own list, not from a menu file. |
| Edit `CoD2SP_s.exe` | Ruled out. It is packed with PECompact 2 and its loader has a Steam ownership check, so its code is not read or changed. |

## The crash in the unmodified game

Checked in the crash record and in the DLL's code:

- Applying graphics options runs `vid_restart`, which unloads the DLL and loads it again.
- The renderer's second thread is still waiting inside the old copy at that moment (function `0x10034350`, return address `0x100343D9`).
- The DLL asks for address `0x10000000`. It did not get it, and the new copy landed somewhere else. The thread woke up at the old address, where nothing was left: error `0xC0000005`.

Players have reported this crash since 2013, at ordinary resolutions too.

## What it changes

| In `gfx_d3d_x86_s.dll` | Place | Stock | At 32:9 |
| --- | --- | --- | --- |
| Picture ratio for Auto and Wide 16:9 | File `0x116F4` | 16:9 | 32:9 |
| Half angle that model detail is scaled against | File `0x19BF90` | 40 degrees | 59.2 degrees |
| Movies | Call at file `0x2F682`, 154 new bytes at `0x10B500` | Stretched | 4:3, black sides |
| Preferred load address | File `0x154` and the 38,464 places in the relocation table | `0x10000000` | `0x40000000` |

- **Ratio:** `R_SetVidAspect`, `0x10011670`, also derives the shape of one pixel from it. That is 0.5 at 5120x1440 in the stock game and 1.0 with the patch.
- **Detail:** with the ratio alone, distant models would vanish at half the 16:9 distance.
- **Load address:** the new address is normally free, so the DLL returns to the same place and the waiting thread finds its code again. The edit is the one Windows already makes in memory at every start, stored in the file. If the address is ever taken, Windows picks another, and the old crash could return.

| In `main\players\<profile>\config.cfg` | Set to |
| --- | --- |
| `r_mode` | The chosen size, if Windows lists it for the display or the desktop uses it |
| `r_displayRefresh` | Highest rate Windows lists for it |
| `r_fullscreen`, `r_aspectRatio` | `1`, `auto` |
| `cg_subtitlePosX` | The place 4:3 has: 369 or 373 at 21:9, 376 at 24:10, 568 at 32:10, 640 at 32:9 |
| `logfile` | `2`, so the game writes its own log |

- Every campaign profile is set. Nothing else in the file changes.
- Former values go to `COD-Ultrawide-COD2.txt`. Undo restores those lines only. Key binds and settings changed later are kept, and so is a resolution the player picked later.
- A full copy is saved as `config.cfg.before-ultrawide`.
- After a crash the game leaves a 4-byte file, `__CoD2SP_s`, and offers Safe Mode, which sets 640x480. The installer deletes that leftover.
- **No profile yet:** start the game once, create one, close the game and click **Set resolution**.

**What can overwrite the resolution:** Safe Mode, the "optimal settings" question and applying the graphics options. The installer then shows **Set resolution**.

**Multiplayer is not affected.** It has its own renderer, `gfx_d3d_mp_x86_s.dll`, and players report that it uses its own `config_mp.cfg`. Neither is opened.

## HUD

In game the compass is round and sits at the left edge at 5120x1440. The HUD is laid out by the EXE, so the rest is **inference**. The DLL hands the EXE the size, ratio and pixel shape (`0x10013300`), and the game's `ui/menudefinition.h` describes positions as edges of a 4:3 screen, a "viewable" area and full screen. The WSGF entry for the game says its edit of the same ratio number corrects menus, movies and HUD. cod2wide was tested at 5120x1440 and also moves the HUD to a centred 16:9 area, which suggests that without it HUD items sit at the far edges.

**If the HUD is wrong,** the DLL could still correct it. HUD pictures and text reach it as finished pixel positions, so added code could scale or move them. It cannot tell a compass from a full-screen effect except by picture name, so that would be a list of names and a larger mod.

## Subtitles

They sit at the far left at 32:9. That is the original layout, not the patch: `cg_subtitlePosX "120"` and `cg_subtitlePosY "400"` are the game's own values, in units of 1/480 of the screen height, counted from the left edge of the screen. In a 5120x1440 screenshot the text starts at pixel 360, which is 120 x 3. The block is about 365 units wide, so it is nearly centred at 4:3, left of the middle at 16:9 and far left at 32:9.

To put it where 4:3 has it, `cg_subtitlePosX` is 120 + (screen width in units - 640) / 2, or 653 at 32:9. Since build 4 the installer sets this from the chosen size, at most 640. The game limits it to 640, so at 32:9 the text sits 13 units left of that place, 39 pixels at 1440 lines. The player sees it as centred. A number changed later by the player or the game is left alone. If the player picks a narrower screen shape in the game, the number no longer fits: choose the matching size in the installer, or **Restore original**.

## Movies

The movies are 512 x 512 squares made for a 4:3 screen. The DLL copies each picture into the place the EXE names (`0x1002F510`, called at `0x1002F681` for drawing command 17). Two things are wrong with that on a wide screen:

- The copy happens at once, while pictures handed over earlier may still be waiting. If the game fills the wide screen with black first, as the first two games do, that black lands on top of the movie.
- The copy fills the whole place, so a full-screen movie is stretched.

The call now goes to `mod/movie.s`, placed in unused zeros behind the DLL's code. It draws the waiting pictures first (`0x1003AD10`), narrows the place to 4:3 around its middle and fills the rest with black. Places that are 4:3 already are left alone. Rebuild the bytes with `mod/movie.py`.

Not proven: which place the EXE names, and whether movies end early on a fast PC as in the first game. Both are decided in the EXE, which is not read.

## Borderless

Not included. Fullscreen has to work first. The window style is one number in the same DLL (`0xC80000` at `0x10012B16`), so it is possible. With display scaling above 100% it would also need a per-user DPI setting for the game, because the EXE does not handle scaling itself.

## Checked

- **Installer:** 118 checks on copies, 0 failed. All nine sizes, six screens' own sizes, four screens that are not supported, updates from builds 1 to 3, undo, several profiles, no profile, read-only and locked files, foreign files and every screen's text. No window was shown. It also refused to run beside a harmless process named `CoD2SP_s`.
- **Reload, with build 3:** 5 checks for each of 5 presets, 25 in total, 0 failed. With `0x10000000` occupied, the original landed at 5 different addresses in 5 loads and the patched file at `0x40000000` every time. The result equals Windows' own relocation of the original.
- **Renderer code:** 85 checks for each of nine sizes, 765 in total, 0 failed. The ratio, detail and movie functions ran in an emulator at the new address.

## Only the game can show

Seen so far: it starts with the edited DLL, 5120x1440 comes up from the config, `logfile` works, the graphics options no longer crash, and the compass and subtitles are right.

Still open: scopes, movies and a full playthrough.

## Sources

Read for research. No code was copied and nothing was downloaded.

| Source | What it adds |
| --- | --- |
| Steam threads [1](https://steamcommunity.com/app/2630/discussions/0/864978835704740327), [2](https://steamcommunity.com/app/2630/discussions/0/1471967615865553044), [3](https://steamcommunity.com/app/2630/discussions/0/3417683014658692198), [4](https://steamcommunity.com/app/2630/discussions/0/3146305075707473209/) | The same crash from 2013 to 2022. Editing `r_mode` in the config is the fix that worked most often. XP mode, administrator and DirectX 9 worked for some only. One player got a grey world after the config edit |
| [cod2wide](https://github.com/0xtRx/cod2wide) (MIT) | A `d3d9.dll` mod for ratio, HUD and detail. It applies its ratio again after each `vid_restart` |
| [CoD2x](https://github.com/eyza-cod2/CoD2x) (no license stated) | Replaces `mss32.dll`. Mainly multiplayer. Borderless is `r_fullscreen 0` at the desktop size |
| [WSGF](https://www.wsgf.org/dr/call-duty-2) (search summary only, the page refused access) | Stretched at 21:9 without an edit of the same number |
| Widescreen Fixer, Letlev Edition, PCGamingWiki (search summaries only) | Ratio and HUD tools for the same game |
| [WidescreenFixesPack](https://github.com/ThirteenAG/WidescreenFixesPack) (GPL-3.0) | Its page lists no fix for this game |

## Files

- `COD2-Ultrawide.cs`, `Settings.cs`, `Sizes.cs`, `build.ps1`: the installer. It uses a generated copy of `shared/Menu.cs`, and `shared/Backup.cs` as it is.
- `mod/movie.s`, `mod/movie.py`: the movie part.
- `test/installer.ps1 -Stock <original DLL> -Work <empty folder> [-Build1 <installer>] [-Build2 <installer>] [-Build3 <installer>]`: leaves `patched-0.bin` to `patched-8.bin` for the next two.
- `test/reload.cs`: compile with `csc /platform:x86`. Run with the original DLL and a patched copy.
- `test/renderer.py <original DLL> <patched copy> <width> <height>`: needs `pip install unicorn pefile`.
