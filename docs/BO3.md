# Black Ops III (2015) campaign handoff

**Start with [BO3-RESUME.md](BO3-RESUME.md): test 4 has run, and its open problems and next steps are there.**

**Being worked on. No finished fix exists yet and there is no download.** Written on the evening of December 25, 2026, so that someone with no context can pick it up. Keep it up to date with every build.

## Goal

One mod of our own for the whole campaign at 32:9 (5120 x 1440): mission HUD, all menus, main menu, safehouse and every other stretched scene. Saves and progress must work normally. The player turned down playing it stretched or with black bars, and wants this game working before going on with Black Ops II.

When it is ready it goes on GitHub and Nexus Mods, both with our shared installer. There will be no Steam Workshop version. **Publish nothing until the player says so.**

## Limits

- Never disable, hide from or work around the game's protection. If a build sets it off, stop and say so.
- `BlackOps3.exe` is shared by the campaign, multiplayer and Zombies, so any mod is also loaded online. The player accepts the ban risk for their own tests and will not play this game online. State the risk plainly for everyone else.
- Do not name a mod file `dxgi.dll`.
- Do not change files while the game runs, and do not start or close it.
- Keep Treyarch's scripts and Mod Tools files out of the repository.
- Ask the player before any download.

## What stretches

Measured from the player's screenshots at 5120 x 1440, without a fix.

| Scene | Result |
| --- | --- |
| First mission, `cp_mi_eth_prologue`, 3D picture | Correct, with more view at the sides. A gun sight measured 284 x 268 pixels. |
| Safehouse, `cp_sh_mobile`, 3D picture | Stretched to twice its width. The same kind of sight measured 568 x 265 pixels. |
| Main menu, with its 3D character | Stretched to about twice its width |
| Menus, icons, prompts and the ammo counter, in every scene | Stretched to about twice their width |
| Text and shapes drawn by a script | Correct in both maps. A 40 x 40 box came out 120 x 120 pixels. |

Other missions, other safehouses, cutscenes and the 88 MKV movies have not been checked.

**Readings from test 1**

| Reading | Safehouse, stretched | First mission, correct |
| --- | --- | --- |
| Picture shape (`ViewAspect`) | 1.7778 | 1.7778 |
| Field of view | 64.306 | 64.306 |
| Extra cameras | 0 | 0 |

So these three readings do not explain the difference, and `ViewAspect` says 16:9 even where the picture is correct. The main menu gave no readings, because campaign scripts do not run there. Picture test 1 later showed that the stretched scenes use a 16:9 camera on the whole picture. Why the game does that in some scenes is not known.

## What was tried

| Build | How it ended |
| --- | --- |
| DLL value change, December 24 | **Crashed, dropped.** `hid.dll` changed one stored 16:9 value at `0x02F28C90`, 3 seconds after loading. The game closed about 25 seconds later, after the intro movies, with exit code `0xC0000005`. The next run without the mod was normal. The game's protection is the likely cause, not a proven one: the loading method or a wrong value are also possible. [Notes](../experiments/BO3-DLL-test/README.md). |
| Mod Tools test 1, December 25 | **Loaded in the campaign** from a plain folder, without the Workshop and without a crash. Fixed nothing. Gave the readings above. [Notes](../experiments/BO3-mod-test/README.md). |
| Mod Tools test 2, December 25 | **Stopped with an error when loading a mission.** Our script called `PrintLn`, which only works in developer mode. Our mistake, not the game's. |
| Mod Tools test 3, December 25 | The call was removed and the build now rejects such calls. **Never run**, because the route was dropped. |
| Direct3D 11 layer, picture test 1, December 25 | **Accepted by the game.** Squeeze correct, clicks out of line, 11 frames recorded. [Notes](../experiments/BO3-D3D11-test/README.md). |
| Direct3D 11 layer, picture test 2, December 25 | **Works in the main menu and safehouse.** Full width, normal shapes, no bars. Objects are missing at the sides. [Notes](../experiments/BO3-D3D11-test/README.md). |
| Direct3D 11 layer, picture test 3, December 25 | **The 3D picture works in the main menu, safehouse and first mission.** Nothing vanished at the sides at Field of View 120, and the player noticed no slowdown. HUD problems: see below. |
| Direct3D 11 layer, picture test 4, December 25 | **Current. Ran in the game.** The crosshair is right. The HUD seam, menu and cutscene sides and the pause menu are still wrong. See [where to pick up](BO3-RESUME.md). |

