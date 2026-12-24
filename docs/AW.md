# Advanced Warfare campaign at 32:9

**Experimental.** The [screenshot comparison tool](../games/AW) measures relative scale. Native gameplay, field of view and HUD behavior still need confirmation at 32:9.

**Goal** — Retain the original vertical field of view and correct center proportions while showing additional world detail on both sides. Check aiming, weapon framing, menus, HUD and movies separately. Target the original Windows Steam campaign, app 209650, `s1_sp64_ship.exe`. The user has not yet tested the campaign. There is no AW release build.

## Launcher design

The launcher may use a different interface from the seven aspect patchers. Decide which controls belong in it after comparing stock gameplay, the HUD, menus and movies at 32:9. If the game already expands the view correctly, skip the five-preset selector. Offer only corrections for the affected parts and explain what each option changes. Keep detection read-only and offer verified backup and restore for any file the tool changes.

The [comparison script](../shared/compare_view.py) is a diagnostic aid. Run it from the project root. See the [maintainer guide](../HANDOFF.md) before adding a build.

## Local baseline

Steam finished installing app 209650. A read-only check of the installed campaign EXE found build 24781812, file version 2.0.0.1, valid Authenticode status and a size of 13,877,232 bytes. Its SHA-256 is `A30A1100F040FF2A248657784ED9CA7173C446614AB4AE5EA24B31BC4CC1FF56`. Do not use the all-zero Steam download placeholder.

The installed file had no literal little-endian single-precision matches for 16:9, 16:7, 21:9, 32:9 or 4:3. No plain campaign FOV or aspect setting was identified. These observations do not establish what the game renders. Do not apply an earlier game's patch or change the global FOV based on the resolution alone.

The installation contains 211 Bink files, including 112 at 1920 x 1080 and 26 at 1280 x 720. The collection also contains square and other nonstandard dimensions, including in-world display assets. Avoid a global video conversion. Verify the specific movie and its on-screen presentation first.

No player configuration or Steam screenshots were available at inspection. The first useful evidence is a paired gameplay capture and one example of any separately affected layer. The comparison script passed nine synthetic checks covering matching, stretching, zoom, black bars and rejection of unusable comparisons. Real gameplay measurements are pending.

## What the reports establish

| Source | Evidence and limits |
| --- | --- |
| [Widescreen Gaming Forum test](https://www.wsgf.org/dr/call-duty-advanced-warfare) | Reports native horizontal expansion, an optimized HUD, vertical menu cropping and stretched prerecorded video. The two ultrawide resolutions listed are 2560 x 1080 and 3440 x 1440. Neither establishes 5120 x 1440 behavior. |
| [32:9 gameplay report](https://www.youtube.com/watch?v=Y1IEXR5Ccy8) | The uploader describes native support with an Alt+Tab workaround. A HUD removal mod prevents using this report to assess the stock HUD. |
| [Steam display report](https://steamcommunity.com/app/209650/discussions/0/521643320364865967/) | A player reported missing menu options at 5760 x 1080. That is a wider setup than 32:9. Do not delete settings to reproduce this. |
| [PC port review](https://primagames.com/featured/call-of-duty-advanced-warfare-pc-port-impressions) and [campaign player report](https://steamcommunity.com/app/209650/discussions/0/1743355067114810696/) | The original PC release restricted the FOV slider to multiplayer. Check the installed campaign before assuming the same limitations today. |

## First comparison

1. Confirm Steam finished installing. Check the installed campaign version, size, signature and SHA-256 before using a disposable copy. Steam can allocate a full-size file containing only zeros while downloading. Never use that file as a baseline.
2. At a stationary campaign checkpoint, aim at a distinct distant landmark. Compare 2560 x 1440 and 5120 x 1440, keeping all other settings the same. Use automatic aspect selection when available. Confirm the 16:9 reference actually renders at 16:9. Use uncropped screenshots without photo mode, aiming down sights, sprinting or an active scripted camera.
3. Match center detail and vertical framing first. The center 2560 columns of the wide capture should resemble the reference. Inspect the outer quarters for actual additional scenery. A stretched image, uniform magnification, black side bars and normal perspective near the edges require different decisions.
4. Repeat while aiming at the same spot. Check reticle alignment, scope shape, weapon and hand clipping, HUD readability, subtitles, menu reachability, real-time scenes and prerecorded video. Record any differences with display mode and after a restart.

## Read-only measurement

Run `python shared/compare_view.py reference.png wide.png` with NumPy and Pillow. The tool measures relative X and Y magnification in several scene regions. It reads both images and writes no files. The measurements assume the same camera and an uncropped frame. Reject weak or ambiguous matches and visually confirm results. It cannot recover absolute FOV from those two frames alone.

- Both scales near 1 with extra scenery at the sides indicate horizontal expansion. Leave the world projection alone.
- X near 2 with Y near 1 at 32:9 suggests a stretched 16:9 image. Check the selected aspect and display scaling before FOV.
- Both scales above 1 suggest loss of vertical view. Check the projection separately from the first-person weapon.
- If the scene matches and only HUD, menus or videos are distorted, isolate the affected layer. A 16:9 movie fits 5120 x 1440 at 2560 x 1440 with 1280-pixel bars on either side.

For a rectilinear camera, preserve vertical framing with `2 * atan(tan(horizontal_reference / 2) * wide_aspect / reference_aspect)`. Use radians internally. A genuine 90-degree horizontal reference at 16:9 would give about 126.87 degrees at 32:9. This is an example, not a proposed game setting. Confirm which convention any engine value uses first.
