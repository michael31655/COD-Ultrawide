# State and open tasks

The only place for build numbers, hashes, what is confirmed, and open work. Last checked 2026-12-30.

**Everything built waits for the player's look.** The newest installers are in the game folders (copies in `bin/<ID>/`), not released, only their source is on GitHub. Public release: 0.5.2 (files in `games/<ID>/`). The games keep the mod last installed until the player clicks **Update mod** or **Update patch**.

## State
Marks: 1 world, 2 HUD, 3 cutscenes, 4 menus, C campaign finished with the mod (bugs that do not stop progress are allowed). `+` met in everything SEEN so far, `x` a known fault, `?` not or only partly checked. A built fix changes no mark; only the player's report does. Most marks come from short tests at 5120 x 1440 and can change when more is played. Hashes: first 8 digits of SHA-256. A mod file's hash is the built file's; installers write ratio and FOV into their copy (not BO3), so the one in a game folder has another hash.

| Game | Public 0.5.2 | Newest | 1 2 3 4 C | New since 0.5.2, not SEEN |
| --- | --- | --- | --- | --- |
| COD1 | 0.9 `6AC9EA63` | 0.6.0 `59846CE2` | + + ? ? ? | Borderless |
| UO | 0.9 `1957B654` | 0.6.0 `F65ED0D0` | + + ? ? ? | Borderless |
| COD2 | 0.6 `F20FFF68` | 0.6.0 `48E58901` | + + ? ? ? | Borderless |
| COD4 | 1.4 `A6142497` | 0.5.1 `6E8C6B6A`, `ddraw.dll` `E7780F12` | + x ? x ? | F12 fix, hard lines, borderless |
| WaW | 1.3 `0D55BFE5` | 0.6.0 `1C78F0ED`, `faultrep.dll` `3115EDEC` | + ? ? x ? | Hard lines, borderless |
| MW2 | 1.2 `36E9099B` | 0.8.0 `ED826E2F` | + x ? ? + | Hard edges, borderless |
| BO1 | 2.4 `A1AF3B77` | 0.8.1 `2FEFC818`, `XINPUT1_3.dll` `45FFB3F2` | + + x ? + | Black movie sides, borderless |
| MW3 | 1.3 `BE796FCE` | 0.8.0 `7BAB3250` | + x ? x + | Hard edges, borderless |
| BO2 | 1.2 `55076082` | 0.8.0 `BB7AE715`, `faultrep.dll` build 6 `142C073C` | + x x ? + | Only the number |
| Ghosts | 1.5 `7C1D5F87` | 0.8.0 `06C39535`, `hid.dll` `40611B42` | + x + x + | FOV in the game's menu, borderless |
| AW | 1.5 `06D99B89` | 0.5.0 `3D289692`, `hid.dll` `723938C7` | + x ? x ? | Refresh rate, green edge, FOV in the menu, less memory, long log, borderless |
| BO3 | 1.4 `94FD4A76` | 0.4.0 `91A6780D`, `d3d11.dll` `C3D2C341` | + x ? + ? | Borderless |
| IW | 1.1 `3DD10B09` | 0.6.0 `6C84D687` | + + ? ? ? | Only the number |

- **Also in 0.5.2 and not SEEN:** FOV slider in MW2, MW3, BO1, Ghosts, AW (SEEN to work in COD1, UO, COD2, COD4, WaW); BO2-2 to BO2-4; Ghosts-1, 4, 5 and Ghosts-2 on an unpatched game; AW-2 to AW-8; BO3 icons, fire, smoke, dust, ammo count, first frame of the text scene; MW3's HUD fix without its own button.
- **Mod files that did not change keep their old number in the log:** BO2 1.2, BO3 1.4.0, IW 1.1, "build 8" in COD1 and UO. They take the new number with their next change.

## Numbers
Each game has its own number below 1.0 since 2026-12-29: "about even with how close they are to finished and ready for a true 1.0". 0.4 main fix works, large parts unsure; 0.5 works in short tests or part of the campaign, a known problem without a fix; 0.6 short tests good, no known open problem, campaign not played; 0.8 campaign finished, known points left; 0.9 all known points confirmed; 1.0 meets the four goals and the player calls it done. The last digit goes up with every build. It stands in `AssemblyVersion` in `games/<ID>/<ID>-Ultrawide.cs`, and in `hid.rs`, `ddraw.c`, `faultrep.c`, `xinput1_3.c`, `version.rc`.

## Waiting for the player
They test when they have time. First **Update patch** or **Update mod**.

