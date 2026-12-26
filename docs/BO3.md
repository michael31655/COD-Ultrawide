# Black Ops III (2015) campaign handoff

**The first version was released on December 25, 2026.** The download is `BO3-Ultrawide-patcher.exe` on the [release page](https://github.com/michael31655/COD-Ultrawide/releases/latest). The current download is version 1.2. **Known bug: icons in the safehouse jump.** Version 1.3 should fix it and waits for a test in the game. The released versions are confirmed at 5120 x 1440 in the main menu, the safehouse and part of the first mission.

Last updated December 26, 2026, about 2 AM Eastern. This is the only page about this game's mod: the current state and next steps first, then how it works, what each build showed and what was ruled out.

| Section | What it answers |
| --- | --- |
| [Current state](#current-state) | What works, and what the player has seen |
| [Open points](#open-points) | What is left to do or confirm |
| [When the player reports a bug](#when-the-player-reports-a-bug) | The steps from report to new download |
| [Goal and limits](#goal-and-limits) | What the player wants, and what is off limits |
| [What the unmodded game does](#what-the-unmodded-game-does) | Which scenes stretch, and why |
| [How the mod works](#how-the-mod-works) | The rules for the camera, HUD, scenes, videos and pointer |
| [Every build](#every-build) | What was tried and how it ended |
| [What the tests taught](#what-the-tests-taught) | Mistakes not to repeat |
| [ReShade](#reshade) | How both run together |
| [Dropped routes](#dropped-routes) | The first DLL build and the Mod Tools |
| [Where everything is](#where-everything-is) | Source, builds, recordings and backups |
| [Checks](#checks) | What is still unchecked |

## Current state

- **The first version is released on GitHub**, at the player's request, before a full playthrough. The player starts the campaign after Black Ops II, takes notes and reports bugs. Fix them as they come.
- The player ran the first released version's picture code, the same as picture test 7, at 5120 x 1440 with **Field of View** at 120 in the game.
- **Confirmed by the player:** 3D picture, crosshair, HUD, menus, pause menu, no seam, no cut icons, the 16:9 scene before the first mission, and ally names.
- **Played so far:** main menu, safehouse and part of the first mission. No crash with any of the seven test builds.
- **In the player's game folder:** the installer of version 1.3, the mod file of version 1.2 until they click **Update mod**, and the player's own ReShade.
- **Version 1.3, December 26, not released:** new rule for floating icons, against the [jumping icons](#the-jumping-icons). Checked outside the game only.
- **Version 1.2, December 26:** no hotkeys, as the player asked, and a fix for menu backgrounds that narrowed for one frame when a menu opened. Released before its first start, as the player asked. It then ran in the menus and the safehouse without a crash.
- **Installer 1.1, December 25:** it sets Field of View to 120 and puts the old value back on **Remove mod**. The player confirmed it. See [Field of View from the installer](#field-of-view-from-the-installer).

## Open points

| | Point | State |
| --- | --- | --- |
| 0 | Icons in the safehouse jump | In every version up to 1.2. Version 1.3 is ready for a test in the game. See [the jumping icons](#the-jumping-icons). |
| 1 | Text scrolling on black at the start of the first mission was stretched in test 6 | The release has a rule for it. The scene did not play in the test 7 run, so nobody has seen the result. The player will watch for it. |
| 2 | In menus the pointer stays in the middle 16:9 part | Left as it is. All known buttons are there. It is worth changing only if a button cannot be reached. |
| 3 | Other missions, aiming, other screen sizes, saves and progress over a full campaign | Not checked |
| 4 | Nexus Mods | Not uploaded. Ask the player first. See the [checks](#checks). |
| 5 | No black bars while the player is in control | The player set this rule on December 26. The mod only sees the camera: it adds bars when the view cuts to 74 degrees or less, and not when it zooms step by step. A turret, vehicle or drone with such a view of its own could get bars by mistake. None has been seen yet. |

## When the player reports a bug

1. Ask where it happened. The released mod has no key to turn it off, so to compare, click **Remove mod** or use a recorder build.
2. While the game is closed, copy `COD-Ultrawide-BO3-layer.log` and, from a recorder build, any `COD-Ultrawide-BO3-frame-*` files from the game folder to a new folder in `archive`. The next start overwrites them. The player's Steam screenshots help too.
3. Read the log. `resting` means that reading the HUD positions took too long. Everything is then narrowed for 20 seconds, also the backgrounds. `found late` means that a write to the HUD buffer was missed, and the whole buffer is checked every time from then on.
4. If the cause is not clear, make a recorder build with `build.sh recorder`. It records frames by itself, writes `COD-Ultrawide-BO3-trace.csv` and has keys: F9 turns the fix off and on, F8 only its camera part, and F10 records a frame. Never release that build. In the recordings, `placed` means 1 full width, 2 icon, 3 video, 4 screen pixels, 5 ally name, 6 picture on black.
5. Add a case to `test/standin.c` that shows the problem, then fix it.
6. Run `build.sh`, `test/run.sh`, `build-installer.ps1` and `test/installer.ps1`.
7. Put the installer in the game folder while the game is closed. After the player has confirmed it and said yes, replace the download. Update this page.

**Back to the plain game:** close it, open `BO3-Ultrawide-patcher.exe`, and click **Remove mod**. It also puts **Field of View** back to the player's 80.

## Goal and limits

One mod of our own for the whole campaign at 32:9: mission HUD, all menus, main menu, safehouse and every other stretched scene. Saves and progress must work normally. The player turned down playing it stretched or with black bars around everything. For cutscenes they set this rule: "we should just have 16:9 cutscenes render in 16:9 and have black bars beside them when appropriate".

- Never disable, hide from or work around the game's protection. If a build sets it off, stop and say so.
- `BlackOps3.exe` is shared by the campaign, multiplayer and Zombies, so the mod would also load online. The player accepts the ban risk for themself and will not play this game online. State the risk plainly for everyone else.
- Do not name a mod file `dxgi.dll`. Do not change files while the game runs, and do not start or close it. Leave `dxgi.dll`, the other ReShade files, `reshade-shaders` and the save folders alone.
- Keep Treyarch's scripts and Mod Tools files out of the repository. Ask the player before any download.
- There will be no Steam Workshop version. Changes to the download and an upload to Nexus Mods each need the player's yes.

## What the unmodded game does

Measured from the player's screenshots at 5120 x 1440.

| Scene | Result |
| --- | --- |
| First mission, `cp_mi_eth_prologue`, 3D picture | Correct, with more view at the sides. A gun sight measured 284 x 268 pixels. |
| Safehouse, `cp_sh_mobile`, 3D picture | Stretched to twice its width. The same kind of sight measured 568 x 265 pixels. |
| Main menu, with its 3D character | Stretched to about twice its width |
| Menus, icons, prompts and the ammo counter, in every scene | Stretched to about twice their width |
| Text and shapes drawn by a script | Correct in both maps. A 40 x 40 box came out 120 x 120 pixels. |

The cause of the stretched scenes: the main menu and safehouse use a 16:9 camera on the whole picture, the first mission a 32:9 one. Why the game does that is not known. Other missions, other safehouses and the 88 MKV movies have not been checked.

## How the mod works

A `d3d11.dll` beside the EXE passes every call to Windows' own file. The game imports `D3D11CreateDevice` from `d3d11.dll` by name, so it loads ours first. The layer changes only what is drawn and how the pointer is shown. It does not read or change the game's code, stored values or files, so saves should not be affected. It does nothing on a 16:9 screen.

**3D picture.** The game leaves out what its own view cannot see, so a view that is only widened has gaps at the sides. The game's **Field of View** at 120 makes its 16:9 view 113.7 degrees wide, about as wide as a normal 32:9 view. The layer keeps that width and takes a normal height out of it.

- Cameras are in constant buffers of 3024 bytes (offsets 0 and 128) and 240 bytes (offsets 0 and 64). Values under 0.15 belong to blur steps and are left alone.
- `x` is the camera's sideways scale at 16:9. A bigger number is a narrower view. Setting 120 is `x` = 0.653. `HIP` is 0.6596 at 32:9.

| Game camera | What is shown |
| --- | --- |
| `x` up to `HIP` | The game's width, 1% inside its edges, with the height cropped. Setting 120 looks like about 74. |
| `x` between `HIP` and twice `HIP` | Held at `HIP`, so the view does not jump while the game zooms |
| `x` above that: menus and aiming | Widened. Objects can be missing at the sides. |
| Already 32:9, as in missions | Same rules, so 120 does not become far too wide |

**Scenes with a 16:9 camera of their own**, such as the one before the first mission, keep their 16:9 picture with black sides (`box_or_not`, `box_picture`). A scene is recognised when the view cuts to a narrower camera with no menu open. A gun zoom changes step by step and does not count.

**HUD and menus.** The finished 3D picture is put on the screen by one opaque full-screen step. Everything drawn onto the screen after it is HUD or menu. All of it is made of rectangles in one vertex buffer, 4 corners of 32 bytes each, on a sheet of 1920 x 1080 or in real screen pixels.

| HUD step | How it is recognised | What happens |
| --- | --- | --- |
| Background, fade, tint | Reaches from edge to edge, also while it moves or grows | Full width. Narrowed if the game shows it only through a small window. |
| Video | Three single-colour textures, or one uncompressed 16:9 picture, with no menu open | 16:9 with black sides |
| Picture on solid black, as in the text scene of the first mission | Fewer than 60 HUD steps, and a black layer behind it. Also large pictures after 30 frames with 5 or more full-width parts in a mission. | 16:9 with black sides. **Not confirmed in the game.** |
| Floating icon with its label | Tidy sizes at positions with an odd fraction. The parts of an icon keep exactly the same distances to each other, and the mod remembers them. One step can hold the symbols of several icons. Not while a menu is open. | Normal shape, moved onto its target |
| Ally name | In screen pixels, in the colour 94 D6 DE | Moved with the camera, so it stays above the head |
| Crosshair, script text | In screen pixels | Left alone |
| Everything else | | Narrowed around the centre |

The first two rules and the icons are in `hud.h`, the rest in `layer.c`.

**Reading the positions.** The layer gives the game a copy of the 17.5 MB HUD buffer to write into and passes the changed parts on. The game writes it in order from the start, so only the part around the last write is checked, and the whole buffer once a frame. This took 0.2 to 1.0 ms a frame in the game. If it takes more than 4 ms a frame for 200 frames, it rests for 20 seconds, and everything is narrowed meanwhile.

**Pointer.** The game's clicks are not changed. While the HUD or a menu is narrowed, the normal pointer is hidden, and the layer draws an arrow where a click really lands. This puts a message handler of ours in front of the game window's own, through a normal Windows function. The arrow hides after 3 seconds without movement.

### Field of View from the installer

The game keeps the setting as one text line in `players/config.ini`: `FOV = "80" // 65 to 120`. The file has no checksum, is not in Steam Cloud and holds no progress. Changing the number in a copy gave exactly the file that the game itself wrote after the player chose 120.

- **Install mod** and **Update mod** write the old value to `COD-Ultrawide-BO3-FOV.txt` in the game folder and set 120. An update keeps the first old value.
- **Remove mod** puts the old value back and deletes that file. If the player has chosen another value since, that one stays.
- If the setting is not 120 while the mod is installed, the button says **Set view to 120**.
- If the game was never started, the file does not exist yet. The window then says to start the game once and reopen the installer. A read-only or unknown file is left alone, and the mod still installs.

**Keys and files.** The released mod has no keys. The player asked for that on December 26, 2026. Every session writes a short `COD-Ultrawide-BO3-layer.log`. The recorder build also records frames and writes a trace. See [when the player reports a bug](#when-the-player-reports-a-bug).

## Every build

| Build | How it ended |
| --- | --- |
| DLL value change, December 24 | **Crashed, dropped.** `hid.dll` changed one stored 16:9 value at `0x02F28C90`, 3 seconds after loading. The game closed about 25 seconds later, after the intro movies, with exit code `0xC0000005`. The next run without the mod was normal. The game's protection is the likely cause, not a proven one: the loading method or a wrong value are also possible. [Notes](../experiments/BO3-DLL-test/README.md). |
| Mod Tools test 1, December 25 | **Loaded in the campaign** from a plain folder, without the Workshop and without a crash. Fixed nothing. Gave the readings above. [Notes](../experiments/BO3-mod-test/README.md). |
| Mod Tools test 2, December 25 | **Stopped with an error when loading a mission.** Our script called `PrintLn`, which only works in developer mode. Our mistake, not the game's. |
| Mod Tools test 3, December 25 | The call was removed and the build now rejects such calls. **Never run**, because the route was dropped. |
| Direct3D 11 layer, picture test 1, December 25 | **Accepted by the game.** Squeeze correct, clicks out of line, 11 frames recorded. [Notes](../experiments/BO3-D3D11-test/README.md). |
| Direct3D 11 layer, picture test 2, December 25 | **Works in the main menu and safehouse.** Full width, normal shapes, no bars. Objects are missing at the sides. [Notes](../experiments/BO3-D3D11-test/README.md). |
| Direct3D 11 layer, picture test 3, December 25 | **The 3D picture works in the main menu, safehouse and first mission.** Nothing vanished at the sides at Field of View 120, and the player noticed no slowdown. HUD problems: see below. |
| Direct3D 11 layer, picture test 4, December 25 | Crosshair fixed. Seams, cut icons and open sides remained, because reading the HUD positions switched itself off after 24 seconds. |
| Direct3D 11 layer, picture test 5, December 25 | HUD reading stayed on. Menus full width and icons on target in the recordings. Left: icons cut near the edges, a light seam, and short distortion at the edges while turning. |
| Direct3D 11 layer, picture test 6, December 25 | **Seam, cut icons, menu lag, flicker and the half-loaded scene are fixed**, confirmed by the player. Left: one stretched text cutscene, and ally names that drift. |
| Direct3D 11 layer, picture test 7, December 25 | **Ally names stay on target**, confirmed by the player. ReShade ran next to it in a mission. The text scene on black did not play in this run. A menu background was narrowed for one frame when the menu opened. |
| **First released version**, December 25 | Same picture code as picture test 7. The automatic recorder, trace file, F8 key and test texts are out. F9 and F10 stay. |
| **Installer 1.1**, December 25 | Same mod file. The installer now sets Field of View and restores it. Confirmed by the player. |
| **Version 1.2**, December 26 | F9 and F10 are out. The rule for a picture on black works only in missions and after three frames in a row, which should end the one-frame flicker of menu backgrounds. Released without a start in the game. |
| **Version 1.3**, December 26, not released | New rule for floating icons, against the jumping in the safehouse. |

## The jumping icons

The player reported on December 26 that icons in the safehouse "jump and glitch around the screen a bit", in all tests. Two web searches found no report about the unmodded game. Real safehouse recordings showed two faults in our rule:

1. **Several symbols in one step.** Rooms away from the middle of the view shrink to one square symbol, and the game draws the symbols of several rooms together. In a recording from test 5 there were four. The old rule did not see them as icons and narrowed them with the HUD, so they were off target and jumped when a room opened or shrank.
2. **Neighbours mixed up.** The old rule joined parts that were close and had the same fraction of y. Two icons near each other could match for a frame, and one was then drawn in the other's place.

Version 1.3 gives every symbol its own target, and knows an icon by the exact distances between its parts. Its source goes on GitHub together with its installer, so the source there is still version 1.2. A new test, `icons.c`, moves icons like a turning camera. With the old rule almost every frame had a part out of place, with the new one at most 0.11%, at the highest speed. In the stand-in, two symbols in one step land on their targets, and the old build fails that case.

## What the tests taught

- **Test 1:** squeezing the whole picture gives black bars, and clicks land where the stretched buttons were.
- **Test 2:** widening the camera alone leaves objects missing at the sides. That is why Field of View has to be at 120.
- **Test 3:** the HUD cannot be narrowed as one piece. Backgrounds then end in a visible line, the world shows beside cutscenes, icons are cut off and the crosshair is squished.
- **Test 4:** checking the whole HUD buffer after every write is too slow. The reader passed its own limit after 24 seconds and switched itself off, so most of the fixes stopped working.
- **Test 5:** moving the drawing area cuts icons off at its edge. Icons are now drawn from a copy of their corners. Showing 6% more than the game prepares made the edges flicker while turning.
- **Test 6:** ally names drifted because of our camera change, not by design. The world moved 2.02 times further from the middle in that mission, but the name stayed where the game had put it. In the player's screenshot the name was 140 from the middle and Hendricks 283. A web search found nothing about the unmodded game.
- **Test 7:** a menu looks like a picture on black for its first frame, so its background was narrowed for one frame. Fixed in version 1.2.
- **Unexplained:** the first corner of each ally name arrives as 0, 0 in our copy. It is repaired for names.

## ReShade

**Both work together when ReShade's file is named `dxgi.dll`.** The player installed ReShade 6.9.1 that way on December 25, 2026 and said "it works fine". It ran next to picture test 6 in the menus or safehouse, and next to picture test 7 in the first mission. The game closed normally both times.

- ReShade can also be installed as `d3d11.dll`, the name our mod needs. Only one of them can be there. One report from about 2016 says that only this name worked in this game. That was not the case here.
- The installer only replaces or removes a `d3d11.dll` that carries our tag. For any other file it stops and says what to do. Installing, removing and the window text are tested in this state.
- A player who installs ReShade as `d3d11.dll` after our mod replaces our file.

## Dropped routes

**First DLL build, crashed.** Notes and the crash details are in [experiments/BO3-DLL-test](../experiments/BO3-DLL-test/README.md). Do not use it.

**Mod Tools and the Steam Workshop, dropped by the player.** It would not solve everything, the main menu included, and they do not want a full playthrough lost because it will not save. Do not offer it again.

**Readings from Mod Tools test 1**

| Reading | Safehouse, stretched | First mission, correct |
| --- | --- | --- |
| Picture shape (`ViewAspect`) | 1.7778 | 1.7778 |
| Field of view | 64.306 | 64.306 |
| Extra cameras | 0 | 0 |

So these three readings do not explain the difference, and `ViewAspect` says 16:9 even where the picture is correct. The main menu gave no readings, because campaign scripts do not run there. Picture test 1 later showed that the stretched scenes use a 16:9 camera on the whole picture. Why the game does that in some scenes is not known.

**Saves with a Mod Tools mod.** The mod had its own save folder, `players/mods/cod_ultrawide_test`, now in the archive.

- The checkpoint did save there. After test 1 it held the first mission at `skipto_nrc_knocking`, with score and weapon.
- The player statistics file looked almost empty: 10 bytes in use, against 26 in the normal one. Counters that rose in normal play stayed at zero.
- That fits a [report that the game turns campaign progression off while a mod is loaded](https://steamcommunity.com/sharedfiles/filedetails/?id=3849441429), and a [template](https://github.com/Darkstar6423/Black-ops-3-Moddable-Campaign-Template) that says it repairs that system. **Still unproven:** no mission was finished with the mod on, and the meaning of each counter is not known.

### Learned from the Mod Tools

- They are Steam app 455130, in their own folder, `Call of Duty Black Ops III 455130`.
- The official linker stops with `Lua not supported`. The HUD and menus are Lua files, and their source is not included.
- Scripts have no documented way to write a file. The game's `logfile` setting was turned on in test 2, but the error came first, so it is untested.
- The main menu and safehouse both load `_multi_extracam.csc`. Test 1 counted no extra cameras, so this is a weak lead.
- The [licence](https://store.steampowered.com/eula/455130_eula_0) allows sharing mods only free of charge and bars reverse engineering of the tools. Our own layer uses no Mod Tools files.

## Leads, not tested

From web research on December 25, 2026.

- **ReShade add-ons.** The [add-on interface](https://raw.githubusercontent.com/crosire/reshade/main/REFERENCE.md) can intercept and replace drawing steps, but needs the build with full add-on support. A fallback if our own layer ever fails.
- **3DMigoto.** [This tool](https://github.com/bo3b/3Dmigoto) recentered another game's HUD with shader patches, which suggests that HUD steps can be separated.
- **No published layer of this kind** was found for this game.
- **Checks in the game.** It reportedly checks itself in many places. In a related game, failed checks caused delayed crashes like ours, but only code was checked there, not stored data.
- **Lua.** The [template](https://github.com/Darkstar6423/Black-ops-3-Moddable-Campaign-Template) changes the mission HUD by wrapping `LUI.createMenu.T7Hud_CP`. A [splitscreen mod](https://github.com/Felix-tar/Black-Ops-3-Splitscreen-and-tournament-mod) changes the front end through `core_frontend_patch_require.lua`. Both need L3akMod, an unofficial add-on that replaces `libtiff64r.dll` in the Mod Tools. The one scaling call seen, `setScale`, takes a single value, so correcting only the width is unproven.
- **Game settings.** A public Black Ops II list has `r_aspectRatio`, but its name was not found among the settings in our crash dump. `r_extracam_custom_aspectratio` is there and is normally -1. The first mission's script changes it for a security camera. Neither was tried.
- **Ruled out:** a custom client with an ultrawide option exists, but it removes ownership checks.

## Where everything is

The `archive` and `bin` folders exist only on the player's PC. They hold builds, recordings and a save, and stay off GitHub.

| Item | Place |
| --- | --- |
| Released installer | `games/BO3/BO3-Ultrawide-patcher.exe`, version 1.2, SHA-256 `9E071B8C...`. The mod file inside is `DAF42E1F...`. |
| Version 1.3, not released | `experiments/BO3-D3D11-test/bin`, SHA-256 `3CD40C51...`, mod file `2452B996...` |
| Source of version 1.2 | `experiments/BO3-D3D11-test/archive/release-3`, with the log of its first run |
| Version 1.1 | `9B5F0608...`, mod file `69017FA6...`, with its source in `experiments/BO3-D3D11-test/archive/release-2` |
| First release | `5FBA9EE8...`, with its source in `experiments/BO3-D3D11-test/archive/release-1` |
| Source and tests | [experiments/BO3-D3D11-test](../experiments/BO3-D3D11-test/README.md) |
| Picture tests 1 to 7 | `experiments/BO3-D3D11-test/archive/test1` to `test7`: source, both files, and recordings and logs in `first-run`. Test 6 also has a `second-run`. |
| Mod Tools tests | `experiments/BO3-mod-test`. What was taken out of the game is in its `archive`. |
| Dropped DLL build | `experiments/BO3-DLL-test`, installer in `archive`, SHA-256 `2FF5AA21...`. Its crash log is `COD-Ultrawide-BO3.log` in the game folder. |
| Game folder | `steamapps\common\Call of Duty Black Ops III` in the Steam library |
| Player's screenshots | `userdata\<account number>\760\remote\311210\screenshots` in the Steam folder |
| Saves | `players` in the game folder. The copy `players - backup 2026-12-25` was made before the first Mod Tools test. |

## Checks

The player asked for the release before the open points were done. They will report bugs during their playthrough.

- [ ] The fix works in the menus, the safehouses and all missions, in a full playthrough.
- [ ] Saves and progress work normally.
- [ ] Other 32:9 resolutions work, and 16:9 is left alone.
- [x] The shared installer adds and removes only our file, and refuses if another mod already uses that name. This includes a clear message in the window.
- [x] A mission played with ReShade as `dxgi.dll` next to our layer. For ReShade as `d3d11.dll` the installer says what to do.
- [x] The ban risk is stated plainly, with advice to remove the mod before multiplayer or Zombies.
- [ ] Read the [Nexus file rules](https://help.nexusmods.com/article/28-file-submission-guidelines) again. New tag rules for AI-made content start on January 2, 2027.
- [ ] Confirm in a browser that Nexus has a Black Ops III page. The automatic check was refused.
- [x] The player says yes to GitHub. Nexus Mods needs its own yes.

## Steam baseline

| Property | Observed value |
| --- | --- |
| Steam app / build | 311210 / 24784313 |
| Executable | `BlackOps3.exe`, 106,059,256 bytes |
| Authenticode | Valid at inspection |
| SHA-256 | `51CA63BBC660E0826943C60DA67606F6BCB4B3B519528B5E0548C68C9423A323` |

Steam reported all download and staging bytes complete. The installation had one game executable plus a crash uploader, with no separate campaign EXE. Treat the binary as shared across modes. The video directory contained 88 MKV files.

## Comparing screenshots

[compare_view.py](../shared/compare_view.py) checks from two screenshots whether the 3D view keeps its shape and only gains scenery at the sides.

1. In the solo campaign, stand still and capture a detailed scene at 2560 x 1440 and at 5120 x 1440. Keep the same aim, field of view and zoom, and use full frames.
2. With Python, NumPy and Pillow installed, run this in the project folder:

```powershell
python shared/compare_view.py reference.png wide.png
```

3. If both scales are near 1 and the sides show more scenery, the view is likely right. If X is near 2 and Y near 1, it is probably stretched. If both grow, check for lost height.

The tool leaves out much of the HUD and cannot judge menus or movies. For the HUD, measure something round, such as a scope: its width and height must match.
