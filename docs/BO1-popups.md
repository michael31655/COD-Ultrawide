# Black Ops campaign: on-screen prompts and horizontal centering

**In the game:** the player reported on December 25, 2026 that the pop-up text they saw off-center before is fixed with the released mod.

The rest of this page is the analysis from before that report. It reads game files only, and nothing in it was checked in the game. It expected the mod to leave these prompts unchanged, so treat its list as places to look, not as known faults. See the [Black Ops handoff](BO1.md).

1 unit = 3 px at 5120x1440. Virtual width: 1706.67 units at 32:9 (center 853.33), 853.33 at 16:9 (center 426.67).
Negative error = left of center, positive = right. Paths are inside the fastfiles.

## How x is resolved (stock.exe, 0x5CD7B0 and 0x4B8880)
| horzAlign | Origin at 32:9 | Note |
|---|---|---|
| subleft (0) | 1600 px, left edge of the centered 4:3 box | x=320 is the TRUE center. Unset horzAlign is taken to be this (inferred) |
| left (1) | 0 px | a guessed x drifts 426.67 units (1280 px) further left than at 16:9 |
| center (2), center_safearea (7), user_center (9) | true center | |
| right (3), user_right (10) | 5120 px | |

## Script text width (0x779060, 0x7795A0)
- The key name is expanded into the string first, and that string is measured. alignX center subtracts 0.5 x width; the result is rounded to a whole pixel.
- Width is divided by a pixel-aspect number (0x2EE7534). In full screen with r_aspectRatio "auto" this is height x ratio / width, using the ratio at 0xB613CC, the same number the mod sets.
- Patched to 32:9 at 5120x1440 it is 1.0, so centering is right. Unpatched it would be 0.5.

## A. Live and off-center: Hue City only
alignX left, horzAlign left. Widths measured from the game's smallFont metrics with key "F"; other fonts change them by about 10 units at most.
| Script : line | Function | String | Text | x, y | Scale | Width | Error 32:9 | Error 16:9 |
|---|---|---|---|---|---|---|---|---|
| maps/hue_city_event2.gsc:1126 | aagun_fall | HUE_CITY_C4_PLANT | Hold [F] to plant explosives | 300, 200 | 1.25 | 134 | -486 u / -1458 px | -59 u |
| maps/hue_city_event3.gsc:1356 | get_to_boat_display | HUE_CITY_GET_TO_BOAT | Get to the boat! | 312, 30 | 1.9 | 117 | -483 u / -1449 px | -56 u |
| maps/hue_city_event3.gsc:1358 | get_to_boat_display | number | countdown, e.g. 19.5 | 356, 55 | 1.5 | 28 | -483 u / -1450 px | -57 u |
| maps/_chopper_support.gsc:722 | target check | HUE_CITY_TARGET_TOO_CLOSE | Target too close | 305, 265 | 1.25 | 80 | -508 u / -1525 px | -82 u |
| maps/_chopper_support.gsc:735 | target check | HUE_CITY_TARGET_IS_FRIENDLY | Target is Friendly | 305, 265 | 1.25 | 86 | -505 u / -1516 px | -79 u |
| maps/_chopper_support.gsc:668 | target check | HUE_CITY_TARGET_TOO_CLOSE | Target too close | unset=0, 25 | 1.25 | 80 | -813 u / -2440 px | -387 u |

Error = x + width/2 - center. Longer key names widen the text and move its middle right by half the added width.

## B. Centered groups whose text is not centered (engine-drawn)
| Prompt | Code | Layout | Text alone |
|---|---|---|---|
| Mantle: "Press SPACE to" + 40-unit icon | 0x77D640 | text+icon group centered | -20 u / -60 px, icon on the right |
| Mount | same formula | no icon draw seen | possibly -20 u / -60 px |
| Interaction hint with same-line icon | 0x77C8F0 | group centered after key expansion | half the icon width left, icon on the right |
| Weapon pickup/swap with weapon name | 0x77C8F0 | text+name centered, icon centered on its own line | centered |

## C. Cuba and its lead-in
All center/center with x 0 or unset unless noted.
| Script : line | String | Text |
|---|---|---|
| cuba_bar:246 | CUBA_HINT_ADS | Press [..] to aim down sight |
| cuba_street:865 | CUBA_HINT_ALT_WEAPON | ...to use the M203 Grenade Launcher |
| cuba_street:2384 | CUBA_HINT_DRIVE_REVERSE | Hold ... to reverse |
| cuba_street:2397 | CUBA_HINT_DRIVE_FORWARD | Hold ... to drive |
| cuba_compound:837 | CUBA_CONTEXTUAL_MELEE_HUD | Press ... behind guard to take him out |
| cuba_airfield:1471 | CUBA_AIRFIELD_RAPPEL | Hold [F] to rappel (engine interaction hint) |
| cuba_airfield:1491-1502 | CUBA_ZPU_FIRE | Press ... to shoot |
| cuba_airfield:3554 | CUBA_SPRINT_HINT | Press ... to sprint |

- Mission title (CUBA_INTROSCREEN_*): lower-left by design.
- Loading movie "LEFT MOUSE skip" (PLATFORM_SKIP, ui/pregame.menu): rect 0..640 in the 4:3 box, centered.
- Menu room: "sit down" (right/bottom, x -40) and "Hold SPACE to skip" (right/bottom, x -10) are right-anchored by design; exit-computer prompt is left/top.

## D. Shared menu text (code_post_gfx.ff)
- Centered: cursorhints, mantlehint, death quote, subtitles, boldgamemessages, hold-breath hints, invalid/successful command hints, centerobituary, low ammo/reload.
- gamemessages: top-left by design (6,10). "Checkpoint Reached" uses the game-message path and probably lands here (not proven).
- hud_grenadeicon (315,300,60,60) and hud_grenadepointer (320,270,50,25): +25 u / +75 px, but need ui_grenade_death "1"; scripts only set "0".

## E. Off-center but not live
| Location | Offset | Why not live |
|---|---|---|
| khe_sanh_event2:2208, 2227 | center x -27 / 0 | inside a block comment; live prompt is screen_message_create |
| creek_1_start:756, 776 | center x -63 / -38 | inside a block comment; live prompt is screen_message_create |
| rebirth_steiners_office:1893-1977 rebirth_button_prompt | five pieces, x -100/-60/-41/0/31 | call at 1867 commented out |
| wmd_util:1699, wmd_sr71_util:1663 set_hud_prompt_test | center x +90 (+270 px) | only call found is commented out |
| wmd_rts:6678 exit_hud_prompt "Press [F] to exit" | x -200 | no caller found |
| flamer_util:1598 pulsing_hud | left x 320 | only call found is commented out |
| hue_city:1042 onscreen_stopwatch | left x 300 | debug_main call commented out (line 86) |

## F. Placed off-center on purpose
Credits columns, vehicle weapon icons and buttons (user_right), WMD base timer (user_right -150), rts zoom arrow. Hit marker is x -12 with a 24-unit icon, so centered.

## Not checked
3D objective/waypoint text, friendly names, and anything only visible at run time. terminal.ff gave no scripts to the extractor.
