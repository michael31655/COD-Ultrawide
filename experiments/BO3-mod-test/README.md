# Black Ops III campaign mod: tests 1 to 3

**Dropped on December 25, 2026.** The player chose one mod of our own instead. See the [Black Ops III page](../../docs/BO3.md). Do not offer this route again. The source stays for learning how the game works.

- **Test 1** loaded in the campaign. Its result is below.
- **Test 2** stopped with a script error when loading a mission, because it called `PrintLn`, which only works in developer mode.
- **Test 3** is test 2 without that call. `build.ps1` now stops if a script uses a function that the game's own scripts never use outside developer blocks. It was never run.

This mod fixed nothing. It looked for what differs between the stretched safehouse and the correct first mission.

## Test 1 result

| | Safehouse `cp_sh_mobile`, stretched | First mission `cp_mi_eth_prologue`, correct |
|---|---|---|
| Picture shape | 1.7778 | 1.7778 |
| Field of view | 64.306 | 64.306 |
| Extra cameras | 0 | 0 |
| 40 x 40 box | 120 x 120 pixels | 120 x 120 pixels |

The main menu is stretched too. Our text does not run there. The cause was found later with our own mod: the stretched scenes use a 16:9 camera on the whole picture.

## What test 3 would have done

Test 3 was never run and will not be. The source shows how to read game settings from a script.

1. After spawning, wait 12 seconds and read 580 game settings, whose names are in `cod_uw_names.gsc`.
2. On a second map, list up to 18 settings that differ.
3. In a safehouse, set `r_extracam_custom_aspectratio` to 3.5556 for 6 seconds, three times, and put it back each time.
4. Turn on the game's own log with `logfile 2`. Whether the retail game writes that file is not known.

The setting names come from a public Black Ops 2 list, matched against the name hashes in the crash dump from the dropped DLL build. 1,335 of about 3,750 settings have a known name, so test 3 could have missed some.

## Build

`build.ps1` is not in the repository, because it contains a few lines of the game's own script.

`build.ps1` copies the official template and `mod/` to `mods/cod_ultrawide_test` in the Mod Tools folder, updates the tools' asset index and runs the official linker. The result goes to `bin/zone`. Then `build-installer.ps1` packs those files into `bin/BO3-Ultrawide-patcher.exe`, using the shared menu without changing it. `test/installer.ps1` checks the installer on a made-up game folder: 32 checks, 0 failed.

The build adds one line to copies of two stock scripts, `clientids_shared.gsc` and `load_shared.csc`, so every campaign map loads ours. The copies are made at build time. Do not put Treyarch's scripts in the repository.

## Installer

- It sits beside `BlackOps3.exe` and only checks that the file is there. It never opens the EXE, saves or other mods.
- It writes only the files it ships, and removes only those. A folder is deleted only when empty.
- It recognizes the folder by the name in `workshop.json`, so it also handles the copy first placed by hand.
- It refuses to change anything while the game runs.
- It could not turn the mod on. That is done in the game's **Mods** menu.

## Removed from the game

The mod and the save it made for itself, `players/mods/cod_ultrawide_test`, were taken out of the game on December 25, 2026. Copies are in `archive` on the player's PC. The normal saves were also copied to `players - backup 2026-12-25` in the game folder before the test.

## Findings about the HUD files

- **Lua needs L3akMod.** The official linker stops with `Lua not supported`.
- **Files to change**, from the tools' asset lists: `ui/uieditor/menus/hud/t7hud_cp.lua`, `ui/uieditor/widgets/hud/safeareacontainers/t7hud_safeareacontainer_back.lua` and `..._front.lua`, and `ui/lui/luiroot.lua` for menus. The tools list them but do not include their source.
- **No setting for the stretched scenes was found** in the tools' scripts, documents or asset definitions.

## Licence

The [Mod Tools licence](https://store.steampowered.com/eula/455130_eula_0) allows sharing mods only free of charge, and only for use with the retail game. Nothing from this mod is released.
