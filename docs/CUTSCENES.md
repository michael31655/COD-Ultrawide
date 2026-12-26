# Cutscenes in every game: the method

**Plan from December 26, 2026.** One way of working for all games, so they can be cleaned up one by one. Cutscenes are [goal 3 of version 1.0](POLISH-PASS.md). Black Ops II and Black Ops III have a fix. For the other games nothing is built yet. Discuss each fix with the player before writing code.

## Target

1. **Every movie plays,** intro movies included, with the mod just as without it.
2. **A scene you only watch** shows whole, in its original shape, with black sides. Nothing normally hidden shows.
3. **A scene in which the game leaves you in control** keeps the full width. If you can move or look around by design, it gets no bars.

On a 5120 x 1440 screen, a 16:9 movie is 2560 wide with 1280 of black on each side. The movies of the first three games are stored as 512 x 512 squares and were most likely made for 4:3 screens. That is 1920 wide with 1600 on each side.

## Which kind is it?

| Kind | How to tell | Right result |
| --- | --- | --- |
| **A. Movie** at launch, while loading or between missions | A video file, played by a menu or the loading screen | Original shape, black sides |
| **B. Movie during a mission** | A video file, started by the mission's script | Original shape, black sides. Fades and flashes stay full width. |
| **C. Live scene, only watched** | No video file. You can neither move nor look around. | 16:9 with black sides |
| **D. Live scene, you have control** | No video file. You can move or look around. | Full width, leave it alone |
| **E. Video as part of the picture** | Screens in the world, menu backgrounds, overlays | Leave it alone |

Choose movies by name or by how they are drawn, never "all movies", because of kind E.

## Which fix fits?

| Kind | EXE patcher: COD 4, MW2, MW3, Ghosts | DLL mod: World at War, Black Ops 1 to 3, AW, IW |
| --- | --- | --- |
| A | Change the function that draws movies, so that it keeps the shape | Change the stored place and size of the movie. If there is none, add black sides where the game hands over the movie picture. |
| B | Often the same function. Check it. | Find the HUD element that shows the movie and give it the right place and size |
| C | **Cannot be done by a changed number alone.** Needs a DLL mod. | Notice that the scene runs, then cover the sides |
| D, E | Nothing | Nothing |

- **First three games:** their patchers edit the games' own DLL files. Movies are drawn elsewhere, so a fix may need a separate mod. Not researched.
- **Live scenes (C):** only Black Ops III has this. It spots a sudden cut to a narrower camera with no menu open. The scripts of the other games lock the player with commands such as `freezecontrols` and `playerlinktoabsolute`, or use a separate camera. Those are leads for a signal. No method is proven. `playerlinktodelta` usually still lets you look around, so treat it as D.
- **If in doubt, no bars.** Bars during play are worse than a wide scene.

## Routine for each game

**1. Claude, from the files, without starting the game**

- List every movie with its size, when it plays and its kind. Check that the files are complete.
- Look for scripted scenes where the player is locked, and list them as C or D.
- Compare the settings and files that our mod changes with what starts the intro movies.

**2. The player, first look: two short starts**

- **With the mod:** let the intro movies run without skipping, then go to the quick spot below. Does each movie play? Is it stretched, cropped or right? What is at the sides?
- **Without the mod:** the intro movies only. If one is missing here too, it is the game's own fault, not the mod's.

**3. Claude:** proposes the fix, builds it after a yes, and tests it outside the game. Start with one movie. A DLL mod writes each movie and its place to its log, so screenshots are not needed.

**4. The player, second look: one start.** The same spot, plus a short bit of play to see that the HUD and picture are unchanged.

**5. Playthrough.** The rest of the list is ticked off while playing. If the campaign is already finished, jump to the missions on the list instead of playing it all again.

**A game is done when**

