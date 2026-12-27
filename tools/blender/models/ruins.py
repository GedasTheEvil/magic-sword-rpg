"""Vilkakalnis, burnt 35 years ago (plan vilkakalnis-region): what is left of its houses, its hall and its palisade, black beams
grown over with turf and moss, no fresh ash; and the cold camp of the strangers who came by since. Static decor as village.py,
whose materials, building parts, bake and export it uses: real metres, origin on the ground at the middle, the front to -Y here
(+z in the game's frame).

    CLI:  tools/render.sh -b --python tools/blender/models/ruins.py -- [--export] [--bake] [--only hall_ruin,...] [--review OUT_DIR]

* hall_ruin: the old hall, 16 x 8 m: its walls broken off at knee to breast height, a gap of 3 m in the front, two rows of
  black posts, one end's gable posts still up with a beam across, fallen rafters, the long hearth, turf for a floor. Boxes: the
  walls, the posts, the hearth (decor.tsv, HALL_* here).
* house_ruin: a house of 7 x 5 m, one corner standing breast high, the rest down to its lowest logs, the clay oven's heap.
* house_ruin_low: another, nearly swallowed: its sill stones, two posts, a fallen gable.
* palisade_burnt, palisade_burnt_low: 6 m of a palisade, laid end to end as `palisade`: charred stakes of all heights, some gone;
  the low one hardly more than stubs.
* gate_burnt: two gate posts, one with its strut, the lintel fallen from one of them, a leaf of the gate in the grass; the way
  between them 3.6 m wide and free.
* camp_fire_old (group village): a ring of stones, grey ashes with grass coming through, ends of burnt sticks, a log to sit on: a year or two old.
* belt_foreign (group village): a strap with a buckle in the grass, as the quest item `foreign_buckle` lies.
"""

import math
import os
import random
import sys

import bpy
from mathutils import Vector as V

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import common  # noqa: E402
import plots  # noqa: E402  (its char colours)
import village  # noqa: E402
from common import REPO, ellipsoid  # noqa: E402
from village import box, log, log_walls, stone  # noqa: E402

SINK = village.SINK
HALL_W, HALL_D = 16.0, 8.0

village.COL.update({
    "moss": (0.13, 0.17, 0.055), "strap": (0.16, 0.075, 0.035), "strange_bronze": (0.45, 0.31, 0.12), "cold_ash": (0.33, 0.32, 0.30),
})
plots_materials = plots.materials


def materials():
    M = plots_materials()
    for name in ("moss", "cold_ash"):
        M[name] = village.flat_material(name, name, 0.4)
        common.detail(M[name], "turf")
    for name in ("strap", "strange_bronze"):
        M[name] = village.flat_material(name, name, 0.2)
    return M


def broken(rnd, half, lows, step=(0.6, 1.2)):
    """log_walls' holes along a wall: each stretch ends at its own height, lows(a) about there."""
    cuts, a = [], -half - 0.4
    while a < half + 0.4:
        w = rnd.uniform(*step)
        cuts.append((a, a + w, max(0.2, lows(a + w / 2) * rnd.uniform(0.75, 1.25)), 9.0))
        a += w
    return cuts


def sills(b, M, w, d, rnd, seed, gone=0.12):
    """The ring of sill stones, some of them gone."""
    n = int(2 * (w + d) / 0.85)
    for k in range(n):
        if rnd.random() < gone:
            continue
        s = (k + rnd.uniform(-0.2, 0.2)) / n * 2 * (w + d) % (2 * (w + d))
        if s < w:
            p = (s - w / 2, -d / 2)
        elif s < w + d:
            p = (w / 2, s - w - d / 2)
        elif s < 2 * w + d:
            p = (w / 2 - (s - w - d), d / 2)
        else:
            p = (-w / 2, d / 2 - (s - 2 * w - d))
        r = rnd.uniform(0.2, 0.32)
        stone(b, M, (p[0] + rnd.uniform(-0.1, 0.1), p[1] + rnd.uniform(-0.1, 0.1), 0.02), (r * 1.3, r * 1.1, r * 0.75), seed + k)


