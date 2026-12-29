# Cutscenes in every game: the method

**Plan from December 26, 2026.** One way of working for all games, so they can be cleaned up one by one. Cutscenes are [goal 3 of version 1.0](POLISH-PASS.md). Black Ops II and Black Ops III have a fix. The first three games have one that the player confirmed for the intro movies. It is in release 0.5.1. Modern Warfare 2 and 3, Call of Duty 4 and World at War have one that the player [confirmed the same day](#movie-builds-of-december-26-2026-afternoon). Discuss each fix with the player before writing code.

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

- **First three games:** their patchers edit the games' own DLL files, and the movie fix is part of the same edits. The player **confirmed it for the intro movies**. The other movies have not been seen yet.
- **Live scenes (C):** only Black Ops III has this. It spots a sudden cut to a narrower camera with no menu open. The scripts of the other games lock the player with commands such as `freezecontrols` and `playerlinktoabsolute`, or use a separate camera. Those are leads for a signal. No method is proven. `playerlinktodelta` usually still lets you look around, so treat it as D.
- **If in doubt, no bars.** Bars during play are worse than a wide scene.

## Routine for each game

**1. Claude, from the files, without starting the game**

- List every movie with its size, when it plays and its kind. Check that the files are complete.
- Look for scripted scenes where the player is locked, and list them as C or D.
- Compare the settings and files that our mod changes with what starts the intro movies.

**2. The player, first look: one short start**

- **With the mod:** let the intro movies run without skipping, then go to the quick spot below. Does each movie play? Is it stretched, cropped or right? What is at the sides?
- **Without the mod, only if a movie is missing:** start once more and let the intro movies run. If one is missing here too, it is the game's own fault, not the mod's.

**3. Claude:** proposes the fix, builds it after a yes, and tests it outside the game. Start with one movie. A DLL mod writes each movie and its place to its log, so screenshots are not needed.

**4. The player, second look: one start.** The same spot, plus a short bit of play to see that the HUD and picture are unchanged.

**5. Playthrough.** The rest of the list is ticked off while playing. If the campaign is already finished, jump to the missions on the list instead of playing it all again.

**A game is done when**

- [ ] every movie on its list has played, intro movies included
- [ ] every movie has its original shape with black sides
- [ ] watched live scenes show nothing that should be hidden
- [ ] scenes with control are still full width
- [ ] the player has confirmed it, and the [polish pass table](POLISH-PASS.md#where-every-game-stands) is updated

**The cutscene column in the README** says in words how the cutscenes of the public download look, as far as the player has seen them in the game. Tests outside the game do not count, and neither do fixes that are not released. It replaced the **Cutscenes fixed** tick on December 29, 2026, because the tick also stood beside games with stretched, white-sided or unchecked movies.

## Order

**A finished playthrough does not exempt a game.** Modern Warfare 2, Black Ops and Modern Warfare 3 get the same cutscene check as the rest. The player asked for this on December 26, 2026.

**First pass: the games up to Black Ops, then Modern Warfare 3.** All of them are installed since December 26, 2026. The four that were reinstalled have complete, original files, and their patcher is in each game folder.

| | Game | Why here | Likely fix | Difficulty | Quick spot |
| --- | --- | --- | --- | --- | --- |
| 1 | Call of Duty (2003) | Intro movies did not play | In build 7 and later. **Intro movies confirmed.** | Low | Launch: `atvi`, `iw_logo`, `cod_intro` |
| 2 | United Offensive | Same fault, same cause in the files | In build 7 and later. **Intro movies confirmed.** | Low | Launch: `atvi`, `gmi_logo`, `coduo_intro` |
| 3 | Call of Duty 2 | Its files have the same weakness | In build 5. **Intro movies confirmed.** | Low | Launch: `atvi`, `iw_logo`, `cod_intro` |
| 4 | Black Ops | Known fault, and the mod already changes HUD numbers | Stored numbers | Medium | "Executive Order", early on: hiding the body starts `mid_flashpoint_1` |
| 5 | Modern Warfare 2 | Surest method | About 23 bytes in the draw function | Low to medium | Launch: `IW_logo`. Then **New Game**: `intro_credits_load`, `trainer_load` |
| 6 | World at War | Its DLL is already in use | Black sides added to the movie picture | High | Launch: `Treyarch`, then the first mission: `intro_pac_load` |
| 7 | Call of Duty 4 | Learns from the two before it | As Modern Warfare 2 or World at War | Unknown | Launch: `IW_logo`, `atvi`, `cod_intro`. Then the first mission: `killhouse_load` |
| 8 | Modern Warfare 3 | Same function as Modern Warfare 2 | Rewrite of the draw function | Low to medium | Launch: `startup`. Then the first mission. |

**Second pass**

| | Game | Why here | Difficulty | Quick spot |
| --- | --- | --- | --- | --- |
| 9 | Black Ops II | Fix released. Confirm along the current playthrough. | Low | Any movie during a mission |
| 10 | Black Ops III | Fix released. Confirm along the playthrough. | Low | Start of the first mission |
| 11 | Ghosts | Its method is shared by the next two | High | Launch: `startup`, then `prologue_load` |
| 12 | Advanced Warfare | After Ghosts | High | First mission: `seoul_load` |
| 13 | Infinite Warfare | Last, because its protection makes it the least certain | High | `europa_load` |

## Movie lists of the four reinstalled games

Read from the files on December 26, 2026, before patching. All 210 movie files have the size that their own header states. What counts here is 1280 x 720. Special Ops, survival and Zombies movies are left out.

| Game | Launch | Loading movies, one per mission | Other movies to check | Leave alone |
| --- | --- | --- | --- | --- |
| Call of Duty 4 | `IW_logo`, `atvi`, `cod_intro` | 21, from `killhouse_load` and `cargoship_load` to `jeepride_load` and `airplane_load` | 19 named `_fade`, 1 to 5 seconds, at the start of a mission. `zakhaev_escape` in `launchfacility_b`. | `asad_speech_180`, `Killhouse_monitor1` |
| World at War | `Treyarch` | 15, from `mak_load` to `ber3b_load`. `intro_pac_load` is before the first, `outro_load` after the last. | None | None |
| Modern Warfare 2 | `IW_logo`, `legal` | 19, from `trainer_load` to `ending_load`. `intro_credits_load` is before the first. | `estate_fade`, `boneyard_fade` | `gulag_securitycam`, `afcaves_countdown_hires` |
| Modern Warfare 3 | `startup` | 19, from `prologue_select_load` and `sp_intro_load` to `sp_dubai_load` | `india_flashback_1_1` to `_5_1`, `payback_fade`, `ugv_startup`, `opening` | Small ones such as `castle_tv`, `dubai_pip01` and `london_football` |

- **Saves:** the World at War settings on the PC say that all 15 missions are unlocked. For the other three, no saves were found on the PC, so later missions may have to be unlocked again.
- **First start:** Call of Duty 4 and World at War have a setting that remembers whether the intro was played. So the long intro may play by itself only once. Do not skip it.
- **Live scenes, where scripts lock the view completely:** Call of Duty 4 has them in `cargoship`, `coup`, `hunted`, `scoutsniper`, `sniperescape`, `village_assault`, `ambush`, `icbm`, `jeepride` and `airplane`. World at War has them in `pby_fly` and `sniper`. This shows where to look, not how long the lock lasts. The scripts of the Modern Warfare 2 files looked at always leave some looking around. Modern Warfare 3 is not checked.

## Findings by game

### Movie builds of December 26, 2026, afternoon

The player saw stretched movies in Modern Warfare 2, Modern Warfare 3, Call of Duty 4 and World at War, and a stretched "Press Any Key" screen in Black Ops. **All five have a new patcher in their game folder. They are in release 0.5.1. The player confirmed the four movie fixes the same day: intro movies and the cutscenes they saw. The Black Ops screen was still stretched, see [the cause](BO1.md#press-any-key-screen). Patcher 2.3 fixed it, confirmed by the player on December 29, 2026.** The table shows the files of release 0.5.1. **Newer ones, from the same evening, are in the game folders and not released:** Modern Warfare 3 1.2 (`CC8DDDE3`), Call of Duty 4 1.2 (`2BFE5A46`), World at War 1.2 (`581475C3`), Black Ops 2.2 (`64E81376`), Ghosts 1.1 (`96CF83BB`) and Advanced Warfare 1.1 (`86AEBFB5`). The older patchers are in `bin/archive/from-game-folders-2026-12-26`, the older source in `bin/archive/before-movie-fix-2026-12-26`.

| Game | Method | Patcher, SHA-256 | Button |
| --- | --- | --- | --- |
| Modern Warfare 2 | EXE edit, 14 places in the movie function. Swaps width and height, so the bars move to the sides. | 1.1, `72E8BEA4...` | **Update patch** |
| Modern Warfare 3 | The same edit, 14 places | 1.1, `F0100541...` | **Update patch** |
| Call of Duty 4 | Its code is encrypted on disk, so an EXE edit is not possible. A new `ddraw.dll` widens the movie at the Bink library and fills the sides with black. The ratio stays an EXE patch. | 1.1, `086B3198...` | **Update patch** |
| World at War | The same movie code, inside its `faultrep.dll` | 1.1, `97056460...` | **Update mod** |
| Black Ops | In `XINPUT1_3.dll`: the menu `main_lockout` becomes black with its picture in 16:9. The moving fog on that screen is gone. | 2.1, `0997C1F1...` | **Update mod** |

- **Source:** `shared/Movies.cs` and the edit tables in the two Modern Warfare profiles, `shared/movies.h`, `shared/MovieFile.cs`, `games/COD4/movies`, `games/WaW/ratio`, `games/BO1/ratio`. Tests: `tests/movies.c` and `experiments/movie-fix-tests`.
- **Checked outside the games:** the two edited functions ran on copies in memory and gave 1280 black, 2560 movie, 1280 black. The Bink code ran with each game's own library: picture identical, sides black, nothing written outside the buffers. Install, update and restore work on copies.
- **If a movie looks wrong** in Call of Duty 4 or World at War, read `COD-Ultrawide-COD4.log` or `COD-Ultrawide-WaW.log` first. Each lists the movies it widened.
- **Screens narrower than 16:9** lose the bars above and below in Modern Warfare 2 and 3 while the patch is on.
- **Multiplayer:** `iw3mp.exe` would load `ddraw.dll` too. It does nothing there, but restore before playing online.
- **F12 in Call of Duty 4 and World at War** is the game's own screenshot key. In Call of Duty 4 at 5120 x 1440 it ended with `Hunk_AllocateTempMemory: failed on 22118416 bytes`. This is not our bug, but the player wants it fixed. **Version 1.2 of both mod files, not seen in the game yet:** `shared/hunk.h` gives the game 64 MB instead of 10 MB for temporary work. It watches the game reserve that memory, and changes the game's own note of the size only if it finds exactly one beside the address. Test: `tests/hunk.c`.

Addresses belong to the builds on each game's page. Check them again before use. Do not convert movie files in bulk, and do not use code from decompiled games.

**Call of Duty (2003) and United Offensive.** The player reported on December 26, 2026 that the intro movies did not play. **With build 7, on the same day, they confirmed them: right shape, black sides.**

- **Cause, from the files:** at sizes wider than 4:3 the engine paints the screen black over its own movies, so only the sound is left. By this reading it happens without the mod too, once such a size is set. In Call of Duty (2003) a movie can also be cut short on a fast PC.
- **Fix in build 7:** the black is drawn first, and the movie gets its 4:3 place with black sides. Build 8 has the same movie fix.
- **Still open:** no movie has been seen running to its end, because the log shows a key press during each one. So the fix for movies cut short is not confirmed. The movies later in the campaign have not been seen either.
- **Test:** start the game once, press nothing and let all three run. The log lists each movie, how long it ran and whether a key was pressed.
- **Build 8, not yet seen in the game:** it also shows the still pictures in 4:3 with black sides: main menu, loading, briefing, death and mission end. That is mostly [goal 4](POLISH-PASS.md#the-four-goals).
- **Details:** the [game page](COD1-UO-COD2.md#what-each-build-showed) and the test notes of [Call of Duty](../games/COD1/NOTES.md#movies) and [United Offensive](../games/UO/NOTES.md#movies).

**Their movies.** Call of Duty has four movies: the three at launch and `cod_end` after Berlin. United Offensive has seven: also `coduo_british`, `coduo_american`, `coduo_russian` and `coduo_outro`. `cgamex86.dll` has a setting named `cg_letterbox`. What it does here has not been checked.

**Call of Duty 2.** Seven movies: three at launch, then `movie_eastern`, `movie_africa`, `movie_europe` and `movie_victory`. All of them decode outside the game too. The original DLL stretches full-screen movies and can hide them the same way as in the first two games. **Build 5** draws what is waiting first and gives movies their 4:3 place with black sides. The player confirmed the intro movies with it on December 26, 2026. Open: whether they run to their end, and the four later movies. This mod writes no log of the movies, so the player has to look. See the [test notes](../games/COD2/NOTES.md#movies).

**Black Ops.** Loading movies follow the ratio that the mod sets. Mission movies are a HUD element of 640 x 480 with the material `cinematic`, in a list at `0x1A565A8`: 1024 entries of `0x84` bytes, x at `+0x00`, width at `+0x54`. At 32:9 the right values are x 160 and width 320. Fades use the same rectangle, so check the material.

- **White sides, a lead:** some scripts put a full-screen white layer up before or after a movie. It is set for `mid_flashpoint_1` and `mid_flashpoint_2` in "Executive Order", and after `mid_vorkuta_3` in "Vorkuta". If that layer stays behind the movie, the sides are white. Not proven. Look at these three first. The fix would turn the layer black only while the movie runs. See the [player's report](BO1.md#cutscenes).
- **Other mission movies:** `mid_cuba_1`, `mid_cuba_3`, `mid_vorkuta_2`, `mid_hue_city_2`, `mid_river_1`, `mid_rebirth_2`, and the `int_` movies of the interrogation scenes. Leave `int_screens` alone.

**Modern Warfare 2.** Movies always fill the width, through the function at `0x14000B830`. Swap the reads of the screen size at `0x14000B867` and `0x14000B88C`, turn the division at `0x14000B8BC` into a multiplication by the untouched 16:9 float at `0x140367BD0`, and swap where x and y, and width and height, are stored. Edits to code in this EXE are untested. Check `boneyard_fade` and `estate_fade`. Leave `gulag_securitycam` and `afcaves_countdown_hires` alone.

**World at War and Call of Duty 4.** Menus draw movies through owner-draw 277, which in Modern Warfare 2 calls the full-width function, so they likely stretch. Add the sides where the game calls the Bink movie library. World at War import slots: BinkGetRects `0x7EB41C`, BinkOpen `0x7EB42C`, BinkGetFrameBuffersInfo `0x7EB434`, BinkDoFrame `0x7EB444`. The result of BinkGetRects has to be widened too. Leave movies opened from memory, flag `0x04000000`, alone. World at War refuses a changed EXE, so use its DLL.

**Modern Warfare 3.** The draw function is at VA `0x1401A16F0` to `0x1401A1888`. It always uses the full width, works out the height as the smaller of H and W x pixel shape / 1.7778, and has bars only for the top and bottom. Rewrite it in place: width is the smaller of W and H x 1.7778 / pixel shape, with bars at the sides. The 16:9 number at RVA `0x3F7EC8` is shared, so leave it alone. Look at `india_flashback_1_1` to `_5_1` separately.

**Black Ops II.** Movies between missions are confirmed. In the player's session of December 26, 2026, the log shows two movies during a mission found and set to the right place, x 160 and width 320, for the first time. A copy of the log is in `games/BO2/archive`, on the player's PC only. The player has not said how they looked. One opening of 50 seconds at 2888 seconds had no movie that the mod recognized. It may have been a plain loading screen. Build 5 of December 28, 2026 paints the sides black and finds the later movies of the ending, not seen in the game yet. See the [test notes](../games/BO2/NOTES.md).

**Black Ops III.** The rules are on its [own page](BO3.md#how-the-mod-works). One text scene is not confirmed. A private recording build is the only patcher in the game folder now. Its steps are under [private test 1](BO3.md#private-test-1).

**Ghosts and Advanced Warfare, built on December 26, 2026, evening. Not seen in the game, not released.**

- **Method:** the code of both EXEs is encrypted on disk, so the fix is in `hid.dll`, which both games import. Advanced Warfare already had one. Ghosts gets a new one beside its EXE patch. It redirects six Bink functions in the import table, as in Call of Duty 4.
- **Pictures that are not movies** but made for 16:9 too (menu paintings, effects over the view): `shared/scene.rs`, see [Ghosts](Ghosts.md#pictures-made-for-169-patcher-13).
- **Source:** `shared/movies.rs` and `shared/hid_forward.rs`, `games/AW/ratio/hid.rs`, `games/Ghosts/movies/hid.rs`. Test: `tests/movies64.sh Ghosts|AW <work folder> [ratio]`.
- **Checked outside the games:** the real mod files ran in a stand-in program with each game's own library and movies, at 32:9 and 21:9. Pictures identical, sides black, nothing written outside. Movies that are not on the list stay unchanged.
- **Library layout:** Ghosts has the old buffer list, two frames of four planes of 24 bytes, flag first. Advanced Warfare has a newer one, three frames of five planes of 16 bytes, pointer first. The newer library also fills in buffers of its own, so the mod swaps those for wide ones. Infinite Warfare has three frames of four planes of 16 bytes.
- **Chosen in Ghosts:** all `_load` movies, `startup`, `carrier_intro`, `satfarm_transition_ghost`. **Not chosen, unknown whether they fill the screen:** `carrier_flashback_1` and `_3`, `carrier_test_2`, `loki_ending_train`, the `loki_rog_intro_` ones, `payback_fade`.
- **Chosen in Advanced Warfare:** all `_load` movies, the `chyron_text_` mission titles, `SHG_Logo`, `attract`, `democracy`, `power`. The titles have no transparency, so whether they lie over the scene has to be seen. Since 1.2 also `fusion_endlogo`, menu backgrounds and pop-up feeds, see [AW](AW.md#known-issues). Not chosen: `df_baghdad_irons_speech` and everything with "hud" in its name.
- **Not known until the first run:** whether each game accepts the changed import table and the wider buffer. If a game closes or complains, stop using this method there. The logs `COD-Ultrawide-Ghosts.log` and `COD-Ultrawide-AW.log` list every movie with its name, size and whether it got black sides.
- The full reports from December 24 are in `bin/archive/movie-research-2026-12-24` on the player's PC.

**Ghosts, Advanced Warfare and Infinite Warfare.** Bink 2 writes each frame into buffers that the game provides. Report a wider buffer, give Bink its own copy of the buffer table with shifted pointers, and fill the sides with black. With two Ghosts movies this worked outside the game. Advanced Warfare import slots: RVA `0xF7D40D8` to `0xF7D4170`. 69 of its 112 movies at 1920 x 1080 are menus or overlays, so choose by name. For Infinite Warfare any mod carries a [ban risk](IW.md#ban-risk-of-any-mod).