**Why the player dropped the Workshop route:** it would not solve everything, the main menu included, and they do not want a full playthrough lost because it will not save. The Mod Tools stay useful for learning how the game works.

**Saves with a Mod Tools mod.** The mod had its own save folder, `players/mods/cod_ultrawide_test`, now in the archive.

- The checkpoint did save there. After test 1 it held the first mission at `skipto_nrc_knocking`, with score and weapon.
- The player statistics file looked almost empty: 10 bytes in use, against 26 in the normal one. Counters that rose in normal play stayed at zero.
- That fits a [report that the game turns campaign progression off while a mod is loaded](https://steamcommunity.com/sharedfiles/filedetails/?id=3849441429), and a [template](https://github.com/Darkstar6423/Black-ops-3-Moddable-Campaign-Template) that says it repairs that system. **Still unproven:** no mission was finished with the mod on, and the meaning of each counter is not known.

## Current plan: a Direct3D 11 layer

A `d3d11.dll` beside the EXE passes every call to Windows' own file. It changes only what is drawn and, since test 2, how the pointer is shown. It does not read or write the game's code, stored values or files, so saves should not be affected. The game imports `D3D11CreateDevice` from `d3d11.dll` by name.

**Picture test 1 ran on December 25, 2026, 7:44 to 7:48 PM.** The game accepted the layer and closed normally. F9 gave normal proportions with black sides. Mouse clicks still landed where the stretched buttons were. F10 saved 11 frames, kept in `experiments/BO3-D3D11-test/archive/test1/first-run`.

**What the 11 frames show**

| Finding | Detail |
| --- | --- |
| Two scenes only | Frames 1 to 7 are the main menu. Frames 8 to 11 are one level, probably the safehouse: stretched, and it draws several screens inside the room. Not proven, because the recordings had no picture. |
| The camera is 16:9 in both | Shape 1.7778, drawn onto a 5120 x 1440 picture. That is exactly what stretches the 3D scene to twice its width. |
| No mission frame | A mission that looks right should show 3.5556. This follows from the screenshots and has not been recorded. |
| Where the cameras are | Constant buffers of 3024 bytes (offsets 0 and 128) and 240 bytes (offsets 0 and 64) |
| False matches | The 3.5556 rows with scale 0.0125 come with the blur steps and are not cameras. |
| HUD and menus can be separated | In every frame the finished 3D picture is put on the final picture by one opaque full-screen step. All steps onto it after that are HUD or menu: 19 in the level, 124 in the main menu. |
| Panels inside the 3D scene | Drawn first into a 3072 x 1680 texture. The layer leaves that texture alone. |

**Picture test 2** is built on this. F9 turns the fix on and off, F8 only its camera part.

1. A 16:9 camera gets the real picture's shape before it reaches the graphics card. A camera that already has that shape is left alone, so no scene list is needed.
2. HUD and menu steps are narrowed around the centre.
3. The mouse: the game's clicks are not changed. While the HUD or a menu is narrowed, the normal pointer is hidden and the layer draws an arrow where a click really lands. This puts a message handler of ours in front of the game window's own, through a normal Windows function.
4. F10 also saves a half-size picture and the raw camera data, so scenes can be told apart.

**Picture test 2 ran on December 25, 2026, 7:56 to 7:58 PM.** The log shows the fix on from the intro movies until the game closed, and four Steam screenshots were taken in that time: one of the main menu, three in the safehouse. The files are in `experiments/BO3-D3D11-test/archive/test2/first-run`.

- Main menu and safehouse fill the screen with normal shapes and no bars. Menus, icons and the drawn arrow look right.
- In the safehouse, objects near the left and right edges are missing until the player turns towards them. The game leaves out what its own 16:9 view cannot see.
- In the main menu, the dark tint behind the buttons covers only the middle part, so its edges are faintly visible.
- No mission was entered. Whether the unmodified game also drops objects in missions is not known.

**Picture test 3: use the game's own Field of View setting.** Its settings file allows 65 to 120 and describes the number as the width of a 16:9 view. The player had 80. A 16:9 view at 120 is about as wide as a 32:9 view at 80, so the game then draws everything the wide screen needs. The layer keeps that width and takes a normal height out of it.

`x` below is the camera's sideways scale at 16:9. A bigger number is a narrower view. `HIP` is 0.614 at 32:9, the view that test 2 showed at setting 80.

| Game camera | What the layer shows |
| --- | --- |
| `x` up to `HIP`, about setting 117 and higher | Same width as the game, height cropped. Nothing should be missing at the sides. |
| `x` between `HIP` and twice `HIP` | Held at `HIP`, so the view does not jump while the game zooms. Some objects can be missing. |
| `x` above that: menus, aiming, scenes with a view of their own | Widened as in test 2. Objects can be missing at the sides. |
| Camera already 32:9, expected in missions | Same rule, so setting 120 does not become far too wide there |

The fix now starts on. The layer also records by itself: 12 seconds and 42 seconds after each loading screen, up to 10 times a session. Each recording now has a `.hud` file with the data of every HUD step.

**Picture test 3 ran on December 25, 2026, from 8:04 PM.** No crash through the safehouse and into the first mission. The player took nine Steam screenshots, and the layer made six recordings.

| Finding | Detail |
| --- | --- |
| Sides | The player saw nothing vanish at setting 120, and it did not feel slower. Frame times were not measured. |
| Mission camera | Shape 3.5556 in the first mission, 1.7778 in the main menu and safehouse. Setting 120 reads as 113.7 in the camera, and the layer shows it like 78.3 in both. |
| Scripted scenes | The log shows cameras between 36 and 62 in some scenes. These were only widened. |
| Visible lines at the sides | Full-width HUD layers, such as tints, were narrowed with the rest, so their edges showed. |
| World visible beside a cutscene | Same cause. The first mission's opening text runs over a black layer that hides the loading level. Narrowed, it left the sides open. |
| Icons cut off | Icons that follow something in the world were narrowed with the HUD and cut at its edge. |
| Narrow crosshair | It measured 44 by 100 pixels between its outer marks. The game has a second 2D setup that counts real screen pixels and has the right shape already. The crosshair very likely uses it, but no recording has a crosshair in it yet. |

**How the HUD is built.** All HUD steps are rectangles in one vertex buffer, 4 corners of 32 bytes each. The 3024-byte constant buffer holds the 2D setup at offset 128: either a sheet of 1920 x 1080 or real screen pixels.

**Picture test 4** gives each HUD step its own place. The rules are in `experiments/BO3-D3D11-test/hud.h` and were checked against the six recordings with `test/hud_check.c`.

| HUD step | How it is recognised | What happens |
| --- | --- | --- |
| Cover: fade, tint, background | Reaches from the left edge to the right edge | Stays full width |
| Video | A cover that reads three single-colour textures, one 16:9 and two half its size | Keeps 16:9, black at the sides. **No video has been recorded, so this is a guess about how the game draws them.** |
| Crosshair and script text | Drawn with the screen-pixel setup | Left alone |
| Floating icon with its label | Tidy sizes at positions with an odd fraction. All parts of one icon share the fraction of y. | Normal shape, moved onto its target. If the target is outside our view but inside the game's, the icon waits at the edge. |
| Everything else | | Narrowed around the centre, as before |

Some menu buttons look like floating icons to this rule, so icons are only handled while the mouse cursor is hidden. The drawn arrow now disappears after 3 seconds without movement, because it stayed on screen during a cutscene.

**Reading the positions.** The layer gives the game a copy of the HUD vertex buffer to write into, then passes the changed pages on to the real one. This stays within Direct3D's own buffers. It costs about 5 to 10 microseconds per write in a separate measurement. If it takes more than 3 ms a frame for 60 frames, it switches itself off, and the HUD is placed as in test 3.

**Open questions for test 4**

- Are the lines gone, and does the world stay hidden behind covers and videos?
- Do floating icons sit on their targets, in the safehouse and in a mission? Icons whose size changes with distance may not be recognised.
- Is the crosshair right?
- Do intro movies and loading screens look right?
- Aiming, and scenes with a view of their own, can still lose objects at the sides.
- Does it work together with the Steam overlay?

## Working next to ReShade

The player asked about this on December 25, 2026. Nothing has been tested with ReShade yet.

- ReShade usually installs as `dxgi.dll`, which does not clash with our `d3d11.dll`. It can also be installed as `d3d11.dll`, which does. **In this game that may be common:** the one report found, from about 2016, says `dxgi.dll` crashed and `d3d11.dll` worked.
- **The installer already protects it.** It only replaces or removes a `d3d11.dll` that carries our tag. For any other file it stops with "Another mod is using d3d11.dll in this folder. Move that file, then reopen the installer." Tests cover a refused install and a refused removal, both leaving the file unchanged. The installer window in this state has no test yet.
- **For a later build:** name ReShade in that message and say what to do. Possible ways for both to work are renaming ReShade's file, or letting our layer load a renamed ReShade file and pass calls through it. Neither has been tried. Do not advise `dxgi.dll` before it has been checked in this game.
- Players who install ReShade as `d3d11.dll` after our mod could replace our file. The release text should mention it.

## Leads, not tested

From web research on December 25, 2026.

- **ReShade.** Its [add-on interface](https://raw.githubusercontent.com/crosire/reshade/main/REFERENCE.md) can intercept and replace drawing steps, but needs the build with full add-on support. A fallback if our own layer fails.
- **3DMigoto.** [This tool](https://github.com/bo3b/3Dmigoto) recentered another game's HUD with shader patches, which suggests that HUD steps can be separated.
- **No published layer of this kind** was found for this game.
- **Checks in the game.** It reportedly checks itself in many places. In a related game, failed checks caused delayed crashes like ours, but only code was checked there, not stored data.
- **Lua.** The template above changes the mission HUD by wrapping `LUI.createMenu.T7Hud_CP`. A [splitscreen mod](https://github.com/Felix-tar/Black-Ops-3-Splitscreen-and-tournament-mod) changes the front end through `core_frontend_patch_require.lua`. Both need L3akMod, an unofficial add-on that replaces `libtiff64r.dll` in the Mod Tools. The one scaling call seen, `setScale`, takes a single value, so correcting only the width is unproven.
- **Game settings.** A public Black Ops II list has `r_aspectRatio`, but its name was not found among the settings in our crash dump. `r_extracam_custom_aspectratio` is there and is normally -1. The first mission's script changes it for a security camera. Neither was tried.
- **Ruled out:** a custom client with an ultrawide option exists, but it removes ownership checks.

## Learned from the Mod Tools

- They are Steam app 455130, in their own folder, `Call of Duty Black Ops III 455130`.
- The official linker stops with `Lua not supported`. The HUD and menus are Lua files, and their source is not included.
- Scripts have no documented way to write a file. The game's `logfile` setting was turned on in test 2, but the error came first, so it is untested.
- The main menu and safehouse both load `_multi_extracam.csc`. Test 1 counted no extra cameras, so this is a weak lead.
- The [licence](https://store.steampowered.com/eula/455130_eula_0) allows sharing mods only free of charge and bars reverse engineering of the tools. Our own layer uses no Mod Tools files.

## Where everything is

| Item | Place |
| --- | --- |
| Layer source | `experiments/BO3-D3D11-test`: `layer.c`, `build.sh`, `build-installer.ps1`, tests in `test`, results in `bin` |
| Picture test 4 installer | `BO3-Ultrawide-patcher.exe` in the game folder, SHA-256 `B48B81D9...`. Its `d3d11.dll` is installed. |
| Picture test 3 | `experiments/BO3-D3D11-test/archive/test3`: source, both files and the recordings |
| Picture test 2 | `experiments/BO3-D3D11-test/archive/test2`: source, both files and the recordings |
| Picture test 1 | `experiments/BO3-D3D11-test/archive/test1`: source, both files and the recordings |
| Mod Tools test source and test 3 installer | `experiments/BO3-mod-test`, installer in `bin`, SHA-256 `B33EB8C7...` |
| Dropped DLL build | `experiments/BO3-DLL-test`, installer in `archive`, SHA-256 `2FF5AA21...`. Do not use it. |
| Files taken out of the game | `experiments/BO3-mod-test/archive`: the test 2 mod folder, the save that the mod made for itself, and the test 3 installer. Moved there on December 25, 2026 at the player's request. That mod is no longer in the game folder. |
| Log of the DLL crash | `COD-Ultrawide-BO3.log` in the game folder |
| Save backup | `players - backup 2026-12-25` in the game folder, made before test 1 |
| Normal save | `players`. On December 25, 2026 at 7:37 PM its campaign checkpoint file was identical to the backup. |
| Mod Tools copy of the mod | `mods/cod_ultrawide_test` in the Mod Tools folder |

## Before a release

- [ ] The fix works in the menus, the safehouses and all missions, in a full playthrough.
- [ ] Saves and progress work normally.
- [ ] Other 32:9 resolutions work, and 16:9 is left alone.
- [ ] The shared installer adds and removes only our file, and refuses if another mod already uses that name. This includes a clear message in the window.
- [ ] Our layer works together with ReShade installed as `dxgi.dll`, if ReShade itself runs that way in this game. For ReShade as `d3d11.dll` there is a tested way for both to work, or clear instructions.
- [ ] The ban risk is stated plainly, with advice to remove the mod before multiplayer or Zombies.
- [ ] Read the [Nexus file rules](https://help.nexusmods.com/article/28-file-submission-guidelines) again. New tag rules for AI-made content start on January 2, 2027.
- [ ] Confirm in a browser that Nexus has a Black Ops III page. The automatic check was refused.
- [ ] The player says yes.

## Steam baseline

| Property | Observed value |
| --- | --- |
| Steam app / build | 311210 / 24784313 |
| Executable | `BlackOps3.exe`, 106,059,256 bytes |
| Authenticode | Valid at inspection |
| SHA-256 | `51CA63BBC660E0826943C60DA67606F6BCB4B3B519528B5E0548C68C9423A323` |

Steam reported all download and staging bytes complete. The installation had one game executable plus a crash uploader, with no separate campaign EXE. Treat the binary as shared across modes. The video directory contained 88 MKV files.

## How to compare screenshots

The [WSGF Steam report](https://www.wsgf.org/dr/call-duty-black-ops-iii) describes a wider horizontal view, an 80 to 120 FOV slider and stretching of the HUD, menus and movies on ultrawide displays. Check these observations on this build at 5120 x 1440. Do not assume that an FOV change can repair a distorted interface.

1. Record display mode, FOV and the checkpoint. Compare 2560 x 1440 with 5120 x 1440 while holding the camera still. Run [compare_view.py](../shared/compare_view.py) as described in the guide. If the same objects keep their shape and vertical framing while the sides gain scenery, preserve the world projection.
2. Compare a centered circular reticle or scope at both resolutions. Check the ratio of its width to its height, aim alignment, subtitles, corner indicators and weapon framing. Repeat while aiming down sights.
3. Check menu proportions, cursor alignment and reachability of controls. Compare real-time sequences with prerecorded video. Record any bars, stretching or lost image area separately.
4. Investigate only the affected layers. Prefer available campaign settings first. The shared executable makes a global binary edit unsuitable without proof that the change is confined to the solo campaign. Do not reuse another game's offsets or apply the five-preset interface by default.

For future implementation, follow the [maintainer guide](../HANDOFF.md) for backups, restore, validation and publication. Keep this entry experimental pending gameplay evidence.