def post(b, M, x, y, h, r=0.16, lean=(0.0, 0.0)):
    """A burnt post: thinner and split at its top."""
    top = V((x + lean[0], y + lean[1], h))
    foot = V((x, y, -SINK))
    b.add(log(foot, top, r), M["char_z"], "root", "post")
    up = (top - foot).normalized()
    b.add(log(top - up * 0.15, top + up * 0.28 + V((0.05, 0.03, 0)), r * 0.66, n=6), M["char_z"], "root", "post")
    b.add(log(top - up * 0.15 + V((r * 0.4, 0, 0)), top + up * 0.18 + V((r * 0.5, 0, 0)), r * 0.35, n=5), M["char_z"], "root", "post")


def pad(b, M, x, y, rx, ry, h, mat="moss"):
    """A cushion of moss or turf on whatever lies there."""
    b.add(ellipsoid((x, y, h), (rx, ry, 0.09), n=9, rings=4), M[mat], "root", "moss")


def build_hall_ruin(b, M):
    rnd = random.Random(35)
    C = plots.wood_as(M, "char")
    W, D = HALL_W, HALL_D
    holes = {
        "front": broken(rnd, W / 2, lambda a: 1.15 if a < 0 else 0.8),
        "back": broken(rnd, W / 2, lambda a: 1.9 if a < -2 else 1.1),
        "left": broken(rnd, D / 2, lambda a: 2.0),
        "right": broken(rnd, D / 2, lambda a: 1.0),
    }
    holes["front"].append((-1.5, 1.5, 0.0, 9.0))
    log_walls(b, C, W, D, 2.2, holes=holes, seed=5)
    sills(b, M, W, D, rnd, 700)
    b.add(ellipsoid((0, 0, -0.1), (W / 2 - 0.2, D / 2 - 0.2, 0.3), n=28, rings=6), M["turf"], "root", "floor")
    for x, hs in ((-5.6, (3.9, 3.5)), (-2.0, (2.7, 1.2)), (2.0, (0.9, 1.9)), (5.6, (1.5, 0.6))):
        for y, h in zip((-1.9, 1.9), hs):
            post(b, M, x, y, h, 0.2, (rnd.uniform(-0.12, 0.12), rnd.uniform(-0.1, 0.1)))
    post(b, M, -W / 2, 0.0, 4.9, 0.18, (0.1, 0))  # the west gable
    b.add(log((-5.65, -2.5, 3.72), (-5.6, 2.6, 3.42), 0.15), C["wood_y"], "root", "beam")
    b.add(log((-W / 2 - 0.1, -0.3, 4.6), (-3.9, -3.2, 0.25), 0.13), C["wood_x"], "root", "rafter")  # fallen
    b.add(log((-1.7, 3.6, 1.2), (3.6, 0.9, 0.35), 0.15), C["wood_x"], "root", "rafter")
    b.add(log((1.2, -2.9, 0.33), (6.9, -0.9, 0.42), 0.16), C["wood_x"], "root", "rafter")
    b.add(log((5.0, 3.4, 0.3), (6.6, 0.4, 0.4), 0.12), C["wood_y"], "root", "rafter")
    b.add(log((-3.4, -3.3, 0.28), (-1.9, -0.8, 0.36), 0.11), C["wood_y"], "root", "rafter")
    for k in range(26):  # the long hearth
        x = -2.2 + 4.4 * (k // 2) / 12
        y = (0.55 if k % 2 else -0.55) + rnd.uniform(-0.06, 0.06)
        r = rnd.uniform(0.17, 0.25)
        stone(b, M, (x + rnd.uniform(-0.07, 0.07), y, 0.22), (r * 1.2, r, r * 0.8), 800 + k)
    b.add(ellipsoid((0, 0, 0.17), (2.2, 0.5, 0.1), n=16, rings=4), M["turf"], "root", "floor")
    for x, y, rx, ry, h in ((-7.3, 3.2, 0.7, 0.9, 0.2), (-5.0, 3.5, 1.4, 0.5, 0.18), (4.4, 3.5, 1.5, 0.5, 0.18), (-4.3, -3.5, 1.2, 0.5, 0.18),
                            (3.6, -2.05, 0.6, 0.16, 0.53), (1.4, 2.0, 0.5, 0.16, 0.74)):
        pad(b, M, x, y, rx, ry, h)


def build_house_ruin(b, M):
    rnd = random.Random(17)
    C = plots.wood_as(M, "char")
    W, D = 7.0, 5.0
    corner = lambda along: (lambda a: 0.75 + 1.3 * max(0.0, along(a)))  # noqa: E731
    holes = {
        "front": broken(rnd, W / 2, lambda a: 0.7),
        "back": broken(rnd, W / 2, corner(lambda a: 1 - (a + W / 2) / 3.2)),
        "left": broken(rnd, D / 2, corner(lambda a: (a + D / 2) / D)),
        "right": broken(rnd, D / 2, lambda a: 0.8),
    }
    holes["front"].append((0.2, 1.5, 0.0, 9.0))
    log_walls(b, C, W, D, 2.2, holes=holes, seed=21)
    sills(b, M, W, D, rnd, 900)
    b.add(ellipsoid((0, 0, -0.1), (W / 2, D / 2, 0.28), n=20, rings=6), M["turf"], "root", "floor")
    for k in range(18):  # the oven's heap
        a, r = rnd.uniform(0, 2 * math.pi), rnd.uniform(0.0, 0.8)
        s = rnd.uniform(0.18, 0.32)
        stone(b, M, (-2.0 + r * math.cos(a), 1.2 + r * math.sin(a), 0.15 + 0.7 * (1 - r / 0.8) * rnd.uniform(0.6, 1)), (s * 1.2, s, s * 0.85), 950 + k)
    post(b, M, -W / 2 + 0.1, D / 2 - 0.1, 2.5, 0.13)
    b.add(log((-3.2, -1.8, 0.25), (1.4, 1.9, 0.55), 0.13), C["wood_x"], "root", "beam")
    b.add(log((0.4, 2.5, 0.75), (2.7, -1.2, 0.25), 0.1), C["wood_y"], "root", "beam")
    b.add(log((-1.4, -2.9, 0.08), (1.9, -3.5, 0.1), 0.1), C["wood_x"], "root", "beam")
    for x, y, rx, ry, h in ((0.6, 2.0, 1.2, 0.5, 0.17), (-2.4, -2.0, 0.9, 0.5, 0.17), (3.0, 0.6, 0.5, 0.9, 0.17), (-2.0, 1.2, 0.45, 0.4, 0.92)):
        pad(b, M, x, y, rx, ry, h)


def build_house_ruin_low(b, M):
    rnd = random.Random(23)
    C = plots.wood_as(M, "char")
    W, D = 6.4, 4.8
    holes = {w: broken(rnd, h, lambda a: 0.45) for w, h in (("front", W / 2), ("back", W / 2), ("left", D / 2), ("right", D / 2))}
    log_walls(b, C, W, D, 0.8, holes=holes, seed=33)
    sills(b, M, W, D, rnd, 1000, gone=0.25)
    b.add(ellipsoid((0, 0, -0.08), (W / 2 + 0.2, D / 2 + 0.2, 0.34), n=20, rings=6), M["turf"], "root", "floor")
    post(b, M, W / 2, 0.0, 2.3, 0.14, (-0.25, 0.1))
    post(b, M, -W / 2, 0.0, 0.8, 0.14, (0.1, 0.0))
    ridge0, ridge1 = V((2.4, 0.4, 0.95)), V((-2.6, -0.8, 0.3))
    b.add(log(ridge0, ridge1, 0.13), C["wood_x"], "root", "beam")
    for t, s in ((0.1, 1), (0.35, 1), (0.6, -1), (0.8, 1), (0.3, -1)):
        p = ridge0.lerp(ridge1, t)
        b.add(log(p, (p.x - 0.4 * s, p.y + 2.0 * s, 0.12), 0.07, n=6), C["wood_y"], "root", "rafter")
    for x, y, rx, ry, h in ((0.3, 0.0, 1.2, 0.3, 0.55), (-1.8, 1.4, 0.8, 0.6, 0.2), (1.9, -1.5, 0.9, 0.6, 0.2)):
        pad(b, M, x, y, rx, ry, h, "turf")


def palisade(b, M, seed, heights, gone):
    rnd = random.Random(seed)
    n = 22
    for k in range(n):
        x = -3 + (k + 0.5) * 6 / n
        if rnd.random() < gone:
            if rnd.random() < 0.6:
                b.add(log((x, 0, -SINK), (x, 0, rnd.uniform(0.1, 0.25)), 0.13, n=7), M["char_z"], "root", "stake")
            continue
        h = rnd.uniform(*heights)
        lean = V((rnd.uniform(-0.04, 0.04), rnd.uniform(-0.09, 0.09), 0)) * h
        r = rnd.uniform(0.115, 0.14)
        b.add(log((x, 0, -SINK), (x + lean.x, lean.y, h), r, n=7), M["char_z"], "root", "stake")
        b.add(log((x + lean.x, lean.y, h - 0.1), (x + lean.x * 1.2, lean.y * 1.2, h + rnd.uniform(0.15, 0.4)), r * 0.5, n=5), M["char_z"], "root", "stake")
    for x, w in ((rnd.uniform(-2, -1), 0.8), (rnd.uniform(1, 2), 0.7)):
        b.add(ellipsoid((x, 0, 0.0), (w, 0.35, 0.16), n=9, rings=4), M["turf"], "root", "moss")


def build_palisade_burnt(b, M):
    palisade(b, M, 3, (0.9, 2.5), 0.12)
    b.add(log((-3.0, 0.2, 1.15), (0.6, 0.24, 0.8), 0.07, n=6), M["char_x"], "root", "rail")


def build_palisade_burnt_low(b, M):
    palisade(b, M, 8, (0.35, 1.2), 0.35)
    b.add(log((-1.6, -0.9, 0.12), (1.5, -0.6, 0.14), 0.12, n=7), M["char_x"], "root", "stake")


def build_gate_burnt(b, M):
    C = plots.wood_as(M, "char")
    for s, h in ((-1, 4.6), (1, 3.7)):
        post(b, M, s * 2.1, 0, h, 0.24, (s * 0.12, 0.1))
        post(b, M, s * 2.15, 1.9, 1.6 + 0.5 * s, 0.2, (0, 0.1))
        for k in range(4):
            stone(b, M, (s * (2.15 + 0.18 * (k % 2)), -0.3 + 0.7 * k, 0.05), (0.3, 0.26, 0.24), 1100 + 10 * k + s)
    b.add(log((-2.05, 0.1, 4.2), (-2.75, 0.5, 0.2), 0.12), C["wood_z"], "root", "strut")
    b.add(log((2.35, -0.25, 3.3), (3.1, -2.9, 0.15), 0.17), C["wood_y"], "root", "lintel")  # hangs by its end outside the way
    for k in range(5):  # a leaf of the gate, flat in the grass beside the way
        b.add(box((-3.2 - 0.3 * k, -1.9, 0.1 + 0.015 * k), (0.27, 2.4 - 0.25 * (k % 3), 0.06)), C["wood_y"], "root", "leaf")
    b.add(ellipsoid((-3.9, -1.5, 0.08), (0.7, 0.6, 0.12), n=9, rings=4), M["turf"], "root", "moss")


def build_camp_fire_old(b, M):
    rnd = random.Random(6)
    for k in range(11):
        if k == 4:
            continue
        a = 2 * math.pi * k / 11
        r = rnd.uniform(0.11, 0.17)
        stone(b, M, (0.55 * math.cos(a), 0.55 * math.sin(a), 0.05), (r * 1.2, r, r * 0.9), 1200 + k)
    b.add(ellipsoid((0, 0, 0.0), (0.5, 0.5, 0.07), n=14, rings=4), M["cold_ash"], "root", "ash")
    for k in range(6):
        a = k * 1.05 + 0.3
        b.add(log((0.42 * math.cos(a), 0.42 * math.sin(a), 0.1), (0.12 * math.cos(a + 0.5), 0.12 * math.sin(a + 0.5), 0.09), 0.03, n=6), M["char_x"], "root", "stick")
    for x, y in ((0.12, 0.2), (-0.2, -0.05), (0.05, -0.25)):  # the grass comes through
        for j in range(5):
            a = j * 1.3
            b.add(log((x, y, 0.03), (x + 0.07 * math.cos(a), y + 0.07 * math.sin(a), 0.2 + 0.03 * j), 0.008, n=4), M["moss"], "root", "grass")
    b.add(log((-0.9, 1.15, 0.13), (0.8, 1.3, 0.13), 0.16, n=9), M["wood_x"], "root", "seat")
    b.add(ellipsoid((-0.45, 1.19, 0.28), (0.3, 0.12, 0.04), n=8, rings=4), M["moss"], "root", "moss")


def build_belt_foreign(b, M):
    pts = [(-0.34, 0.05), (-0.2, -0.05), (-0.04, 0.0), (0.06, 0.1), (0.2, 0.08), (0.27, 0.0)]
    for (x0, y0), (x1, y1) in zip(pts, pts[1:]):
        c, ang = V(((x0 + x1) / 2, (y0 + y1) / 2, 0.03)), math.degrees(math.atan2(y1 - y0, x1 - x0))
        b.add(village.turn_z(box((0, 0, 0.03), (math.hypot(x1 - x0, y1 - y0) + 0.015, 0.05, 0.014)), ang, (c.x, c.y, 0)), M["strap"], "root", "strap")
    for k in range(12):  # the buckle: a ring of a snake that bites its tail, a tongue across
        a, a2 = 2 * math.pi * k / 12, 2 * math.pi * (k + 1) / 12
        b.add(log((0.33 + 0.075 * math.cos(a), 0.075 * math.sin(a), 0.045), (0.33 + 0.075 * math.cos(a2), 0.075 * math.sin(a2), 0.045), 0.011 + 0.0012 * k, n=6), M["strange_bronze"], "root", "buckle")
    b.add(log((0.26, 0, 0.055), (0.41, 0.005, 0.06), 0.008, n=6), M["strange_bronze"], "root", "buckle")


BUILDERS = {"hall_ruin": build_hall_ruin, "house_ruin": build_house_ruin, "house_ruin_low": build_house_ruin_low,
            "palisade_burnt": build_palisade_burnt, "palisade_burnt_low": build_palisade_burnt_low, "gate_burnt": build_gate_burnt,
            "camp_fire_old": build_camp_fire_old, "belt_foreign": build_belt_foreign}
SMALL = ("camp_fire_old", "belt_foreign")  # group village: no normal and detail maps
# village.py's build, bake, export and review, on this script's models.
village.COLL = "ruins_new"
village.BUILDERS, village.MODELS = BUILDERS, list(BUILDERS)
village.materials = materials
village.TEX_SIZE = {"palisade_burnt": 512, "palisade_burnt_low": 512, "camp_fire_old": 512, "belt_foreign": 256}
village.BOOST = {}
village.SHARP = {}
build, export, review = village.build, village.export, village.review


if __name__ == "__main__" and "--" in sys.argv:
    args = sys.argv[sys.argv.index("--") + 1 :]
    only = args[args.index("--only") + 1].split(",") if "--only" in args else list(BUILDERS)
    exporting = "--export" in args
    for group in ("buildings", "village"):
        names = [n for n in only if (n in SMALL) == (group == "village")]
        if not names:
            continue
        bpy.ops.wm.read_factory_settings(use_empty=True)
        objs = build(bake=exporting or "--bake" in args, tex_dir=os.path.join(REPO, "media", "textures", "decor", group) if exporting else None, only=names)
        if "--review" in args:
            review(args[args.index("--review") + 1], objs)
        if exporting:
            export(objs, os.path.join(REPO, "media", "models", "decor", group))
