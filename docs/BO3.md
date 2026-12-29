# Black Ops III (2015) campaign handoff

**In release 0.5.2, December 29, 2026:** `94FD4A76`. No new fixes, `d3d11.dll` is the same file as in 0.5.1. Only the installer window is new.

**The first version was released on December 25, 2026.** The download is `BO3-Ultrawide-patcher.exe` on the [release page](https://github.com/michael31655/COD-Ultrawide/releases/latest). The current download is version 1.4, since release 0.5.1. It is the code of private test 4 without its recorder. **Its fixes for the jumping icons and for fire, smoke and dust have not been seen in the game yet.** The released versions are confirmed at 5120 x 1440 in the main menu, the safehouse and part of the first mission.

Last updated December 26, 2026, in the afternoon. **Paused until Monday, December 28: [start here](#next-session-start-here).** This is the only page about this game's mod: the current state and next steps first, then how it works, what each build showed and what was ruled out.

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
- **In the player's game folder:** `BO3-PRIVATE-TEST-patcher.exe` as the only patcher, as the player asked, now private test 4, not installed (there is no mod file in the folder), and the player's own ReShade. The 1.3 installer is in the local `archive/version-1.3`.
- **Private test 1, December 26, never to be released:** version 1.3 with the same picture, plus a recorder that works by itself. The player ran it in the safehouse and the first mission without a crash and reported 14 points. See [results of private test 1](#results-of-private-test-1).
- **Private test 2, December 26, never to be released:** fixes for most of the 14 points. Played the same day: icons better, smoke, fire and grid not fixed. See [its results](#results-of-private-test-2).
- **Private test 3, December 26, never to be released:** played the same day. The free pointer is confirmed. See [its results](#results-of-private-test-3).
- **Private test 4, December 26, never to be released:** fixes for sprites and safehouse icons. Not played. See [private test 4](#private-test-4).
- **Version 1.4, December 26, released in 0.5.1:** everything from private tests 1 to 4 without the recorder. Installer `48EB7B95...`. Checked outside the game: 732 drawing checks, 12 sprite checks and 45 installer checks. The player asked for it in the release before its first start.
- **Version 1.3, December 26, never released:** new rule for floating icons, against the [jumping icons](#the-jumping-icons). Checked outside the game only.
- **Version 1.2, December 26:** no hotkeys, as the player asked, and a fix for menu backgrounds that narrowed for one frame when a menu opened. Released before its first start, as the player asked. It then ran in the menus and the safehouse without a crash.
- **Installer 1.1, December 25:** it sets Field of View to 120 and puts the old value back on **Remove mod**. The player confirmed it. See [Field of View from the installer](#field-of-view-from-the-installer).

## Known issues

The list is in [open points](#open-points) and in the results of each private test. **The player skips this campaign for now**, because it does not give a good experience yet (December 27, 2026).

## Open points

| | Point | State |
| --- | --- | --- |
| 0 | Icons jump, in the safehouse and in missions | Cause of the safehouse bounce found, fix in private test 4, not played. See [why the icons bounced](#why-the-icons-bounced). |
| 0a | Smoke, fire and the floor grid do not follow the camera | Very likely our bug. Correcting the view numbers did not help. Private test 3 records where they get their places. See [the sprites](#the-sprites). |
| 0b | The spare ammo count is drawn near the right edge instead of beside the loaded rounds | Found on December 26 in the recordings of picture tests 6 and 7. Our bug, also in versions 1.2 and 1.3. The fix in private test 2 looks right in its screenshots, and the player has not confirmed it yet. See [the misplaced ammo count](#the-misplaced-ammo-count). |
| 1 | Text scrolling on black at the start of the first mission was stretched in test 6 | The release has a rule for it. The scene did not play in the test 7 run, so nobody saw the result then. On December 26 the player saw it start stretched for a split second and then correct itself. Private test 2 still had one stretched frame. Private test 3 has a fix, not seen in the game. |
| 2 | In menus the pointer stays in the middle 16:9 part | The player asked on December 26 for free movement over the whole screen, among other things to click Steam's notifications. Built into private test 3, not seen in the game. See [the pointer](#the-pointer). |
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
| Direct3D 11 layer, picture test 1, December 25 | **Accepted by the game.** Squeeze correct, clicks out of line, 11 frames recorded. [Notes](../games/BO3/NOTES.md). |
| Direct3D 11 layer, picture test 2, December 25 | **Works in the main menu and safehouse.** Full width, normal shapes, no bars. Objects are missing at the sides. [Notes](../games/BO3/NOTES.md). |
| Direct3D 11 layer, picture test 3, December 25 | **The 3D picture works in the main menu, safehouse and first mission.** Nothing vanished at the sides at Field of View 120, and the player noticed no slowdown. HUD problems: see below. |
| Direct3D 11 layer, picture test 4, December 25 | Crosshair fixed. Seams, cut icons and open sides remained, because reading the HUD positions switched itself off after 24 seconds. |
| Direct3D 11 layer, picture test 5, December 25 | HUD reading stayed on. Menus full width and icons on target in the recordings. Left: icons cut near the edges, a light seam, and short distortion at the edges while turning. |
| Direct3D 11 layer, picture test 6, December 25 | **Seam, cut icons, menu lag, flicker and the half-loaded scene are fixed**, confirmed by the player. Left: one stretched text cutscene, and ally names that drift. |
| Direct3D 11 layer, picture test 7, December 25 | **Ally names stay on target**, confirmed by the player. ReShade ran next to it in a mission. The text scene on black did not play in this run. A menu background was narrowed for one frame when the menu opened. |
| **First released version**, December 25 | Same picture code as picture test 7. The automatic recorder, trace file, F8 key and test texts are out. F9 and F10 stay. |
| **Installer 1.1**, December 25 | Same mod file. The installer now sets Field of View and restores it. Confirmed by the player. |
| **Version 1.2**, December 26 | F9 and F10 are out. The rule for a picture on black works only in missions and after three frames in a row, which should end the one-frame flicker of menu backgrounds. Released without a start in the game. |
| **Version 1.3**, December 26, not released | New rule for floating icons, against the jumping in the safehouse. |
| **Version 1.4**, December 26, released in 0.5.1 | The fixes of private tests 1 to 4, without the recorder. Not started in the game yet. |
| **Private test 1**, December 26, never to be released | Version 1.3 plus the recorder. Played twice, 14 points and one later. See [results](#results-of-private-test-1). |
| **Private test 2**, December 26, never to be released | Fixes for icons, ammo count, view numbers and text scene, and a recorder that also works in missions. Played December 26. See [its results](#results-of-private-test-2). |
| **Private test 3**, December 26, never to be released | Text scene, icons and free pointer, and a recorder for the sprites. Played. See [its results](#results-of-private-test-3). |
| **Private test 4**, December 26, never to be released | Sprites and safehouse icons. **Not played.** See [below](#private-test-4). |

## Private test 1

Made to collect what a cleaner HUD and camera method needs. The picture is that of version 1.3: without the recorder the source gives the same file as 1.3 apart from its build date. It has no keys.

- **Where the files go:** `COD-Ultrawide-BO3-recordings` in the game folder, one folder for each start. Copy them to the local `archive` after the test.
- **`cameras.bin`:** every camera matrix of every frame, before our change. This gives the zoom while aiming, which no older recording has.
- **`clip-NN-why.bin`:** 120 frames in a row, 10 of them from before the event, with every HUD step: all 32 bytes of each corner, textures, shaders, blending, cutout and what our rules decided. A clip starts when a menu opens or closes, the view zooms or turns, a 16:9 scene starts or ends, or 10 seconds have passed.
- **`clip-NN-why.bmp`:** the picture of the 60th frame of that clip. It belongs to the same frame as its list, unlike in the older recorder.
- **Limits:** 60 clips a session, 30 of them in 16:9 views such as the safehouse, 500 MB a session and 1 GB in all.
- **Checked** with a made-up session at 5120 x 1440: pictures and lists match, no frame lost, about 0.02 ms a frame. In the game the cost can be higher. The log shows it.
- **Make and read it:** `build.sh clips`, `build-installer.ps1 -Test`, `test/clips.sh` and `test/read_clip.py`.

## Results of private test 1

The player's 14 points from December 26, 2026, at 5120 x 1440 with Field of View at 120. Screenshots, clips, cameras and the log are in the local `archive/private-test-1`. "Cause" says what is measured and what is a guess.

| | Report | Cause | Next |
| --- | --- | --- | --- |
| 1 | Icons in the safehouse still jump around, less than before | Ours. In the clips, an icon is taken for normal HUD for one frame and lands about 1,000 pixels away, then returns (clip 1, frames 4638 and 4673). At the screen's edge, icons also hop about 150 pixels when their target leaves the game's own view (clips 2, 19, 20 and 21), because the edge rule stops at once there. | [Icon plan](#icons-placed-by-the-game) |
| 2 | Random glitches next to a wall | Screenshot 3 shows icons split over the screen. Probably the same as point 1. No clip of that moment. | Icon plan |
| 3 | The pointer should move over the whole screen in the pause menu and main menu | Ours, by design until now | [The pointer](#the-pointer) |
| 4 | Icons jump away and back at the same spot each time | Ours, same as point 1. It depends on the icon's exact position, which fits "the same spot". | Icon plan |
| 5 | Walking past icons is fine. When it works, turning is fine too | Nothing to fix | |
| 6 | The text scene starts stretched for a split second, and stretches again right before the next scene | Start: ours, our rule waits for three frames with a picture on black, so that a menu that opens is not narrowed for one frame. End: probably ours. The rule remembers only one picture, so it can lose the others once the black fades. No recording of it exists. | Decide by the picture itself, remember every picture, and keep it until it is gone |
| 7 | The earpiece icon floats from far away, and its "F" key is split off up close | Ours: parts of one icon get different places (screenshots 4 and 5) | Icon plan |
| 8 | Could the game place its icons itself? | See [below](#icons-placed-by-the-game) | |
| 9 | Smoke in the tunnel moves with the camera | Very likely ours, see [the missed view numbers](#the-missed-view-numbers) | Correct the numbers, then compare |
| 10 | Lights on a power box vanish a few steps back | Open. The player saw the same at Field of View 80 and 120, so the setting is not the cause. Either the game does it by itself, or something else in our mod. See [draw distance](#draw-distance). | Compare once without the mod |
| 11 | "Camera Control" icon moves in the scene | Ours, same family as 7 (screenshots 10 and 11) | Icon plan |
| 12 | Some characters look bad until close | Open, same question as point 10 | Same comparison |
| 13 | Smoke and the floor grid grow while aiming | Flat smoke: ours, measured, see [the test at 80](#the-test-at-field-of-view-80). The player saw that volumetric smoke does not do it. Floor grid: very likely the same. | Same fix as point 9 |
| 14 | The hit marker looks off centre | Noted only. In screenshot 17 it is centred on the red dot. In 15 the gun itself has swung away. | Watch |
| 15 | Faint outline above the gun sight, in front of a door | Not identified. The screenshot has a dark bar in the glass of the sight, and a patch of smoke above it with a straight edge. | Ask the player which one |

**Also seen in the screenshots:** the small arrow of an objective marker at the edge of the screen is drawn far from its hexagon (6, 13, 16 and 17). The spare ammo count moves between two wrong places when aiming, see [the misplaced ammo count](#the-misplaced-ammo-count).

**Recorder fault:** no clips of the first mission exist. A clip needs 100 normal frames, and only 16:9 views count them. A loading screen sets the count back to 0, so a mission never reaches it. `cameras.bin` covers the mission.

### Private test 2

Built December 26, 2026. Same patcher name as test 1, tag `1.3.0 PRIVATE TEST 2`. The build and patcher of test 1 are in `archive/private-test-1/build`, the source before the changes in `archive/before-private-test-2`.

- **Icons (`hud.h`):** what a part was in the last frames now counts more than one odd frame, so an icon stays one and the fixed HUD stays fixed for up to two odd frames. Hands and keys that pulse, single letters and turned arrows follow the icon they stand in. Rings of the fixed HUD that pulse are no longer taken for icons. The target of a room's box and label is known from the first frame. Icons slide to the edge of the screen without a hop (`icon_edge` in `layer.c`).
- **Measured** by replaying the safehouse clips with `test/replay.py`: 73 jumping parts and 2 left behind with the old rule, 4 and 0 with the new one. Three of the 4 are in the menu that closes, one is an icon that appears. The clips hold no mission, so the earpiece and the Camera Control icon are not covered by this.
- **Ammo count, smoke, beams and grid:** see the sections below.
- **Text scene (`story_picture`):** a picture keeps its shape from its first frame on solid black, or from the second among five or more wide layers. Before, it took 3 and 30 frames. Up to 16 pictures are remembered until they are gone, so they keep their shape while the black fades. Only in missions.
- **Recorder:** also records missions, with clips when a story picture comes and goes. At most 15 clips in the safehouse.
- **Not in it:** the free pointer.

**What to look for was:** smoke, beams and grid while walking and aiming, the earpiece icon, "240" in the ammo box, the first and last moment of the text scene, and anything new that looks wrong with light, reflections or shadows, as many effects read the corrected numbers.

**Then once without the mod:** the power box from a few steps back, and a distant character.

### Results of private test 2

Played December 26, 2026, from 1:06 PM. Files are in the local `archive/private-test-2`.

| Report | Cause | State |
| --- | --- | --- |
| Icons in the safehouse still bounce, less than before | Ours. The game lets the symbols of rooms and things leave the screen. Only objectives wait at its edge. Our edge rule held both, so room symbols slid along the top and bottom. | Fixed in test 3 |
| The first frame of the text scene is still stretched | Ours. Its black layer uses the picture in slot 0, but the game leaves an unused 388 x 24 texture in slot 7, and our check looked at the largest one. The end of the scene was right in the recording. | Fixed in test 3 |
| Fire moves with the camera. Smoke and grid grow while aiming. Hendricks' footsteps smoke far from his feet. | The fix with the view numbers **did not work**: they were corrected 3.39 million times, and the sprites do not use them. See [the sprites](#the-sprites). | Open, test 3 records the data |
| A guard's details pop in at very short range | Open. Nothing in the mod writes the game's choice of detail. | Needs one look without the mod |
| Grenade and flashbang symbols look wrong | Not new in test 2: same place and look in every build since test 1. The game sends each one as five shifted copies plus one part. Whether that is its normal look is open. | Same look without the mod |

Also found: the arrow of an objective is a turned square with 27-unit sides, and corners of the conversation box were taken for icons. Both have rules in test 3. The ammo count and the earpiece look right in the screenshots. The player has not said so yet.

### The sprites

- **Cause, from the shaders saved in test 3:** the game's processor works out where each flat sprite (fire, smoke, dust, sparks) lands on the screen, with its own old view. It sends the finished places in a buffer called `spritePos`. Calculation steps (`943e43a3`, `4ac4b46a`, `28e5e309`, `dd39bfb4`, `5c74d8c3`, `57438e50`) paint them without any camera, so our corrected cameras never reach them. **Not yet proven in the game,** as test 3 recorded no values from that buffer.
- **An entry** is 32 bytes: a, b, c, d, x, y, depth and one more number. Pixel p stands at (a p.x + b p.y + x, c p.x + d p.y + y) in the sprite, which reaches from 0 to 1.
- **Fix (`sprites.h`, in private test 4):** before such a step, a small calculation of ours writes a corrected copy, and the step reads that. The shader is found by the name of the buffer. The game's own data is not changed.
- **For checking:** the first three numbers of each 48-byte `spriteExtra` entry are the sprite's place in the world.
- **Were right already:** the draws `998cc3c4`, `7f3c15d2` and `f01fb438`, which use the corrected camera.

### Private test 3

Built December 26, 2026, tag `1.3.0 PRIVATE TEST 3`. The build of test 2 is in `archive/private-test-2/build`, the source before the changes in `archive/before-private-test-3`.

- **Text scene:** the black layer is judged by the picture in slot 0. Replayed over all clips, the one stretched frame is gone and no menu changes.
- **Icons:** `hud_waits` in `hud.h` learns from the game which symbols wait at the edge. In the replayed clips of test 2, symbols wrongly held at the top or bottom went from 552 to 0.
- **Pointer:** free in menus, see [the pointer](#the-pointer).
- **Deep recorder (`deep.h`):** up to 4 frames with the normal view and 4 while aiming, only in missions with at least 20 small pictures on screen, 15 seconds apart. It saves what those draws and all calculation steps read, and their shaders. Expect a short hitch at each. `test/read_deep.py` reads them. **The shaders are the game's. Never share or publish them.**
- **Checked** in the stand-in only: 732 drawing checks, `test/clips.sh`, `test/deep.sh` with known answers, `test/pointer.c`, and 40 patcher checks including the update from test 2. **Nothing in it has been seen in the game.**
- **Not in it:** a fix for the sprites, the draw distance or the grenade symbols.

**Look for:** the arrow and clicks in the menus and over the sides of the screen, safehouse icons at the screen's edge, the first moment of the text scene. For the recorder: stand near fire or smoke for a few seconds, then aim for a few seconds.

### Results of private test 3

Played December 26, 2026, from 2:11 PM. Files are in the local `archive/private-test-3`.

| Report | Cause | State |
| --- | --- | --- |
| The pointer works in menus | | **Confirmed by the player** |
| The text scene looks basically fixed, perhaps one odd frame at the start | The picture has its right shape from its first frame in the recording. For four frames before it, a faint pattern (832 x 540, a quarter visible) lies across the whole screen. That may be what they saw. Not proven. | Leave it unless they see it again |
| Icons in the safehouse still bounce | Ours, not the game's. See [why the icons bounced](#why-the-icons-bounced). | Fixed in test 4, not played |
| Fire, footstep dust and a yellowish plume travel with the camera | Ours. See [the sprites](#the-sprites). | Fixed in test 4, not played |
| Characters and the power box lights appear very late | Open. In the screenshots of 2:23:49 and 2:23:52 PM, one small step switches on a light panel and the red signs on the left. | Needs a look without the mod |

### Why the icons bounced

- **The player asked if the game does it by itself.** No: around their screenshots (clip 4, frames 9976 to 10012) no symbol in view moved more than 1 pixel per frame before our change. In that same clip, our rule dropped three hand symbols at frame 9984 and took them back at 10005.
- **Cause:** the game draws the symbols of several rooms in one step. When one of those rooms is behind the camera, its symbol stands millions of pixels away. The rule then gave up on the whole step, so the symbols in view were treated as fixed HUD.
- **Why the replay missed it:** when the rule gave up on a step, the replay treated the whole step as one shape and could no longer match it to the symbols of the frame before. It now also counts every symbol in view that is taken for the HUD.
- **Fix (`hud_place` in `hud.h`):** a symbol far outside is skipped, and the others are judged without it. Symbols taken for the HUD: test 1 from 2,599 to 0, test 3 from 63 to 0, test 2 from 638 to 489, Field of View 80 from 234 to 28. Samples of what is left, from five clips of test 2 and from the test at 80, are a pair that always stands at 612, 656, black in test 2. That is real HUD. Not every one was looked at.

### Private test 4

Built December 26, 2026, tag `1.3.0 PRIVATE TEST 4`. Layer `FDAA16F3...`, patcher `B1123435...`. It is the only patcher in the game folder and is **not installed yet**: the player removed the mod after test 3. The build of test 3 is in `archive/private-test-3/build`, the source before the changes in `archive/before-private-test-4`.

- **In it:** the sprite fix (`sprites.h`), the icon fix, and everything from test 3.
- **Recorder:** `deep.h` now saves only the places of the sprites, before and after the fix, in up to 16 frames (3 in the safehouse, 13 in missions). Pause menus no longer use up the space for clips.
- **Checked** in the stand-in only: 732 drawing checks, `test/clips.sh`, `test/sprites.sh` (12 checks, private and normal build), `test/hud_batch.c`, and 41 patcher checks. `test/pointer.c` was not run again, its code is unchanged. **Nothing new in it has been seen in the game.**
- **Read it with** `test/read_deep.py <session folder> sprites`. "Corrected" should be near 0, and clearly smaller than "as the game sent them".
- **Not in it:** anything for draw distance or the grenade symbols.

### Next session: start here

The player comes back to this game on Monday, December 28, 2026.

1. **First, without the mod** (it is removed now). Press F12 at each: the power box from the same two spots, the guard in the guard post with the gun HUD and grenades visible, and a look around the safehouse. This settles draw distance and the grenade symbols. The safehouse look is only a cross-check.
2. **Then install private test 4.** State the ban risk first. Look at fire, footstep dust and the yellow plume while turning, smoke and grid while aiming, and safehouse icons while turning.
3. **Read the recording** before changing anything. If sprites are still wrong, check in the log for "Sprites are moved into the corrected view".

**Dead ends, do not try again:** correcting the view numbers to fix sprites (test 2), Field of View 80, looking for sprites in the draw steps, and judging icons only by the old replay count.

### The missed view numbers

The mod corrects camera matrices. The game also sends the size of its view as plain numbers, and those still go through unchanged. Found by searching the mission frames 6, 7 and 8 of test 6 for the view's own scale (x 0.3267, y 1.1614):

| Block | Where | Holds |
| --- | --- | --- |
| 3024 bytes | byte 1168 | 2/x, -2/y, 1/x, -1/y, with the screen's shape even where the camera is 16:9 |
| 240 bytes | byte 224 | 1/x, 1/y |
| 2016 bytes | byte 64, after the camera's axes and place | 1/x, 1/y. The mod does not touch this block at all. Other layouts of the same block hold x and y at byte 0 and 2/x, 2/y at byte 248. |

Such numbers normally turn a point on the screen and its depth into a place in the world. About 15 full-screen lighting and effect steps a frame run while the 3024 block holds them, and the 2016 block belongs to steps at a quarter of the screen size. With the old numbers, such a step puts things about two times too far from the middle whenever our correction is on. **Proven:** the numbers are there and are not corrected. **Not proven:** that the flat smoke, the beams and the grid use them. The smoke does miss our correction, but its data could also come from buffers the recorder does not read.

**Fix, in private test 2 (`view_numbers` in `layer.c`):** the numbers get the new view. In 53 recorded frames they stand only in these places, always after the frame's first camera, and always fit it. The mod changes them only when shape and size both fit that camera to 0.1%, and leaves everything else in those places alone. **Result in the game:** it does not fix the smoke, fire or grid. See [the sprites](#the-sprites).

### Icons placed by the game

**Short answer: the game can give the place, but the mod still has to know what is an icon.** That second part is what fails now.

- The game computes each icon's place with its own camera. In missions that camera already has the shape of the screen. Its places are only wrong because we enlarge the picture about two times, which we do because Field of View is at 120.
- While aiming, our camera change is 1.00, and the game's own places are right.
- In missions, with Field of View at 80, the change is 1.07.
- **What the mod must still do:** the game draws its HUD on a 16:9 sheet stretched over the whole screen, so icons are two times too wide. They have to be made narrow around their own middle. That still needs to know what is an icon, and its parts must stay together.
- **What stays difficult:** the safehouse and main menu have a 16:9 camera. At 80 its sides would be empty, which is why 120 was chosen after test 2. One setting serves both.

**The earlier research stands:** keep the mod and follow icons over time, as "once an icon, always an icon until it is gone".

**Correction after the test at 80:** the icons were just as bad there. While aiming our camera change was exactly 1.00, and an objective marker's arrow still stood far from its hexagon. So the enlarged picture is not the main cause. The rule that decides what is an icon is. It needs a new design with or without the enlargement.

### The test at Field of View 80

December 26, 2026, first mission. Files are in the local `archive/private-test-1/fov80`. The game's own view was 78.3 degrees (16:9), and the mod showed 74.3, a change of 7% instead of 102%.

| | At 120 | At 80 |
| --- | --- | --- |
| World shown in missions, not aiming | 74.3 degrees | 74.3 degrees |
| World shown while aiming | 61.7 | 61.7 |
| Size of the gun on screen | Same | Same |
| Light beams in the tunnel | Cut into boxes with hard edges | Look right |
| Power box lights | Late | Late, the same to the player |
| Sides of the safehouse | Complete | Missing |
| Icons | Bad | Bad |

- **Draw distance:** no difference, says the player. See [draw distance](#draw-distance).
- **Flat smoke:** from standing to aiming at 80, the walls grew 1.27 times and the smoke about 1.4 times. The game's own zoom is 1.36, ours is 1.27. So this smoke is drawn with the game's view and misses our correction. Smoke also moves by itself between two screenshots, so its number is rough.
- **The player hates how 80 looks.** By these numbers the mission view is the same. What they saw is most likely the safehouse. Not asked yet.

**The setting is one value for the whole game.** At 120 the safehouse is complete. At 80 it loses its sides, and missions gain only a smaller correction. The mod cannot switch it per place without writing to the game's values, which is ruled out.

**Decided:** stay at 120, correct the smoke, beams and grid in the mod, and redesign the icon rule.

### Draw distance

An earlier note here said that lights come on about two times closer at 120 than at 80. **That was wrong.** It compared screenshots from different spots. The player saw no difference between the two settings.

- **What our mod can reach:** it changes numbers on their way to the graphics card. The game chooses detail in its own code, from its own camera, and the mod does not write to that.
- **What stays possible:** the graphics card can also decide what to draw, from numbers like the ones in [the missed view numbers](#the-missed-view-numbers), and report back what was hidden. No recording shows that yet.
- **To settle it:** look at the power box and a distant character once without the mod. Still to do, see [next session](#next-session-start-here).

### The pointer

The real pointer already moves over the whole screen, hidden. The mod draws an arrow where a click lands in the narrowed menu, so the arrow covers only the middle half. Steam's notifications react to the hidden pointer, not to the arrow.

**Measured in private test 2:** in menus the game gets mouse messages and no raw input, the pointer is not held inside an area, and it jumps to the middle whenever a menu opens. The game very likely asks Windows where the pointer is, so converted messages alone would not be enough.

**Solution, in private test 3 (`pointer.h`), not seen in the game:** the hidden Windows pointer is put where the game has to read it, with the normal function `SetCursorPos`, and the arrow is drawn where the player moves it. The game's code and values are not touched.

- Over the menu, the hidden pointer stands at the matching spot of the full screen, so a click lands where the arrow points.
- Beside the menu, it waits near the edge, and our window handler keeps presses from the game.
- In the lower right corner, it stands at the arrow itself, so that Steam's notifications can be clicked.
- If the pointer moves and the game's window hears nothing, something else has the mouse, such as Steam's overlay, and the mod leaves it alone.
- It only runs in menus, with the game in front and its pointer showing.

## The misplaced ammo count

In the gun view, the spare ammo count ("240") stands near the right edge, and its place in the ammo box is empty. Its numbers look like those of an icon that follows something in the world, so our icon rule moves it.

**Fix, in private test 2, right in its screenshots but not confirmed by the player:** the pixel shaders `40b47c19`, `057a6559` and `430c04e8` draw parts of the gun HUD from one large texture. A step with one of them never starts or joins an icon. `40b47c19` draws the "240". In the 42 recorded frames, no real icon uses any of the three. Whether the gun HUD sways while turning is not in the older recordings: its parts are in the same place in both gun frames.

## The jumping icons

The player reported on December 26 that icons in the safehouse "jump and glitch around the screen a bit", in all tests. Two web searches found no report about the unmodded game. Real safehouse recordings showed two faults in our rule:

1. **Several symbols in one step.** Rooms away from the middle of the view shrink to one square symbol, and the game draws the symbols of several rooms together. In a recording from test 5 there were four. The old rule did not see them as icons and narrowed them with the HUD, so they were off target and jumped when a room opened or shrank.
2. **Neighbours mixed up.** The old rule joined parts that were close and had the same fraction of y. Two icons near each other could match for a frame, and one was then drawn in the other's place.

Version 1.3 gives every symbol its own target, and knows an icon by the exact distances between its parts. A new test, `icons.c`, moves icons like a turning camera. With the old rule almost every frame had a part out of place, with the new one at most 0.11%, at the highest speed. In the stand-in, two symbols in one step land on their targets, and the old build fails that case.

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
| Released installer | `games/BO3/BO3-Ultrawide-patcher.exe`, version 1.4, SHA-256 `48EB7B95...`. The mod file inside is `C3D2C341...`. Version 1.2, `9E071B8C...`, is in release 0.5.0. |
| Version 1.3, not released | `games/BO3/bin`, SHA-256 `3CD40C51...`, mod file `2452B996...` |
| Source of version 1.2 | `games/BO3/archive/release-3`, with the log of its first run |
| Version 1.1 | `9B5F0608...`, mod file `69017FA6...`, with its source in `games/BO3/archive/release-2` |
| First release | `5FBA9EE8...`, with its source in `games/BO3/archive/release-1` |
| Source and tests | [games/BO3](../games/BO3/NOTES.md) |
| Picture tests 1 to 7 | `games/BO3/archive/test1` to `test7`: source, both files, and recordings and logs in `first-run`. Test 6 also has a `second-run`. |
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

## Notes on the code

**Building**

- **`build.sh` writes every variant to `bin/d3d11.dll`.** After `build.sh recorder` or `build.sh clips`, that file is a private build, and `build-installer.ps1` without `-Test` would pack it as the release without a warning. Always run plain `build.sh` last, then `test/run.sh`, which fails if a build made with `recorder` makes recordings.
- `build-installer.ps1 -Test` reads `bin/clips/d3d11.dll`. `build.sh` does not put it there, so copy it by hand.
- `build-installer.ps1` replaces exact pieces of text in a copy of `shared/Menu.cs`. If one of them changes in the shared menu, even a line break, the build stops with `Menu text not found exactly once`.
- Keep the text `COD-ULTRAWIDE-B3-LAYER` in `tag` (`layer.c`). The installer only updates or removes a `d3d11.dll` that contains it.

**Camera (`layer.c`)**

- `HIP` 0.6596 is 0.653 (the game's view at Field of View 120) times `INSIDE` 1.01. Change them together. Showing more than the game prepares makes things flicker at the edges while turning.
- `view_numbers` does not fix smoke, fire or the grid, although it was written for that. `sprites.h` is the fix for flat sprites.

**HUD positions (`corners_*` in `layer.c`)**

- The game writes to the HUD buffer hundreds of times a frame, and asking Windows about the whole buffer costs about 10 microseconds. That is why `corners_pass_on` asks only about the part around the last write, and about everything when that part is empty or changed up to its end.
- Asking also resets Windows' list of changed pages. Never call `corners_send` inside `max()` or another macro that can run it twice: the second call finds nothing.

**HUD rules (`hud.h`)**

- Shaders are known by the first 8 hex digits of a 64-bit FNV-1a hash of their code (`name_shader`). If a game update changes a shader, its rule stops working without an error.

| Shader | What it draws |
| --- | --- |
| `31282676` | Symbol of a room or objective, 58.5 square. Box of a room, 109.5 high. Arrow of an objective, a turned square of 27. A 30 x 9 part that only icons with a distance have. |
| `787385cf` | Label of a room, 39 high |
| `26b85ead` | Part of the distance under an objective. Only objectives have one, and only they wait at the edge of the view. |
| `61870663` | With 8 corners, a layer of the normal HUD that is always there. Never a story picture. |

- A room's symbol is drawn after its box and label, but always at the same place in them. `hud_target` therefore uses fixed offsets: 79.395, 45 from the box and 3, 19.5 from the label.
- An odd fraction in the position does not find every icon. At the edge of the view the game holds a symbol at a tidy position, so `hud_symbol` also goes by shader and size.
- Text sits on whole numbers, and pulsing hands and keys, single letters and turned arrows never have a tidy size. They can only be placed through the icon they stand in.
- Rings of the fixed HUD can look like the start of an icon for one frame. Their middle stands still while their size changes, which no icon's first part does.
- Menu buttons look like icons to these rules. `icons_allowed` turns icons off from 6 full-width parts: a menu has 10 or more, normal play 2.

**Sprites (`sprites.h`, shader in `make.py`)**

- With the camera change k and the middle of the picture m, pixel p shows what stood at m + (p - m) / k.
- The correction shader reads the picture size from `a[44].xy` in constant buffer slot 1 (`b1`), the same place as the game's own shader. It uses slots `t127`, `b13` and `u0`, and `sprites_before` has to put the game's own contents back.

**Pointer (`pointer.h`, `my_window` in `layer.c`)**

- Beside the menu the hidden pointer waits `POINTER_ROOM` (48 pixels) from the edge. Right at the edge, a move towards it could not be seen.
- Only presses are kept from the game. Releases must always reach it.

**Installer (`BO3-Ultrawide.cs`)**

- `config.ini` is read and written as code page 28591, so every other byte stays as it is.
- `File.Replace` can fail after Windows has already taken the old file away. `Publish` then holds the only complete copy in its `.tmp` file, and must not delete it.

**Dropped DLL test (`hid.rs`)**

- Windows' own `hid.dll` is loaded at the first call and not in `DllEntry`, because of the loader lock.
