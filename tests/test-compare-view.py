"""Synthetic checks for the AW and BO3 screenshot tool. Run from the project root."""
import sys
import unittest
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "shared"))
from compare_view import measure


class CompareViewTest(unittest.TestCase):
    def setUp(self):
        rng = np.random.default_rng(7)
        self.wide = rng.integers(0, 256, (360, 1280)).astype(np.float32)
        self.ref = self.wide[:, 320:960]

    def test_horizontal_expansion(self):
        _, x, y, result = measure(self.ref, self.wide)
        self.assertAlmostEqual(x, 1, delta=.01)
        self.assertAlmostEqual(y, 1, delta=.01)
        self.assertIn("Center matches", result)

    def test_stretch(self):
        _, x, y, result = measure(self.ref, self.ref.repeat(2, axis=1))
        self.assertAlmostEqual(x, 2, delta=.01)
        self.assertAlmostEqual(y, 1, delta=.01)
        self.assertIn("Unequal", result)

    def test_zoom(self):
        zoomed = self.ref[90:270].repeat(2, axis=0).repeat(2, axis=1)
        self.assertIn("zoomed in", measure(self.ref, zoomed)[3])

    def test_side_bars(self):
        bars = np.pad(self.ref, ((0, 0), (320, 320)))
        self.assertIn("pillarboxing", measure(self.ref, bars)[3])

    def test_no_match(self):
        for other in (self.ref, self.wide[::-1], np.zeros_like(self.wide), self.wide[::2, ::2]):
            with self.subTest(shape=other.shape), self.assertRaises(ValueError):
                measure(self.ref, other)


if __name__ == "__main__":
    unittest.main()
