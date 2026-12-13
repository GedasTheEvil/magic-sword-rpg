"""Tests of tools/map/region_gen.py (plan map-tools): a small region generated, its PNGs in the formats the game reads
and its region.map with the legend; the same seed the same region; a lake and a river under the water, a flat spot
flat, a road painted; it refuses to write over a region.

    python3 -I tools/map/region_gen_test.py   (make check runs it)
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
import region_gen as gen  # noqa: E402
import render  # noqa: E402
import terrain  # noqa: E402

N = 64  # cells a side: 128 m


def run(*args):
    with contextlib.redirect_stdout(io.StringIO()):
        return gen.main([str(a) for a in args])


class RegionGenTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.out = os.path.join(self.tmp.name, "meadow")

    def tearDown(self):
        self.tmp.cleanup()

    def test_writes_what_the_game_reads(self):
        run("meadow", "--seed", 3, "--out", self.out, "--size", N, "--flat", "40,40,10")
        with open(os.path.join(self.out, "heights.png"), "rb") as f:
            header = f.read(26)
        self.assertEqual((header[24], header[25]), (16, 0))  # IHDR: 16-bit grey
        with Image.open(os.path.join(self.out, "surfaces.png")) as s:
            self.assertEqual(s.mode, "P")
            self.assertEqual(s.size, (N, N))
        with open(os.path.join(self.out, "region.map")) as f:
            info = render.parse(f.read())
        self.assertEqual(info["heights"], ("heights.png", gen.HEIGHT_SCALE, gen.HEIGHT_BASE))
        self.assertEqual(info["surfaces"], "surfaces.png")
        self.assertEqual(info["legend"], dict(enumerate(gen.KINDS)))
        self.assertEqual(info["water"], gen.WATER)
        self.assertEqual(info["start"], (40.0, 40.0, 0.0))
        # terrain.py reads it back as written.
        region = terrain.Region(self.out)
        self.assertEqual(region.heights.shape, (N, N))
        self.assertGreaterEqual(region.heights.min(), gen.WATER + gen.LAND_MIN - 0.01)

    def test_the_legend_is_the_games_surface_kinds_in_order(self):
        with open(os.path.join(render.REPO, "src", "world", "surface.h")) as f:
            source = " ".join(f.read().split())  # the list may wrap
        self.assertIn("{" + ", ".join(f'"{k}"' for k in gen.KINDS) + "}", source)

    def test_the_same_seed_gives_the_same_region(self):
        a = gen.generate(N, 5, 20)
        b = gen.generate(N, 5, 20)
        c = gen.generate(N, 6, 20)
        self.assertTrue(np.array_equal(a[0], b[0]) and np.array_equal(a[1], b[1]))
        self.assertFalse(np.array_equal(a[0], c[0]))

    def test_hills_span_the_given_metres_above_the_water(self):
        h, s = gen.generate(N, 1, 25)
        self.assertAlmostEqual(h.min(), gen.WATER + gen.LAND_MIN)
        self.assertAlmostEqual(h.max(), gen.WATER + gen.LAND_MIN + 25)
        self.assertFalse((s == gen.LAKEBED).any())

    def test_a_lake_and_a_river_are_under_the_water_on_lakebed(self):
        h, s = gen.generate(N, 2, 20, lakes=[(30, 30, 12)], rivers=[[(0, 100), (127, 100)]])
        self.assertAlmostEqual(h[15, 15], gen.WATER - gen.LAKE_DEPTH)  # the lake's middle, (30, 30) m
        self.assertAlmostEqual(h[50, 30], gen.WATER - gen.RIVER_DEPTH)  # on the river's line, z = 100 m
        self.assertEqual(s[15, 15], gen.LAKEBED)
        self.assertEqual(s[49, 30], gen.LAKEBED)
        self.assertGreater(h[15, 40], gen.WATER)  # 50 m from the lake: dry

    def test_a_flat_spot_is_flat(self):
        h, _ = gen.generate(N, 4, 30, flats=[(64, 64, 16)])
        xx, zz = gen.sample_grid(N)
        inside = h[np.hypot(xx - 64, zz - 64) <= 16]
        self.assertLess(inside.max() - inside.min(), 1e-6)
        self.assertGreaterEqual(inside.min(), gen.WATER + gen.LAND_MIN)

    def test_a_road_is_painted_and_levelled_across(self):
        h, s = gen.generate(N, 8, 30, roads=[[(0, 64), (127, 64)]])
        self.assertTrue((s[31, :] == gen.ROAD).all())  # the cells just north of z = 64 m
        self.assertTrue((s[32, :] == gen.ROAD).all())
        self.assertFalse((s[20, :] == gen.ROAD).any())
        across = np.abs(h[32, :] - h[33, :]).max()  # one sample across the road
        self.assertLess(across, 0.5)

    def test_a_river_cuts_the_road_it_crosses(self):
        _, s = gen.generate(N, 8, 30, roads=[[(0, 64), (127, 64)]], rivers=[[(64, 0), (64, 127)]])
        self.assertEqual(s[32, 32], gen.LAKEBED)
        self.assertEqual(s[32, 10], gen.ROAD)

    def test_steep_ground_is_rock(self):
        h = np.tile(np.arange(N, dtype=np.float64) * 2.0, (N, 1)) + 5  # rising a metre per metre east
        s = gen.surfaces_of(h, np.zeros((N, N), bool))
        self.assertTrue((s == gen.ROCK).all())

    def test_refuses_to_write_over_a_region(self):
        run("meadow", "--seed", 1, "--out", self.out, "--size", 8)
        with open(os.path.join(self.out, "heights.png"), "rb") as f:
            before = f.read()
        with contextlib.redirect_stderr(io.StringIO()), self.assertRaises(SystemExit):
            run("meadow", "--seed", 2, "--out", self.out, "--size", 8)
        with open(os.path.join(self.out, "heights.png"), "rb") as f:
            self.assertEqual(f.read(), before)

    def test_bad_arguments_are_refused(self):
        for args in (["--size", 300], ["--flat", "1,2"], ["--road", "1,2"], ["--lake", "1,2,0"]):
            with contextlib.redirect_stderr(io.StringIO()), self.assertRaises(SystemExit):
                run("meadow", "--seed", 1, "--out", self.out, *args)
        self.assertFalse(os.path.exists(self.out))


if __name__ == "__main__":
    unittest.main()
