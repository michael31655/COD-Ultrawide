# Black Ops III (2015) campaign DLL test build

Test build, source only. Not released, and not part of the project's `build.ps1` or `release.ps1`. **It crashed the game in its first test.** Do not offer it as a download.

**Result, December 25, 2026:** with 32:9 installed, the first run crashed after the intro movies, before the main menu. The log shows the value at `0x02F28C90` changed 3 seconds in and the window at 5120 x 1440. About 25 seconds later the game jumped to an address outside every loaded file (exit code `0xC0000005`). The next run, without the mod, lasted two minutes, updated the campaign save and exited normally. So the mod is almost certainly the cause. The crash dump fits a reaction by the game's protection, which is likely but not proven. This build is dropped: leave the mod off, skip **Check only** and do not work around the protection.

**Without the mod at 5120 x 1440**, measured from the player's screenshots the same day: one mission scene is correct, with more view at the sides. Menus, on-screen icons, the main menu character and a hangar-like room are stretched to twice their width. A later test showed that the room is the safehouse, `cp_sh_mobile`. What makes some scenes stretch is unknown. No mission HUD was visible in the shots. The game has no aspect ratio setting. The player turned down black bars and wants a real fix. That is now [a different mod of our own](../../docs/TODO.md#black-ops-iii-mod).

## Ban risk

Campaign, multiplayer and Zombies share one EXE, so the mod cannot tell them apart and stays loaded online. [Activision's policy for this game](https://support.activision.com/call-of-duty--black-ops-iii/articles/call-of-duty-black-ops-iii-security-enforcement-policy) counts software that deliberately changes game data on disk or in memory as unauthorized. Penalties go up to a permanent online suspension and a stats reset. Whether offline campaign play is exempt was not confirmed: the page did not load fully, so this comes from search excerpts. Steam's own anti-cheat for this game was not checked either.

- Play only the campaign, with the game's internet access blocked. Remove the mod before unblocking it.
- On December 24, 2026 the player's PC already had an active outbound firewall block for `BlackOps3.exe`. It does not block Steam itself.
- The block lowers the risk. It does not remove it.
- Any public release needs a clear warning.

## Why a DLL

`BlackOps3.exe` is encrypted on disk and holds no readable 16:9 value, like Advanced Warfare. This build uses the method the player confirmed there: a DLL the game already loads by name changes one stored number after the game has unpacked itself. No game code is changed, in the file or in memory, and `BlackOps3.exe` stays original.

The installer was moved from the game folder to `archive/` on December 25, 2026.

If the game rejects the DLL or closes itself, stop there. Do not look for ways around the protection.

## What it does

| Part | Detail |
|---|---|
| File | `hid.dll`, 64-bit, beside `BlackOps3.exe`. The game imports 12 functions from it by name. `dxgi.dll` stays free for ReShade. |
| Passed on | All 47 functions Windows exports. |
| Change | One float in `.rdata`, 16:9 to the chosen ratio. With several copies, only the one that the game's code reads. If that is not clear, nothing is changed. The page is made read-only again. |
| Check only | The last entry in the installer's list. The DLL loads and writes its log but changes nothing. |
| Timing | After at least 9 of 12 encrypted samples have changed and the area has stayed the same for half a second. Gives up after two minutes. |
| Check | EXE name, time stamp and image size of Steam build 24784313. The game loads at a random address, so the base is read at run time. |
| Log | `COD-Ultrawide-BO3.log` in the game folder, overwritten at each start. |

That the game has one such value, and that it controls the picture or HUD, is an inference from Advanced Warfare. It cannot be read on disk.

## Not known yet

- Whether the game starts and stays open with the DLL. [Another mod's users](https://github.com/Callum-Bell/BO3-Mod-Check-Patch/issues/4) reported about half of launches failing after a 2026 update. The report blames a loader that edits the game's import table and pauses its threads during startup. This DLL does neither, but that explanation is unverified.
- Whether changing the value helps. Reports say missions already look right at ultrawide, while the HUD, menus, hub areas and movies stretch. The change could fix those, do nothing, or make missions look wrong.
- Prerecorded movies. This build does nothing for them.

## Test plan

1. Confirm the firewall block is still on. Start the campaign without the mod at 5120 x 1440. Take screenshots of a mission with the HUD, a hub area, the pause menu and a cutscene.
2. Close the game. Open `BO3-DLL-test-installer.exe`, choose **16:9, Check only** and click **Install mod**. Start the game about five times. If it fails to open only with the mod, click **Remove mod** and stop.
3. Copy `COD-Ultrawide-BO3.log` somewhere safe, because the next start overwrites it.
4. Choose **32:9**, click **Change ratio** and take the same screenshots. Play at least ten minutes and die once.
5. Click **Remove mod** before going online.

To undo without the installer, close the game and delete `hid.dll`. The log can be deleted too.

## Reading the log

1. `16:9 values found` says how many there are. `Changed and read back correctly.` or `Check only` says what was done.
2. `code references` should be at least 1 for the value.
3. `Still running.` appears once a minute, so the last line shows roughly when the game closed.
4. `The game put a different value back.` means the change did not last.
5. `in game data` lines show where the game keeps its window size, its ratio and a 1280 x 720 layout. They are the starting point for a HUD fix that only changes stored numbers.

Also read the exit code in Steam's `logs/gameprocess_log.txt`.

## Files

- `mod/`: DLL source and build script. Uses Rust, like `games/AW/ratio`.
- `BO3-DLL-test.cs`, `build.ps1`: the installer. It uses a generated copy of `shared/Menu.cs`. The shared file is unchanged.
- `test/run.ps1 -Stock <original EXE>`: runs the DLL in a stand-in program with the game's memory layout. None of the game's code runs. `-Cases t` runs the two-minute case, which can go alongside with its own `-Work` folder.
- `test/installer.ps1 -Stock <original EXE>`: tests the installer on copies. No window is shown. Run it after `run.ps1`, not at the same time: the stand-in is also called `BlackOps3.exe`, and the installer refuses to work while that runs.
