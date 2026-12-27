"""Tests of tools/map/decor.py (plan decor-tool): a scatter keeps to its surface, area and spacing and off roads, water,
steep ground, doors and the decor there; a rerun replaces its own block only; a set is placed turned, the ground
flattened under it.

    python3 -I tools/map/decor_test.py   (make check runs it)
"""

import contextlib
import io
import math
import os
import sys
import tempfile
import unittest

import numpy as np
from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import decor  # noqa: E402
import terrain  # noqa: E402
from render import parse  # noqa: E402

N = 64  # samples a side: 128 m
ROAD_Z = 64  # the road: the cells round z = 64 m, all across
HEAD = """region tiny
heights h.png scale 0.01 base -10
surfaces s.png
surface 0 grass
surface 1 road
surface 2 forest
water 0
start 10 120 yaw 0
door 100 100 screen smithy
# by hand
decor tavern 20 20
"""
SET = "id\tdx\tdz\tyaw\tflatten\nlog_house\t0\t0\t0\t6\nhaystack\t10\t0\t90\t0\n"


def write_region(root):
    # Ground at 2 m; the north-east quarter a steep ramp; a lake hole in the south-west; grass west, forest east.
    heights = np.full((N, N), 2.0)
    heights[:24, 40:] += np.arange(N - 40)[None, :] * 3.0
    heights[48:, :16] = -1.0
    Image.fromarray(np.round((heights + 10) / 0.01).astype(np.uint16)).save(os.path.join(root, "h.png"))
    surfaces = np.zeros((N, N), np.uint8)
    surfaces[:, N // 2:] = 2
    surfaces[ROAD_Z // 2 - 1:ROAD_Z // 2 + 1, :] = 1
    img = Image.fromarray(surfaces, "P")
    img.putpalette([0, 255, 0, 160, 120, 80, 80, 70, 40])
    img.save(os.path.join(root, "s.png"))
    with open(os.path.join(root, "region.map"), "w") as f:
        f.write(HEAD)


def run(*args):
    with contextlib.redirect_stdout(io.StringIO()), contextlib.redirect_stderr(io.StringIO()) as err:
        decor.main([str(a) for a in args])
    return err.getvalue()


class DecorTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = self.tmp.name
        write_region(self.root)

    def tearDown(self):
        self.tmp.cleanup()

    def text(self):
        with open(os.path.join(self.root, "region.map")) as f:
            return f.read()

    def placed(self):
        return [d for d in parse(self.text())["decor"] if d[0] != "tavern"]

    def scatter(self, *extra):
        return run("scatter", self.root, "--kind", "tree", "--surface", "grass,forest", "--density", "100",
                   "--seed", 3, *extra)

    def test_scatter_keeps_its_surface_area_and_spacing(self):
        run("scatter", self.root, "--kind", "tree_pine:3,bush_hazel", "--surface", "forest", "--area", "64,64,128,128",
            "--density", "200", "--spacing", "3", "--seed", 1)
        placed = self.placed()
        self.assertGreater(len(placed), 50)
        self.assertEqual({d[0] for d in placed}, {"tree_pine", "bush_hazel"})
        for _, x, z, yaw in placed:
            self.assertTrue(64 <= x <= 128 and 64 <= z <= 128, (x, z))
            self.assertGreaterEqual(x, 64)  # the forest half
            self.assertTrue(0 <= yaw < 360)
        for i, a in enumerate(placed):
            for b in placed[i + 1:]:
                self.assertGreaterEqual(math.hypot(a[1] - b[1], a[2] - b[2]), 3)

    def test_scatter_keeps_off_roads_water_slopes_the_door_and_the_decor_there(self):
        self.scatter()
        placed = self.placed()
        self.assertGreater(len(placed), 100)
        self.assertEqual({d[0] for d in placed} - {"tree_oak", "tree_pine", "tree_oak_old", "tree_birch", "tree_spruce",
                                                   "tree_linden", "tree_dead", "tree_birch_young"}, set())
        for _, x, z, _ in placed:
            self.assertGreaterEqual(abs(z - ROAD_Z), 4, (x, z))  # the road cells and those within ROAD_MARGIN
            self.assertFalse(x < 32 and z > 96, (x, z))  # the lake hole
            self.assertFalse(x > 80 and z < 48, (x, z))  # the steep ramp
            self.assertGreaterEqual(math.hypot(x - 100, z - 100), decor.CLEAR_METRES)
            self.assertGreaterEqual(math.hypot(x - 10, z - 120), decor.CLEAR_METRES)
            self.assertGreater(math.hypot(x - 20, z - 20), 5)  # the tavern's footprint and a gap

    def test_scatter_keeps_off_a_building_plot(self):  # plan vilkakalnis-region
        with open(os.path.join(self.root, "region.map"), "a") as f:
            f.write("plot west 50 24 yaw 0\n")
        self.scatter()
        near = [d for d in self.placed() if d[0] != "plot_ruin" and max(abs(d[1] - 50), abs(d[2] - 24)) < 16]
        self.assertGreater(len(near), 0)
        for _, x, z, _ in near:
            self.assertGreater(max(abs(x - 50), abs(z - 24)), 6.5, (x, z))

    def test_scatter_is_seeded(self):
        self.scatter()
        first = self.placed()
        write_region(self.root)
        self.scatter()
        self.assertEqual(self.placed(), first)

    def test_a_rerun_replaces_its_block_only(self):
        self.scatter("--block", "wood")
        with open(os.path.join(self.root, "region.map"), "a") as f:
            f.write("decor fence 50 50\n")
        self.scatter("--block", "wood")
        first = self.placed()
        self.scatter("--block", "wood", "--spacing", "12")
        text = self.text()
        self.assertEqual(text.count(decor.BLOCK_END), 1)
        self.assertIn("decor tavern 20 20", text)
        self.assertIn("decor fence 50 50", text)
        self.assertIn("--spacing 12", text)
        self.assertLess(len(self.placed()), len(first))
        self.assertLess(text.index(decor.BLOCK_END), text.index("decor fence 50 50"))  # replaced where it stood

    def test_blocks_by_their_arguments(self):
        self.scatter()
        self.scatter()
        self.scatter("--area", "0,0,40,40")
        self.assertEqual(self.text().count(decor.BLOCK_END), 2)
        self.assertNotIn(self.root, self.text())  # the region's path is not in the header

    def test_place_turns_the_set_and_flattens_under_it(self):
        set_file = os.path.join(self.root, "farm.tsv")
        with open(set_file, "w") as f:
            f.write(SET)
        heights = terrain.load_heights(os.path.join(self.root, "h.png"), 0.01, -10)
        heights[10:20, 10:20] += np.arange(10)[None, :] * 0.3  # a gentle slope under the house
        terrain.save_heights(os.path.join(self.root, "h.png"), heights, 0.01, -10)
        run("place", self.root, "--set", set_file, "--at", "30,30", "--turn", "90")
        placed = self.placed()
        self.assertEqual(placed[0], ("log_house", 30.0, 30.0, 90.0))
        self.assertEqual(placed[1][0], "haystack")
        self.assertAlmostEqual(placed[1][1], 30.0, places=2)  # 10 m east turned by 90: 10 m north
        self.assertAlmostEqual(placed[1][2], 20.0, places=2)
        self.assertEqual(placed[1][3], 180.0)
        after = terrain.load_heights(os.path.join(self.root, "h.png"), 0.01, -10)
        core = terrain.sample_distance(after.shape, 30, 30) <= 3
        self.assertLess(np.ptp(after[core]), 0.02)

    def test_place_warns_on_a_road(self):
        set_file = os.path.join(self.root, "farm.tsv")
        with open(set_file, "w") as f:
            f.write(SET)
        self.assertIn("road", run("place", self.root, "--set", set_file, "--at", "30,63"))

    def test_the_shipped_sets_read(self):
        table = decor.Footprints().table
        for name in os.listdir(decor.SETS_DIR):
            self.assertTrue(decor.read_set(os.path.join(decor.SETS_DIR, name), table), name)

    def test_an_unknown_kind_is_refused(self):
        with self.assertRaises(SystemExit):
            run("scatter", self.root, "--kind", "nothing", "--surface", "grass")


if __name__ == "__main__":
    unittest.main()