- [ ] every movie on its list has played, intro movies included
- [ ] every movie has its original shape with black sides
- [ ] watched live scenes show nothing that should be hidden
- [ ] scenes with control are still full width
- [ ] the player has confirmed it, and the [polish pass table](POLISH-PASS.md#where-every-game-stands) is updated

**The mark on the download page:** a game gets **Cutscenes fixed** in the README and the release notes only after the player has confirmed its cutscenes in the game. Tests outside the game do not count. No game has the mark yet. Black Ops II gets the first one, once the player has finished it and confirms its cutscenes.

## Order

**A finished playthrough does not exempt a game.** Modern Warfare 2, Black Ops and Modern Warfare 3 get the same cutscene check as the rest. The player asked for this on December 26, 2026.

**First pass: the games up to Black Ops, then Modern Warfare 3.** Installed games come first, so work can start while the others download. Modern Warfare 2, World at War, Call of Duty 4 and Modern Warfare 3 were not in the Steam folders on December 26, 2026.

| | Game | Why here | Likely fix | Difficulty | Quick spot |
| --- | --- | --- | --- | --- | --- |
| 1 | Call of Duty (2003) | Intro movies did not play | Find the cause first, then the shape | Unknown | Launch: `atvi`, `iw_logo`, `cod_intro` |
| 2 | United Offensive | Same fault, probably the same cause | As above | Unknown | Launch: `atvi`, `gmi_logo`, `coduo_intro` |
| 3 | Call of Duty 2 | Close relative of the first two | Not researched | Unknown | Launch: `atvi`, `iw_logo`, `cod_intro` |
| 4 | Black Ops | Known fault, and the mod already changes HUD numbers | Stored numbers | Medium | "Executive Order", early on: hiding the body starts `mid_flashpoint_1` |
| 5 | Modern Warfare 2 | Surest method. **Install first.** | About 23 bytes in the draw function | Low to medium | Loading the first mission: `trainer_load` |
| 6 | World at War | **Install first.** | Black sides added to the movie picture | High | Launch: `Treyarch`, then the first mission: `intro_pac_load` |
| 7 | Call of Duty 4 | **Install first.** Learns from the two before it. | As Modern Warfare 2 or World at War | Unknown | Launch, then the first loading movie |
| 8 | Modern Warfare 3 | **Install first.** Same function as Modern Warfare 2. | Rewrite of the draw function | Low to medium | Launch: `startup`, `opening` |

**Second pass**

| | Game | Why here | Difficulty | Quick spot |
| --- | --- | --- | --- | --- |
| 9 | Black Ops II | Fix released. Confirm along the current playthrough. | Low | Any movie during a mission |
| 10 | Black Ops III | Fix released. Confirm along the playthrough. | Low | Start of the first mission |
| 11 | Ghosts | Its method is shared by the next two | High | Launch: `startup`, then `prologue_load` |
| 12 | Advanced Warfare | After Ghosts | High | First mission: `seoul_load` |
| 13 | Infinite Warfare | Last, because its protection makes it the least certain | High | `europa_load` |

## Findings by game

Addresses belong to the builds on each game's page. Check them again before use. Do not convert movie files in bulk, and do not use code from decompiled games.

**Call of Duty (2003) and United Offensive.** The player reported on December 26, 2026 that the intro movies did not play. The cause is not known, and whether they play without the mod has not been checked. The movie files are not the problem: all of them pass the archive check and decode from start to end outside the game. In both settings files `com_introplayed` is `0`. Call of Duty has four movies: the three at launch and `cod_end` after Berlin. United Offensive has seven: also `coduo_british`, `coduo_american`, `coduo_russian` and `coduo_outro`. `cgamex86.dll` has a setting named `cg_letterbox`. What it does here has not been checked.

**Call of Duty 2.** Seven movies: three at launch, then `movie_eastern`, `movie_africa`, `movie_europe` and `movie_victory`. All of them decode outside the game too. The game's log from December 25 shows it calling the launch movies. That does not prove they were visible.

**Black Ops.** Loading movies follow the ratio that the mod sets. Mission movies are a HUD element of 640 x 480 with the material `cinematic`, in a list at `0x1A565A8`: 1024 entries of `0x84` bytes, x at `+0x00`, width at `+0x54`. At 32:9 the right values are x 160 and width 320. Fades use the same rectangle, so check the material.

- **White sides, a lead:** some scripts put a full-screen white layer up before or after a movie. It is set for `mid_flashpoint_1` and `mid_flashpoint_2` in "Executive Order", and after `mid_vorkuta_3` in "Vorkuta". If that layer stays behind the movie, the sides are white. Not proven. Look at these three first. The fix would turn the layer black only while the movie runs. See the [player's report](BO1.md#cutscenes).
- **Other mission movies:** `mid_cuba_1`, `mid_cuba_3`, `mid_vorkuta_2`, `mid_hue_city_2`, `mid_river_1`, `mid_rebirth_2`, and the `int_` movies of the interrogation scenes. Leave `int_screens` alone.

**Modern Warfare 2.** Movies always fill the width, through the function at `0x14000B830`. Swap the reads of the screen size at `0x14000B867` and `0x14000B88C`, turn the division at `0x14000B8BC` into a multiplication by the untouched 16:9 float at `0x140367BD0`, and swap where x and y, and width and height, are stored. Edits to code in this EXE are untested. Check `boneyard_fade` and `estate_fade`. Leave `gulag_securitycam` and `afcaves_countdown_hires` alone.

**World at War and Call of Duty 4.** Menus draw movies through owner-draw 277, which in Modern Warfare 2 calls the full-width function, so they likely stretch. Add the sides where the game calls the Bink movie library. World at War import slots: BinkGetRects `0x7EB41C`, BinkOpen `0x7EB42C`, BinkGetFrameBuffersInfo `0x7EB434`, BinkDoFrame `0x7EB444`. The result of BinkGetRects has to be widened too. Leave movies opened from memory, flag `0x04000000`, alone. World at War refuses a changed EXE, so use its DLL. Call of Duty 4 has no movie list yet.

**Modern Warfare 3.** The draw function is at VA `0x1401A16F0` to `0x1401A1888`. It always uses the full width, works out the height as the smaller of H and W x pixel shape / 1.7778, and has bars only for the top and bottom. Rewrite it in place: width is the smaller of W and H x 1.7778 / pixel shape, with bars at the sides. The 16:9 number at RVA `0x3F7EC8` is shared, so leave it alone. Look at `india_flashback_1_1` to `_5_1` separately.

**Black Ops II.** Movies between missions are confirmed. In the player's session of December 26, 2026, the log shows two movies during a mission found and set to the right place, x 160 and width 320, for the first time. A copy of the log is in `experiments/BO2-DLL-test/archive`, on the player's PC only. The player has not said how they looked. One opening of 50 seconds at 2888 seconds had no movie that the mod recognized. It may have been a plain loading screen. See the [test notes](../experiments/BO2-DLL-test/README.md).

**Black Ops III.** The rules are on its [own page](BO3.md#how-the-mod-works). One text scene is not confirmed.

**Ghosts, Advanced Warfare and Infinite Warfare.** Bink 2 writes each frame into buffers that the game provides. Report a wider buffer, give Bink its own copy of the buffer table with shifted pointers, and fill the sides with black. With two Ghosts movies this worked outside the game. Advanced Warfare import slots: RVA `0xF7D40D8` to `0xF7D4170`. 69 of its 112 movies at 1920 x 1080 are menus or overlays, so choose by name. For Infinite Warfare any mod carries a [ban risk](IW.md#ban-risk-of-any-mod).
