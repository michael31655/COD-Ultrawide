# Cutscenes: method for all games

Per game: movie names, addresses, state and open points are in the game file. Here is only what is shared.

## Which kind is it?
Choose movies by name or by how they are drawn, never "all movies", because of kind E.

| Kind | How to tell | Right result | EXE edit (MW2, MW3) | Mod file (COD4, WaW, BO1, BO2, Ghosts, AW, BO3, IW) |
| --- | --- | --- | --- | --- |
| A. Movie at launch, loading, between missions | Video file, played by a menu or loading screen | Original shape, black sides | Change the movie drawing function so it keeps the shape | Change the stored place and size; if there is none, add black sides where the game hands over the movie picture |
| B. Movie during a mission | Video file, started by the mission script | Same; fades and flashes stay full width | Often the same function, check it | Find the HUD element that shows it, give it the right place and size |
| C. Live scene, only watched | No video file, no moving or looking around | 16:9 with black sides | Not possible with a changed number, needs a DLL | Notice that the scene runs, cover the sides |
| D. Live scene with control | No video file, you can move or look around | Full width, leave alone | - | - |
| E. Video as part of the picture | Screens in the world, menu backgrounds, overlays | Leave alone | - | - |

- COD1, UO, COD2: the movie fix is part of the edits in their DLLs.
- At 5120 x 1440 a 16:9 movie is 2560 wide with 1280 black on each side; a 4:3 one (COD1, UO, COD2: stored as 512 x 512, most likely made for 4:3, GUESS) 1920 with 1600.
- Every movie must play, intro movies included, with the mod just as without it. Nothing normally hidden may show.
- **Kind C:** only BO3 has a fix (a sudden cut to a narrower camera with no menu open). Other games lock the player with `freezecontrols`, `playerlinktoabsolute` or a separate camera: leads for a signal, no method proven. `playerlinktodelta` usually still lets you look around: treat as D. Live scenes get wider with our fixes and can show waiting characters or missing scenery.

## Routine for a game
1. From the files, without the game: list every movie with size, when it plays, kind; check the files are complete; list scripted scenes with a locked player as C or D; compare what our mod changes with what starts the intro movies.
2. Player, one short start with the mod: intro movies without skipping, then the quick spot. Does each play? Stretched, cropped, right? What is at the sides? A missing movie: once more without the mod; missing there too means the game's own fault.
3. Propose the fix, build after a yes, start with one movie, test outside the game. A DLL mod logs each movie and its place, so no screenshots are needed.
4. Player: same spot, plus a bit of play to see HUD and picture unchanged. The rest is ticked off during the playthrough; for a finished campaign, jump to the missions. A finished playthrough does not exempt a game from the cutscene check.

Done: every movie on the list played in its original shape with black sides, watched live scenes show nothing hidden, scenes with control full width, player confirmed. The README lists a cutscene problem until it is SEEN fixed in the public download.

Do not convert movie files in bulk. Do not use code from decompiled games. Addresses belong to the build named in the game file: check again before use.

## The two Bink methods
**Bink 1, `shared/movies.h` (COD4, WaW, inside their DLLs).** Menus draw movies through owner-draw 277. Their code is encrypted, so the movie is widened at the Bink library and the sides are filled with black.
- `MOVIE_GAP` is 11 for COD4, 12 for WaW: their Bink versions differ in the movie structure.
- Call `watch_movies` only after Steam has decrypted the game's code. Hook `BinkOpen` last, it starts the rest.
- `Buffers` lists the planes Y, cR, cB, A. Black is 0 in Y, 128 in cR and cB. The side width in cR and cB must be a multiple of 16. The result of `BinkGetRects` must be widened too.
- The game may move its buffers between frames: `place` runs before every frame.
- Every 16:9 movie at least 640 wide gets black sides, also from memory. With flag `0x04000000` the first argument of `BinkOpen` is the movie's data, not a name: do not print it. Screens inside missions are 180 wide or less.
- The log lists each movie it widened. Read it first if a movie looks wrong.

**Bink 2, `shared/movies.rs`, `shared/hid_forward.rs` (Ghosts `games/Ghosts/movies/hid.rs`, AW `games/AW/ratio/hid.rs`).** Bink 2 writes each frame into buffers the game provides. Six functions are redirected in the import table; the mod reports a wider buffer, gives Bink its own copy of the buffer table with shifted pointers and fills the sides with black. Both games accept the changed import table and the wider buffer.
- Buffer list: Ghosts two frames of four planes of 24 bytes, flag first. AW three frames of five planes of 16 bytes, pointer first, and the library also fills in buffers of its own, so the mod swaps those for wide ones. IW three frames of four planes of 16 bytes.
- With flag `0x00800000` the first argument of `BinkOpen` is an open file handle, not a name.
- `story_in_memory`: a movie in memory has no name, its sound tracks identify it. Movies between missions have 22 or more (one set per language), logos 4, no menu background or world screen has either. Count at `+40` of the file header; bit `0x100000` at `+36` means transparency.
- `on_close` clears the entry before it calls the library, because another thread can get the same address for its next movie. The buffer list and our buffers must stay until the library has closed.
- Pictures that are not movies but made for 16:9: `shared/scene.rs`.

**EXE edit (MW2, MW3), `shared/Movies.cs`:** 14 places in the movie function; swaps width and height so the bars move to the sides. Screens narrower than 16:9 lose the bars above and below while the patch is on.

TESTED: edited functions run on copies in memory gave 1280 black, 2560 movie, 1280 black. The Bink code ran with each game's own library and movies (Ghosts, AW at 32:9 and 21:9): picture identical, sides black, nothing written outside the buffers, unlisted movies unchanged. Tests: `tests/movies.c`, `experiments/movie-fix-tests`, `tests/movies64.sh Ghosts|AW <work folder> [ratio]`. Research reports of 2026-12-24: `bin/archive/movie-research-2026-12-24`.

## Movie lists read from the files (2026-12-26)
COD4, WaW, MW2, MW3: lists are in the game files. All 210 movie files have the size their header states, 1280 x 720 is what counts, Special Ops, survival and Zombies movies are left out. No saves for COD4, MW2 and MW3 were found on the PC then, so later missions may have to be unlocked again. COD4 and WaW remember in a setting whether the intro was played, so the long intro may play by itself only once: do not skip it.
