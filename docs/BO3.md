# Black Ops III (2015) campaign handoff

**Experimental.** The [comparison guide](../games/BO3) covers screenshots only. A [DLL test build](../experiments/BO3-DLL-test/README.md) is waiting for the player's first test, which they moved to after their Modern Warfare 3 playthrough. Nothing is confirmed in game yet. Keep multiplayer and Zombies out of scope.

## Steam baseline

| Property | Observed value |
| --- | --- |
| Steam app / build | 311210 / 24784313 |
| Executable | `BlackOps3.exe`, 106,059,256 bytes |
| Authenticode | Valid at inspection |
| SHA-256 | `51CA63BBC660E0826943C60DA67606F6BCB4B3B519528B5E0548C68C9423A323` |

Steam reported all download and staging bytes complete. The installation had one game executable plus a crash uploader, with no separate campaign EXE. Treat the binary as shared across modes. No `players/config.ini` was present. The video directory contained 88 MKV files. This inspection was read-only. No game launch or gameplay capture was performed.

## What to check first

The [WSGF Steam report](https://www.wsgf.org/dr/call-duty-black-ops-iii) describes a wider horizontal view, an 80 to 120 FOV slider and stretching of the HUD, menus and movies on ultrawide displays. Check these observations on this build at 5120 x 1440. Do not assume that an FOV change can repair a distorted interface.

1. Record display mode, FOV and the checkpoint. Compare 2560 x 1440 with 5120 x 1440 while holding the camera still. Run [compare_view.py](../shared/compare_view.py) as described in the guide. If the same objects keep their shape and vertical framing while the sides gain scenery, preserve the world projection.
2. Compare a centered circular reticle or scope at both resolutions. Check the ratio of its width to its height, aim alignment, subtitles, corner indicators and weapon framing. Repeat while aiming down sights.
3. Check menu proportions, cursor alignment and reachability of controls. Compare real-time sequences with prerecorded video. Record any bars, stretching or lost image area separately.
4. Investigate only the affected layers. Prefer available campaign settings first. The shared executable makes a global binary edit unsuitable without proof that the change is confined to the solo campaign. Do not reuse another game's offsets or apply the five-preset interface by default.

For future implementation, follow the [maintainer guide](../HANDOFF.md) for backups, restore, validation and publication. Keep this entry experimental pending gameplay evidence.
