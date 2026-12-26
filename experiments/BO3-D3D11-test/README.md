# Black Ops III picture mod

**Status, December 26, 2026: version 1.4 is released.** Its fixes for jumping icons and for fire, smoke and dust have not been seen in the game yet. Seven test builds and versions 1.1 and 1.2 ran in the game without a crash. The state, open points and all findings are on the [Black Ops III page](../../docs/BO3.md).

A `d3d11.dll` beside `BlackOps3.exe` passes every call to Windows' own file. It changes Windows' graphics objects in the running game, and nothing in the game's code, stored values or files. **If the game's protection reacts to it, stop. Do not work around it.** Ban risk: multiplayer and Zombies use the same EXE, so remove the mod before going online.

## What it does

The mod needs **Field of View at 120**. The installer sets it and puts the old value back on **Remove mod**.

The released build has no keys and records nothing. Only the private recorder build has these:

| Key | Effect |
|---|---|
| F9 | The whole fix off and on. It starts on. |
| F8 | The camera part off and on, while the fix is on |
| F10 | Records one frame in the game folder: drawing steps (`.csv`), a half-size picture (`.bmp`), the raw constant buffers (`.bin`) and the data of every HUD step (`.hud`). The names are `COD-Ultrawide-BO3-frame-<number>`. Numbers start at 1 again in each session and replace older files. |

`build.sh recorder` makes that build. **Never release it.** It also records by itself, 12 and 42 seconds after each loading screen, then every minute, and when parts in screen pixels are up, up to 24 times a session, and writes a trace of the wide HUD parts. In every build, `COD-Ultrawide-BO3-layer.log` shows the camera shape, its Field of View and how many HUD steps are narrowed.

`build.sh clips` makes a second private build, with no keys, that records whole clips by itself (`clips.h`, not in this repository). **Never release that one either.** See [private test 1](../../docs/BO3.md#private-test-1).

- **3D picture:** cameras in constant buffers of 3024 and 240 bytes are changed by the rule on the Black Ops III page. Values under 0.15 are left alone, because blur steps use the same pattern.
- **HUD and menus:** each step onto the final picture after the opaque full-screen step gets its own place. The rules are in `hud.h` and on the Black Ops III page.
- **Pointer:** moves over the whole screen in menus (`pointer.h`).
- **Fire, smoke and dust:** their places on the screen are corrected before they are painted (`sprites.h`).

## Reading a frame file

- `camera` rows are 4x4 blocks that look like a camera. `shape` is 1.7778 for 16:9 and 3.5556 for 32:9. The main menu and one level showed 1.7778. Matches with scale 0.0125 belong to blur steps. While the fix is on, the rows show the game's own values, before our change.
- Drawing rows give the target's size, whether depth and blending are on, the drawn area and a fingerprint of each shader. HUD steps should be late, without depth and with blending.
- Not recorded: draws whose count comes from the graphics card, compute steps and partial copies.

## Known limits

- Windows rewrites each drawing context's method table after every frame, so changing entries there does not last. The recording swaps in a table of its own for one frame. This was found with the stand-in.
- Drawing contexts are followed only if they are made after the layer loads, up to 64.
- Floating icons are recognised by their numbers, so some may be missed. Those are narrowed as before.
- Frames without the opaque full-screen step, perhaps loading screens, are not narrowed.
- Turning F9 off leaves our window message handler in place, but it then only passes messages on.

## Build and test

1. `build.sh` makes `bin/d3d11.dll`. It needs MSYS2's mingw64 gcc and Python.
2. `build-installer.ps1` makes `bin/BO3-Ultrawide-patcher.exe` from the shared menu.
3. `test/run.sh` runs the layer in a hidden stand-in program, 27 ways: 0 failed. It checks the narrowed HUD, the full-width 3D picture, the changed and unchanged cameras, the pointer, a 16:9 screen where nothing may change, a recording, and that the drawing state is put back. `test/read_hud.py` reads a `.hud` file, and `test/hud_check.c` runs the HUD rules over recordings. `test/icons.c`, which `run.sh` starts first, moves icons like a turning camera and counts parts out of place.
4. `test/installer.ps1` checks the installer on a made-up game folder: 45 checks, 0 failed with the older builds from the local archive, 38 without.