| Game | Do | Look at |
| --- | --- | --- |
| Any with the box | Tick **Borderless fullscreen** | List in `docs/BORDERLESS.md` |
| COD4 | Crew Expendable; aim the Javelin once; F12 once after a checkpoint | Mask edge, Javelin sides dark with locks and icons in place, dark layer behind options; F12 does not stop the game. Then the "Work memory" log lines |
| WaW | Main menu for a minute, a mission | Smoke covers the screen, black bars of the objectives screen reach both edges, no new hitches |
| MW2, MW3 | Main menu, a pop-up, mission list, Javelin once; MW2 Contingency with the mask | No straight edge at 16:9; locks, icons, text at their usual place |
| MW2, MW3, BO1 | Set an FOV, start a new mission | Wider; in BO1 still after the next mission starts |
| BO1 | "WMD" into its second part, or "Payback" or "Rebirth" after the mission before; the movie in "Executive Order" | Loading movie sides black? Movie during the mission stretched? |
| BO2 | A mission set in the modern day | BO2-2 to BO2-4; mission title; a movie during a mission, then the log |
| Ghosts | Load the kept save `skyway` (save points, `docs/SHARED-CODE.md`) | Menu picture, water after the glass breaks, beach, FOV line in Advanced Video in both menus. The helmet needs a space mission. Screenshots of three views, list in `docs/Ghosts.md` |
| AW | A long session with Alt+Tab once or twice | AW-2 to AW-9, FOV line, refresh rate, menus readable in borderless. **Then read `COD-Ultrawide-AW.log` or `-previous.log`** (`docs/AW.md`, slowdown) |
| IW | Nothing to install | Opening movie, campaign menu background and first movie between missions: stretched, or 16:9 with black sides? Hints, subtitles, mission map, gun |
| COD1, UO, COD2 | Press nothing at the start | Intro movies to their end, mouse on menu buttons, briefing, death and mission end pictures |

**Questions saved for the next testing round** (builds stay as they are until then):
- Ghosts: was the water at the ending right too, when the glass breaks? ("the water effect" was confirmed without a scene.)
- AW: is it okay that pop-ups keep their own shape and the launcher fills the whole screen? Recommended; fallback for the launcher is 16:9 with black sides.
- BO1, BO2: do the campaign menus show an FOV slider, and does its value hold after a mission loads?
- In which game did they see the hard visor lines? If IW: its helmet lines, `docs/IW.md`.

## To 1.0
Every game meets the four goals (`AGENTS.md`) and was played through with the mod. Cutscenes and the first three games count since 2026-12-26.
- [ ] Playthroughs left: AW (being played); COD1, UO, COD2, WaW; IW (the player says when done); COD4 **towards the end of testing**, do not wait for it; BO3 **on hold**, skipped until it gives a better experience. Along the way: HUD with scopes, hints, subtitles; one movie, one live scene; main and pause menu. A screenshot of anything odd is enough. A new build needs a new test; for a finished game ask whether it also needs a new playthrough.
- [ ] Fix the `x`, check the `?`. One game at a time, one cutscene or menu first.
- [ ] Live scenes that are only watched: a way to cover the sides. Only BO3 has one, no method researched for the others.
- [ ] Trim or remove the logs when the playthroughs are done (ten mods write one in the game folder, not COD2, MW2, MW3; nothing is sent).
- [ ] Last: ask the player, then publish 1.0.0.

## Upkeep
- [ ] Run the full test suite on Windows (needs PowerShell 7) and record the number in `docs/SHARED-CODE.md`.
- [ ] Before the next release: rebuild all 13 into `bin`, test the exact files, copy them to `games/<ID>/`.
- [ ] After the combined test, maybe: let other installers correct a saved fullscreen size of another shape, as AW's does, COD4 first. Small windows would need a ratio that follows the window.

## Maybe later, ask first
- FOV in the game's own menu for more games: "lets just set that aside as a maybe in our box of things to do once all testing is done and the games are in a good place". Not looked into whether they can. AW's and Ghosts' option and the installer slider stay.
- BO2: the crosshair shaking on the river barge is dropped (the player puts it down to about 120 frames per second; cause not proven).
- **Modern Warfare (2019):** left out. [Activision's policy](https://support.activision.com/modern-warfare/articles/call-of-duty-modern-warfare-security-and-enforcement-policy) bans software that changes game data, no exemption for the campaign, bans can apply across games. The reported distortion at the edges is probably normal for a wide view, a lower FOV reduces it (not checked).
