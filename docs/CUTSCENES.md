# Cutscenes at ultrawide

**Status:** Black Ops II and Black Ops III have a fix that is confirmed in part. For the other games this is research only, from December 24, 2026. It comes from game files and public sources, and nothing was built or run in a game. This work is [needed for 1.0](POLISH-PASS.md) since December 26, 2026. Discuss the method with the player before writing code.

**Goal:** cutscenes keep their original shape, even if that leaves black sides. Gameplay keeps the full width. A 16:9 movie on a 5120 x 1440 screen shows at 2560 x 1440 with 1280 pixels of black on each side. The player should never see things that would normally be hidden at the correct aspect ratio.

**Not covered here:** scenes that the game draws live. This page is about movie files. See [what goal 3 means](POLISH-PASS.md#what-goal-3-means-for-the-work).

**Suggested order:** Modern Warfare 3, Modern Warfare 2, Black Ops, World at War, Call of Duty 4, Ghosts, Advanced Warfare, Infinite Warfare. Start each game with one movie. Do not convert movie files in bulk, and do not use code from decompiled versions of the games.

| Game | Can it be fixed? | State |
| --- | --- | --- |
| Black Ops II | Yes | **Released.** Movies between missions confirmed by the player. A movie inside a mission has not been seen yet. See the [test notes](../experiments/BO2-DLL-test/README.md). |
| Black Ops III | Yes | **Released** as part of the [mod](BO3.md). One text scene is not confirmed. |
| Modern Warfare 3 | Very likely | Method known, code read |
| Modern Warfare 2 | Very likely | Method known, code read. Edits to code in this EXE are untested. |
| Black Ops | Probably | Some movies already look right with the mod. A couple have very bright white sides. |
| World at War | Probably | Method known, not tried |
| Call of Duty 4 | Probably | Not checked, the game was not installed |
| Ghosts | Probably | Method worked outside the game with two movies |
| Advanced Warfare | Probably | Same method as Ghosts, not tried |
| Infinite Warfare | Uncertain | Same method. The policy risk is the player's decision. |
| First three games | Not researched | |

## Findings by game

Addresses belong to the builds listed on each game's page. Check them again before using them.

**Modern Warfare 3.** The function that draws movies is at VA `0x1401A16F0` to `0x1401A1888`. It always uses the full width, works out the height as the smaller of H and W x pixel shape / 1.7778, and has bars only for the top and bottom. The fix is to rewrite it in place: width is the smaller of W and H x 1.7778 / pixel shape, with bars at the sides. The 16:9 number at RVA `0x3F7EC8` is shared, so leave it alone.

**Modern Warfare 2.** The same function is at `0x14000B830`. Swap the reads of the screen size at `0x14000B867` and `0x14000B88C`, turn the division at `0x14000B8BC` into a multiplication by the untouched 16:9 float at `0x140367BD0`, and swap where x and y, and width and height, are stored. That is about 23 bytes.

**Black Ops.** Loading movies follow the ratio that the mod sets. Movies inside a mission are a HUD element of 640 x 480 with the material `cinematic`, in a list at `0x1A565A8` with 1024 entries of `0x84` bytes, x at `+0x00` and width at `+0x54`. At 32:9 the right values are x 160 and width 320. Fades use the same rectangle, so check the material. The white sides are described in the [Black Ops notes](BO1.md#cutscenes).

**World at War and Call of Duty 4.** Menus draw movies through owner-draw 277, which in Modern Warfare 2 calls the full-width function, so they likely stretch. The place to add the sides is where the game calls the Bink movie library. In World at War the import slots are BinkGetRects `0x7EB41C`, BinkOpen `0x7EB42C`, BinkGetFrameBuffersInfo `0x7EB434` and BinkDoFrame `0x7EB444`. The result of BinkGetRects has to be widened too. Leave movies opened from memory, flag `0x04000000`, alone.

**Ghosts, Advanced Warfare and Infinite Warfare.** Bink 2 writes each frame into buffers that the game provides. Report a wider buffer, give Bink its own copy of the buffer table with shifted pointers, and fill the sides with black. In Advanced Warfare the import slots are RVA `0xF7D40D8` to `0xF7D4170`. Choose movies by name, because 69 of its 112 movies at 1920 x 1080 are menus or overlays.
