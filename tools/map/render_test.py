"""Tests of tools/map/render.py (plan map-outdoor): a small region drawn, its water, contours and marks.

    python3 -I tools/map/render_test.py   (make check runs it)
"""

import os
import sys
import tempfile
import unittest

import numpy as np
from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import render  # noqa: E402

MAP = """region tiny  # a comment
heights h.png scale 0.1 base -5
surfaces s.png
surface 0 grass
surface 1 lakebed
water 0
start 4 4 yaw 90
model tree_oak 12 4
monster rat 4 12 count 3 radius 2
door 12 12 screen inn
edge east far 2
nonsense line here
"""


def write_region(root):
    # 8 x 8 samples: a slope rising east (0 m to 7 m), the west column under the water at -2 m.
    h = np.tile(np.arange(8, dtype=np.float32), (8, 1))
    h[:, 0] = -2
    Image.fromarray(np.round((h + 5) / 0.1).astype(np.uint16)).save(os.path.join(root, "h.png"))
    s = np.zeros((8, 8), np.uint8)
    s[:, 0] = 1
    img = Image.fromarray(s, "P")
    img.putpalette([0, 255, 0, 0, 0, 255])
    img.save(os.path.join(root, "s.png"))
    with open(os.path.join(root, "region.map"), "w") as f:
        f.write(MAP)


class RenderTest(unittest.TestCase):
    def test_parse_keeps_what_it_draws_and_skips_the_rest(self):
        info = render.parse(MAP)
        self.assertEqual(info["heights"], ("h.png", 0.1, -5.0))
        self.assertEqual(info["legend"], {0: "grass", 1: "lakebed"})
        self.assertEqual(info["water"], 0.0)
        self.assertEqual(info["start"], (4.0, 4.0, 90.0))
        self.assertEqual(info["monsters"], [("rat", 4.0, 12.0, 3, 2.0)])
        self.assertEqual(info["doors"], [(12.0, 12.0, "screen inn")])
        self.assertEqual(info["edges"], {"east": ("far", "2")})

    def test_render(self):
        with tempfile.TemporaryDirectory() as root:
            write_region(root)
            img = render.render(root, px=4, labels=False)
            self.assertEqual(img.size, (32, 32))
            a = np.asarray(img, np.int32)
            water = a[16, 1]  # the west column, under water: blue over the lakebed
            self.assertGreater(water[2], water[0])
            self.assertGreater(water[2], water[1])
            grass = a[30, 22]  # a plain grass sample, away from the marks
            self.assertGreater(grass[1], grass[0])
            self.assertGreater(grass[1], grass[2])
            # A contour every 5 m: the slope crosses 5 m between samples 4 (4 m) and 5, marked on the lower one.
            self.assertLess(a[30, 4 * 4 + 1].sum(), a[30, 3 * 4 + 1].sum())
            self.assertEqual(a[30, 3 * 4 + 1].sum(), a[30, 5 * 4 + 1].sum())
            door = a[24, 24]  # the door's blue square at (12, 12) m
            self.assertGreater(door[2], 150)
            self.assertLess(door[0], 100)

    def test_main_writes_the_png(self):
        with tempfile.TemporaryDirectory() as root:
            write_region(root)
            out = os.path.join(root, "out.png")
            self.assertEqual(render.main([root, "-o", out, "--px", "2"]), 0)
            self.assertEqual(Image.open(out).size, (16, 16))


if __name__ == "__main__":
    unittest.main()
