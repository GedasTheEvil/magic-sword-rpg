"""Tests of tools/black_texels.py (plan building-black-faces): python3 -I tools/black_texels_test.py"""

import os
import sys
import unittest

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import black_texels  # noqa: E402

# A wall of 2 x 1 m on the texture's left half, and a board's edge, 2 x 0.1 m, whose island lies far from it.
WALL = [(0, 0, 0), (2, 0, 0), (2, 1, 0), (0, 0, 0), (2, 1, 0), (0, 1, 0)]
EDGE = [(0, 1, 0), (2, 1, 0), (2, 1, 0.1), (0, 1, 0), (2, 1, 0.1), (0, 1, 0.1)]


def island(u0, v0, u1, v1):
    return [(u0, v0), (u1, v0), (u1, v1), (u0, v0), (u1, v1), (u0, v1)]


class BlackFacesTest(unittest.TestCase):
    def setUp(self):
        self.uvs = island(0.0, 0.0, 0.5, 1.0) + island(0.75, 0.5, 0.755, 1.0)
        self.pixels = np.zeros((64, 64, 3), np.uint8)
        self.pixels[:, :32] = (90, 60, 30)

    def black(self):
        area, part = black_texels.black_faces(WALL + EDGE, self.uvs, self.pixels)
        return float((area * part).sum())

    def test_a_thin_island_the_bake_missed_is_black(self):
        self.assertAlmostEqual(self.black(), 0.2, places=6)

    def test_painted_faces_pass(self):
        self.pixels[:32, 48] = (90, 60, 30)
        self.assertEqual(self.black(), 0)

    def test_a_dark_paint_is_not_black(self):
        self.pixels[:32, 48] = (0, 0, 1)
        self.assertEqual(self.black(), 0)

    def test_v_runs_up(self):
        self.pixels[32:, 48] = (90, 60, 30)  # the lower half: not where the edge's island lies
        self.assertAlmostEqual(self.black(), 0.2, places=6)

    def test_a_shared_texture_is_the_rows(self):
        table = ["# decor\n", "id\tname\tmodel\ttexture\tbox\n", "boat\tBoat\tboat\ttown_boats\t\n", "cart\tCart\tcart\t\t\n", "fern\tFern\tfern\n"]
        self.assertEqual(black_texels.worn(table), {"boat": "town_boats"})


if __name__ == "__main__":
    unittest.main()
