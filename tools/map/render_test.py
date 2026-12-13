"""Tests of tools/map/render.py (plans map-outdoor, map-indoor): a small region drawn, its water, contours and marks;
a small indoor map drawn, its sectors by floor height and the height filter.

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
decor tree_oak 12 4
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
        self.assertEqual(info["monsters"], [("rat", 4.0, 12.0, 3, 2.0, 9)])
        self.assertEqual(info["decor"], [("tree_oak", 12.0, 4.0, 0.0)])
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

    def test_boxes(self):
        """Plan object-collision: the boxes from the real tables and models, by what the body does at them."""
        self.assertEqual(render.box_of(render.read_table("decor")["tree_oak"], "decor"), [(0.6, 0.6, 0.0, 0.0, 4.0)])
        self.assertEqual(render.box_of(render.read_table("decor")["torch"], "decor"), [])
        self.assertEqual(len(render.box_of({"box": "1 1 4 -2 0; 1 1 4 2 0"}, "decor")), 2)  # plan village-buildings
        [stump] = render.box_of(render.read_table("decor")["stump"], "decor")  # round its model
        self.assertEqual(render.box_kind(stump[4]), "jump")
        self.assertEqual(render.box_kind(0.4), "step")
        self.assertEqual(render.box_kind(0.4, monster=True), "jump")
        self.assertEqual(render.box_kind(2.0), "block")
        rat = render.read_table("monsters")["rat"]
        [box] = render.box_of(rat, "monsters", float(rat["size"]))
        self.assertAlmostEqual(max(2 * box[0], 2 * box[1], box[4]), 1.2, places=3)  # its largest dimension: its size
        corners = render.box_corners(10.0, 10.0, 90.0, (1.0, 0.5, 0.0, 0.0, 1.0))  # turned a quarter: x along z
        xs, zs = [c[0] for c in corners], [c[1] for c in corners]
        self.assertAlmostEqual(max(xs) - min(xs), 1.0)
        self.assertAlmostEqual(max(zs) - min(zs), 2.0)
        with tempfile.TemporaryDirectory() as root:
            write_region(root)
            a = np.asarray(render.render(root, px=16, labels=False, boxes=True), np.int32)
            edge = a[32, 92]  # the oak's trunk box, 1.2 m at (12, 4): its west side at x 11.4 m (8 px a metre)
            self.assertGreater(edge[0], 200)
            self.assertLess(edge[1], 100)
            plain = np.asarray(render.render(root, px=16, labels=False), np.int32)
            self.assertLess(plain[32, 92][0], 200)

    def test_main_writes_the_png(self):
        with tempfile.TemporaryDirectory() as root:
            write_region(root)
            out = os.path.join(root, "out.png")
            self.assertEqual(render.main([root, "-o", out, "--px", "2"]), 0)
            with Image.open(out) as img:
                self.assertEqual(img.size, (16, 16))


INDOOR = """indoor tiny
textures a b c
sector low floor 0 ceil 4 poly 0,0 4,0 4,4 0,4
sector up floor 4 ceil 8 poly 0,0 4,0 4,4 0,4  # over it
sector ramp floor 0 ceil 3 floor-slope 0.5,0 wall-tex c poly 4,0 8,0 8,4 4,4
light 2 2 2 radius 3 colour 1 1 1
entrance in 2 0 2 yaw 90
broken sector poly
"""


class IndoorTest(unittest.TestCase):
    def test_parse_indoor(self):
        info = render.parse_indoor(INDOOR)
        self.assertEqual([s["id"] for s in info["sectors"]], ["low", "up", "ramp"])
        self.assertEqual(info["sectors"][2]["slope"], (0.5, 0.0))
        self.assertEqual(render.floor_range(info["sectors"][2]), (0.0, 2.0))
        self.assertEqual(info["lights"], [(2.0, 2.0, 2.0, 3.0)])
        self.assertEqual(info["entrances"], [("in", 2.0, 0.0, 2.0, 90.0)])

    def draw(self, *args):
        with tempfile.TemporaryDirectory() as root:
            with open(os.path.join(root, "indoor.map"), "w") as f:
                f.write(INDOOR)
            return np.asarray(render.render_indoor(root, 4, False, *args), np.int32)

    def test_higher_sectors_drawn_over_lower(self):
        a = self.draw()
        self.assertEqual(a.shape[:2], ((4 + 4) * 4, (8 + 4) * 4))  # 2 m margins
        up = a[(2 + 3) * 4, (2 + 1) * 4]  # in `up` (over `low`), away from the marks
        ramp = a[(2 + 3) * 4, (2 + 5) * 4]
        self.assertGreater(up[0] + up[1], ramp[0] + ramp[1])  # 4 m: yellow; the ramp lower: darker
        self.assertEqual(tuple(a[30, 46]), (16, 16, 18))  # the background, past the sectors

    def test_height_filter(self):
        a = self.draw(None, 1.0)  # up to 1 m: `low` and the ramp, not `up`
        low = a[(2 + 3) * 4, (2 + 1) * 4]
        b = self.draw(3.0, None)  # from 3 m: `up` alone
        self.assertNotEqual(tuple(low), tuple(b[(2 + 3) * 4, (2 + 1) * 4]))
        self.assertEqual(tuple(b[(2 + 2) * 4, (2 + 6) * 4]), (16, 16, 18))  # no ramp


if __name__ == "__main__":
    unittest.main()
