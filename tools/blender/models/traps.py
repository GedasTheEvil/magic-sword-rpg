"""What the perceptive see of a trap and of a secret door (plan traps-secret-doors). Static decor, real metres.

    CLI:  blender -b --python tools/blender/models/traps.py -- [--export] [--only trap_plate,...] [--review OUT_DIR]

* trap_plate: a floor trap's stone, 1 m square, lying loose in its dark gap, an iron pin glinting at each corner. Origin
  on the floor at the middle.
* secret_line: the crack round a hollow wall, 1.6 m wide and 2.1 m high (SECRET_WIDTH, SECRET_HEIGHT in src/world/indoor.h): dark, with a
  chipped edge a little lighter, never bright by torch light. Origin on the floor at the wall's face, its front to -Y (the game's south at yaw 0).
"""

import importlib
import os
import random
import sys

import bpy
from mathutils import Vector as V

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import common  # noqa: E402
import flora  # noqa: E402
import proving_grounds as pg  # noqa: E402

importlib.reload(common)
importlib.reload(pg)
from common import REPO, ellipsoid  # noqa: E402

PLATE = 0.47  # half the slab
WIDE, HIGH = 1.6, 2.1


def materials():
    return {
        "slab": pg.material("tr_slab", (0.16, 0.15, 0.135), (0.30, 0.285, 0.26), (0.43, 0.41, 0.37), 13.0),
        "gap": common.make_material("tr_gap", ("solid", "gap"), {"gap": (0.010, 0.009, 0.008)}),
        "pin": common.make_material("tr_pin", ("solid", "pin"), {"pin": common.metal((0.62, 0.58, 0.50), 0.8)}),
        "chip": pg.material("tr_chip", (0.055, 0.050, 0.042), (0.085, 0.078, 0.066), (0.13, 0.12, 0.10), 40.0),
    }


def sheet(points, faces):
    return points, faces, [[(0, 0)] * len(f) for f in faces]


def build_trap_plate(b, M):
    rnd = random.Random(31)
    g = PLATE + 0.055
    b.add(sheet([V((-g, -g, 0.006)), V((g, -g, 0.006)), V((g, g, 0.006)), V((-g, g, 0.006))], [[0, 1, 2, 3]]), M["gap"], "root", "gap")
    n = 10  # the slab: an uneven top, its rim worn round and out of true
    verts, faces = [], []
    for j in range(n + 1):
        for i in range(n + 1):
            x, y = (2 * i / n - 1) * PLATE, (2 * j / n - 1) * PLATE
            rim = i in (0, n) or j in (0, n)
            wob = 0.012 if rim else 0.0
            verts.append(V((x + rnd.uniform(-wob, wob), y + rnd.uniform(-wob, wob),
                            0.010 if rim else 0.030 + rnd.uniform(-0.004, 0.004))))
    for j in range(n):
        for i in range(n):
            a = j * (n + 1) + i
            faces.append([a, a + 1, a + n + 2, a + n + 1])
    b.add(sheet(verts, faces), M["slab"], "root", "slab")
    for sx in (-1, 1):
        for sy in (-1, 1):
            b.add(ellipsoid(V((sx * (PLATE - 0.075), sy * (PLATE - 0.075), 0.030)), (0.024, 0.024, 0.016), n=10, rings=5),
                  M["pin"], "root", "pin")


def build_secret_line(b, M):
    rnd = random.Random(47)
    h = WIDE / 2 - 0.02
    top = HIGH - 0.03
    path = []
    for (x0, z0), (x1, z1), steps in (((-h, 0.0), (-h, top), 14), ((-h, top), (h, top), 11), ((h, top), (h, 0.0), 14)):
        for k in range(steps):
            t = k / steps
            jag = 0.0 if k == 0 else rnd.uniform(-0.016, 0.016)
            across = V((0, 0, jag)) if z0 == z1 else V((jag, 0, 0))
            path.append(V((x0 + (x1 - x0) * t, 0, z0 + (z1 - z0) * t)) + across)
    path.append(V((h, 0, 0.0)))

    def ribbon(half, y, shift, mat, tag):
        verts, faces = [], []
        for k, p in enumerate(path):
            a, c = path[max(k - 1, 0)], path[min(k + 1, len(path) - 1)]
            d = (c - a).normalized()
            out = V((-d.z, 0, d.x))  # to the left of the way: outwards of the frame
            w = half * rnd.uniform(0.75, 1.3)
            verts += [p + out * (shift + w) + V((0, y, 0)), p + out * (shift - w) + V((0, y, 0))]
        for k in range(len(path) - 1):
            faces.append([2 * k, 2 * k + 1, 2 * k + 3, 2 * k + 2])
        b.add(sheet(verts, faces), mat, "root", tag)

    ribbon(0.021, -0.008, 0.012, M["chip"], "chip")
    ribbon(0.015, -0.012, 0.0, M["gap"], "gap")


pg.COLL = "traps_new"
pg.MODELS = ["trap_plate", "secret_line"]
pg.BUILDERS = {"trap_plate": build_trap_plate, "secret_line": build_secret_line}
pg.TEX_SIZE = {"trap_plate": 512, "secret_line": 512}
pg.AO = {"trap_plate": 0.03, "secret_line": 0.01}
pg.materials = materials


def main():
    args = sys.argv[sys.argv.index("--") + 1:]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    only = args[args.index("--only") + 1].split(",") if "--only" in args else None
    objs = pg.build(only, "--export" in args)
    if "--review" in args:
        flora.review(args[args.index("--review") + 1], objs)
    if "--export" in args:
        flora.export(objs, os.path.join(REPO, "media", "models", *pg.GROUP))


if __name__ == "__main__" and "--" in sys.argv:
    main()
