"""Experimental Advanced Warfare and Black Ops III campaign tool. Read-only screen geometry check for two stationary, uncropped gameplay captures.

Usage: python shared/compare_view.py reference-16x9.png wide.png
Requires NumPy and Pillow. No process, Steam or game file access.
"""
import argparse
import math

import numpy as np
from PIL import Image


def read_frame(path):
    with Image.open(path) as image:
        pixels = np.asarray(image.convert("L"), dtype=np.float32)
    return pixels


def bins(frame, step):
    h, w = frame.shape
    top, left = (h % step) // 2, (w % step) // 2
    h, w = h // step, w // step
    return frame[top:top+h*step, left:left+w*step].reshape(h, step, w, step).mean((1, 3))


def measure(reference, wide):
    """Estimate magnification relative to the source at equal display height.

    Compare normalized brightness across eight scene patches. Exclude the
    crosshair, lower weapon area and outer HUD. Use the median so a moving
    object or HUD overlay in one patch doesn't drive the result.
    """
    ar = reference.shape[1] / reference.shape[0]
    aw = wide.shape[1] / wide.shape[0]
    if abs(ar - 16/9) > .02 or aw < ar * 1.1:
        raise ValueError("Supply a 16:9 reference followed by a wider gameplay frame.")
    if min(len(reference), len(wide)) < 360:
        raise ValueError("Use captures at least 360 pixels high.")
    ref = bins(reference, max(1, round(len(reference) / 300)))
    dst = bins(wide, max(1, round(len(wide) / 300)))
    # Position is measured in fractions of frame height, relative to center.
    x, y = np.meshgrid(np.linspace(-.15, .15, 18), np.linspace(-.095, .095, 12))
    centers = [(c, r) for r in (-.235, .085) for c in (-.595, -.215, .215, .595)]
    x = x.ravel()[None, :] + np.array([c for c, _ in centers])[:, None]
    y = y.ravel()[None, :] + np.array([r for _, r in centers])[:, None]

    def sample(img, sx, sy):
        h, w = img.shape
        xx = np.rint(x * h * sx + (w-1)/2).astype(int)
        yy = np.rint(y * h * sy + (h-1)/2).astype(int)
        mask = (xx >= 0) & (xx < w) & (yy >= 0) & (yy < h)
        return img[yy.clip(0, h-1), xx.clip(0, w-1)], mask

    base, _ = sample(ref, 1., 1.)

    def score(sx, sy):
        other, valid = sample(dst, sx, sy)
        count = valid.sum(1).clip(min=1)
        def centered(values):
            return (values - ((values * valid).sum(1) / count)[:, None]) * valid
        a, b = centered(base), centered(other)
        aa, bb = (a*a).sum(1), (b*b).sum(1)
        usable = (count > .45 * x.shape[1]) & (aa > 9 * count) & (bb > 9 * count)
        if usable.sum() < 4:
            return -1.
        corr = (a*b).sum(1) / np.sqrt((aa * bb).clip(min=1e-10))
        return float(np.median(corr[usable]))

    def search(xs, ys):
        return max((score(sx, sy), sx, sy) for sx in xs for sy in ys)

    limit = max(2.15, aw/ar + .1)
    grid = np.unique(np.r_[np.arange(.7, limit, .05), 1., aw/ar])
    best, sx, sy = search(grid, grid)
    if best < .45:
        raise ValueError("No reliable match. Use a detailed, motionless scene at the same checkpoint and aim.")
    for step in (.01, .002):
        delta = np.arange(-5, 6) * step
        best, sx, sy = search(sx + delta, sy + delta)
    if best < .75 or sx < .7 or sy < .7 or max(sx, sy) >= limit:
        raise ValueError("Inconclusive match. Check that the camera, zoom and display settings agree.")
    # Flat black side bars are a common false positive for horizontal expansion.
    edge = max(1, int((wide.shape[1] - ar * len(wide)) * .35))
    bars = all(np.percentile(side, 95) < 8 for side in (wide[:, :edge], wide[:, -edge:]))
    if bars:
        result = "Possible pillarboxing or dark edges. Check the sides visually."
    elif abs(sx/sy - 1) > .04:
        result = "Unequal axis scaling. Check the aspect ratio before changing FOV."
    elif sy > 1.04:
        result = "Vertical view is reduced (zoomed in)."
    elif sy < .96:
        result = "Vertical view is expanded (zoomed out)."
    else:
        result = "Center matches the reference. Verify that both sides show extra world detail."
    return best, sx, sy, result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference")
    parser.add_argument("wide")
    parser.add_argument("--reference-hfov", type=float, help="Measured horizontal FOV in the 16:9 capture, in degrees")
    args = parser.parse_args()
    try:
        ref, dst = read_frame(args.reference), read_frame(args.wide)
        score, sx, sy, result = measure(ref, dst)
    except (ValueError, OSError) as exc:
        parser.error(str(exc))
    print(f"Median correlation {score:.3f} | X scale {sx:.3f} | Y scale {sy:.3f} | X/Y {sx/sy:.3f}")
    print(result)
    if args.reference_hfov is not None:
        if not 0 < args.reference_hfov < 180:
            parser.error("The measured horizontal FOV must be between 0 and 180 degrees.")
        ratio = (dst.shape[1] / len(dst)) / (ref.shape[1] / len(ref))
        half = math.radians(args.reference_hfov) / 2
        target = math.degrees(2 * math.atan(math.tan(half) * ratio))
        print(f"Target horizontal FOV preserving vertical framing: {target:.2f} degrees")


if __name__ == "__main__":
    main()
