# Diagnosing HUD stretch in an ultrawide campaign

**Status** — The player confirmed the MW3 placement correction in the 5120 x 1440 campaign. Previous experiments that redirected renderer width reads produced severe horizontal bands. Do not reuse those patches. See [MW3-HUD-RESUME.md](MW3-HUD-RESUME.md) for current build details, tests and rollback.

## How to separate world and HUD issues

Compare the same camera view at 16:9 and the target aspect. Check a round world object near the center separately from a crosshair, HUD lettering, compass and menus. Measure a square source element where possible. Record the native resolution, in-game aspect setting, fullscreen mode and image quality.

Trace an actual drawing call through the selected layout and rectangle transformation. Identify which values scale size, which anchor positions and which represent the full screen. Check both directions of the transform. A shared screen width can also feed full-screen effects. Changing many consumers at once makes failures difficult to isolate.

## MW3 placement calculation

For the wide placement branch in the tested build, let W and H be the viewport dimensions and A be the active mode aspect ratio.

| Scale | Aspect only | With HUD fix |
| --- | --- | --- |
| Horizontal | min(W, W / (16/9) × (4/3)) / 640 | min(W, W / A × (4/3)) / 640 |
| Vertical | H / 480 | H / 480 |
| At 5120 x 1440 | 6 horizontal, 3 vertical | 3 horizontal, 3 vertical |

The model assumes A equals W / H. Single-precision calculations across the nine listed resolutions matched within 0.000002 for the corrected scale. This checks arithmetic only. Other layouts, alternate alignment modes and cutscenes may differ.

## Before supporting another build

Verify the stock file, establish which draw call uses the scale, and derive the new offsets independently. Reject unknown changes. Compare outputs to fixtures independent of production patching code. Test backup preservation, preset changes and byte-for-byte restore. Only a repeatable gameplay comparison can establish the visual result.
