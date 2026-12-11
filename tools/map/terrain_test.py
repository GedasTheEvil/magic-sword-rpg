"""Tests of tools/map/terrain.py (plan map-tools): raise, lower, flatten, smooth and paint on a small region, its PNGs
kept in the formats the game reads, an unchanged edit leaving them as they were.

    python3 -I tools/map/terrain_test.py   (make check runs it)
"""

import contextlib
import io
import os
import sys
import tempfile
import unittest

import numpy as np
from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import terrain  # noqa: E402

MAP = """region tiny
heights h.png scale 0.01 base -10
surfaces s.png
surface 0 grass
surface 1 road
water 0
"""
N = 16  # samples a side: 32 m


def write_region(root):
    # Ground at 2 m, a 4-bit indexed surface map of grass.
    Image.fromarray(np.full((N, N), 1200, np.uint16)).save(os.path.join(root, "h.png"))
    img = Image.fromarray(np.zeros((N, N), np.uint8), "P")
    img.putpalette([0, 255, 0, 160, 120, 80])
    img.save(os.path.join(root, "s.png"))
    with open(os.path.join(root, "region.map"), "w") as f:
        f.write(MAP)


def run(*args):
    with contextlib.redirect_stdout(io.StringIO()):
        return terrain.main([str(a) for a in args])


class TerrainTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = self.tmp.name
        write_region(self.root)

    def tearDown(self):
        self.tmp.cleanup()

    def heights(self):
        return terrain.load_heights(os.path.join(self.root, "h.png"), 0.01, -10)

    def surfaces(self):
        return np.array(Image.open(os.path.join(self.root, "s.png")))

    def test_raise_peaks_at_the_centre_and_fades_out_at_the_radius(self):
        run(self.root, "raise", 16, 16, 8, 3)
        h = self.heights()
        self.assertAlmostEqual(h[8, 8], 5.0, places=2)  # sample (8, 8) stands at (16, 16) m
        self.assertAlmostEqual(h[8, 10], 3.5, places=2)  # 4 m out: half way down the cosine
        self.assertAlmostEqual(h[8, 12], 2.0, places=2)  # at the radius
        self.assertAlmostEqual(h[0, 0], 2.0, places=2)

    def test_lower_defaults_to_a_metre(self):
        run(self.root, "lower", 16, 16, 8)
        self.assertAlmostEqual(self.heights()[8, 8], 1.0, places=2)

    def test_flatten_holds_the_core_flat_at_the_given_height(self):
        run(self.root, "raise", 16, 16, 12, 4)
        run(self.root, "flatten", 16, 16, 12, 3)
        h = self.heights()
        d = terrain.sample_distance(h.shape, 16, 16)
        self.assertTrue(np.allclose(h[d <= 6], 3.0, atol=0.01))
        self.assertAlmostEqual(h[0, 0], 2.0, places=2)

    def test_flatten_defaults_to_the_height_at_the_centre(self):
        run(self.root, "raise", 0, 0, 20, 4)
        before = self.heights()[8, 8]
        run(self.root, "flatten", 16, 16, 8)
        self.assertAlmostEqual(self.heights()[8, 9], before, places=2)

    def test_smooth_takes_off_a_spike(self):
        h = self.heights()
        h[8, 8] = 12.0
        terrain.save_heights(os.path.join(self.root, "h.png"), h, 0.01, -10)
        run(self.root, "smooth", 16, 16, 6)
        after = self.heights()
        self.assertLess(after[8, 8], 4.0)
        self.assertAlmostEqual(after[0, 0], 2.0, places=2)

    def test_paint_sets_the_cells_inside_through_the_legend(self):
        run(self.root, "paint", 16, 16, 3, "road")
        s = self.surfaces()
        self.assertEqual(s[7, 7], 1)  # the cell from (14, 14) m to (16, 16) m, its centre 1.4 m out
        self.assertEqual(s[8, 8], 1)
        self.assertEqual(s[5, 8], 0)  # its centre 5 m out
        self.assertEqual(int(s.sum()), int(np.count_nonzero(terrain.cell_distance(s.shape, 16, 16) <= 3)))

    def test_paint_refuses_a_kind_without_a_legend_line(self):
        with self.assertRaises(SystemExit) as e:
            run(self.root, "paint", 16, 16, 3, "rock")
        self.assertIn("surface N rock", str(e.exception))
        with self.assertRaises(SystemExit) as e:
            run(self.root, "paint", 16, 16, 3, "lava")
        self.assertIn("unknown surface kind", str(e.exception))

    def test_the_pngs_keep_the_formats_the_game_reads(self):
        run(self.root, "raise", 16, 16, 8, 3)
        run(self.root, "paint", 16, 16, 3, "road")
        with Image.open(os.path.join(self.root, "h.png")) as h:
            self.assertIn(h.mode, ("I;16", "I;16B", "I"))
            self.assertEqual(h.info.get("transparency"), None)
        with Image.open(os.path.join(self.root, "s.png")) as s:
            self.assertEqual(s.mode, "P")
            self.assertEqual(s.getpalette()[:6], [0, 255, 0, 160, 120, 80])
        with open(os.path.join(self.root, "h.png"), "rb") as f:
            header = f.read(26)
        self.assertEqual((header[24], header[25]), (16, 0))  # IHDR: 16-bit grey

    def test_a_zero_edit_changes_nothing(self):
        before_h, before_s = self.heights(), self.surfaces()
        run(self.root, "raise", 16, 16, 8, 0)
        self.assertTrue(np.array_equal(self.heights(), before_h))
        self.assertTrue(np.array_equal(self.surfaces(), before_s))

    def test_heights_out_of_the_grey_range_are_clamped(self):
        err = io.StringIO()
        with contextlib.redirect_stderr(err):
            run(self.root, "lower", 16, 16, 4, 50)
        self.assertAlmostEqual(self.heights()[8, 8], -10.0, places=2)
        self.assertIn("clamped", err.getvalue())


if __name__ == "__main__":
    unittest.main()
