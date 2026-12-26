"""The dungeons' chest (plan dungeon-chests), shut and open. Static decor, real metres, origin on the floor at the middle,
its front to -Y (the game's south at yaw 0).

    CLI:  blender -b --python tools/blender/models/chests.py -- [--export] [--only chest_shut,...] [--review OUT_DIR]

* chest_shut: a box of dark oak planks 0.96 m wide, 0.56 m deep, 0.66 m high on two sledge feet, bound with iron straps and corner
  irons, a low arched lid, a hasp with a lock plate and a ring at each end. Its foot goes a hand under the floor: a
  sloping floor never shows a gap.
* chest_open: the same, its lid laid back on its hinges, the box empty, lined with linen gone grey.

One box in decor.tsv serves both: the lid behind stands over the wall side, which nobody walks.
"""

import importlib
import math
import os
import random
import sys

import bpy
from mathutils import Matrix
from mathutils import Vector as V

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import common  # noqa: E402
import flora  # noqa: E402
import proving_grounds as pg  # noqa: E402

importlib.reload(common)
importlib.reload(pg)
from common import REPO, ellipsoid, transform, tube  # noqa: E402
from decor import xbox  # noqa: E402

W, D, WALL = 0.46, 0.26, 0.035  # half the width and the depth; the planks' thickness
FOOT, RIM, ARCH = 0.07, 0.46, 0.15  # the box's floor and rim; the lid's rise over the rim
SINK = -0.10  # how far the feet go under the floor
OPEN = math.radians(104)
STRAPS = (-0.27, 0.27)
PLANK_GAP = 0.004


def materials():
    return {
        "oak": pg.material("ch_oak", (0.045, 0.028, 0.015), (0.16, 0.10, 0.055), (0.29, 0.195, 0.115), 8.0, (0.7, 6, 6)),
        "end": pg.material("ch_end", (0.04, 0.025, 0.014), (0.13, 0.082, 0.046), (0.23, 0.155, 0.092), 8.0, (6, 0.7, 6)),
        "linen": pg.material("ch_linen", (0.11, 0.095, 0.075), (0.23, 0.205, 0.165), (0.33, 0.30, 0.25), 30.0),
        "iron": common.make_material("ch_iron", ("solid", "iron"), {"iron": common.metal((0.25, 0.245, 0.24), 0.45)}),
        "bright": common.make_material("ch_bright", ("solid", "bright"), {"bright": common.metal((0.42, 0.40, 0.37), 0.6)}),
        "hole": common.make_material("ch_hole", ("solid", "hole"), {"hole": (0.012, 0.010, 0.009)}),
    }


def nail(b, M, at, out, fn=None):
    dome = ellipsoid(V(at) + V(out) * 0.002, (0.013, 0.013, 0.008), n=7, rings=3, axis=V(out), ref=V((0, 0, 1)) if abs(out[2]) < 0.5 else V((0, 1, 0)))
    b.add(transform(dome, fn) if fn else dome, M["bright"], "root", "nail")


def part(b, geo, mat, tag, fn=None):
    b.add(transform(geo, fn) if fn else geo, mat, "root", tag)


def arch(y):
    """The lid's top over the rim at depth y: a flat arch."""
    t = min(1.0, abs(y) / (D + 0.015))
    return 0.035 + (ARCH - 0.035) * math.sqrt(max(0.0, 1 - t ** 2.2))


def shell(x0, x1, lift, thick, steps=9):
    """The lid's bent board (or a strap over it) from x0 to x1: `lift` over the arch, `thick` deep."""
    ys = [-(D + 0.015) * math.cos(math.pi * k / steps) for k in range(steps + 1)]
    verts, faces, uvs = [], [], []
    outer, inner = [], []
    for y in ys:
        n = V((0, 2.2 * y / D * 0.45, 1)).normalized()
        p = V((0, y, RIM + arch(y)))
        outer.append(p + n * lift)
        inner.append(p + n * (lift - thick))
    ring = outer + inner[::-1]
    for x in (x0, x1):
        verts += [V((x, p.y, p.z)) for p in ring]
    m = len(ring)
    for k in range(m):
        q = [k, (k + 1) % m, m + (k + 1) % m, m + k]
        faces.append(q[::-1])
        uvs.append([(0, 0), (1, 0), (1, 1), (0, 1)])
    for k in range(steps):  # the ends, in quads
        a, c = k, m - 1 - k
        for base, flip in ((0, False), (m, True)):
            q = [base + a, base + a + 1, base + c - 1, base + c]
            faces.append(q[::-1] if flip else q)
            uvs.append([(0, 0), (1, 0), (1, 1), (0, 1)])
    return verts, faces, uvs


def lid(b, M, fn):
    # The front and back boards and the two arched ends under the bent top.
    top = RIM + 0.035
    for s in (-1, 1):
        part(b, xbox(-W - 0.015, W + 0.015, min(s * (D + 0.015), s * (D - 0.02)), max(s * (D + 0.015), s * (D - 0.02)), RIM + 0.004, top + 0.01),
             M["oak"], "lid", fn)
    part(b, shell(-W - 0.015, W + 0.015, 0.0, 0.03), M["oak"], "lid", fn)
    for s in (-1, 1):  # the ends: a stack of boards narrowing under the arch
        x0, x1 = sorted((s * (W + 0.010), s * (W - 0.025)))
        for k in range(4):
            z0, z1 = RIM + 0.004 + 0.034 * k, RIM + 0.004 + 0.034 * (k + 1) + 0.002
            half = D
            while half > 0.02 and RIM + arch(half) < z1 + 0.004:
                half -= 0.005
            part(b, xbox(x0, x1, -half, half, z0, z1), M["end"], "lid", fn)
    for x in STRAPS + (-W + 0.012, W - 0.012):
        wide = 0.030 if abs(x) < 0.4 else 0.026
        part(b, shell(x - wide, x + wide, 0.007, 0.012), M["iron"], "iron", fn)
        for y in (-0.21, -0.09, 0.09, 0.21):
            n = V((0, 2.2 * y / D * 0.45, 1)).normalized()
            nail(b, M, V((x, y, RIM + arch(y))) + n * 0.008, n, fn)
    # The hasp down over the lock plate.
    part(b, xbox(-0.035, 0.035, -D - 0.032, -D - 0.018, RIM - 0.055, RIM + 0.055), M["iron"], "iron", fn)
    part(b, ellipsoid((0, -D - 0.036, RIM - 0.045), (0.020, 0.012, 0.020), n=8, rings=5), M["bright"], "nail", fn)


def body(b, M, hollow):
    rnd = random.Random(7)
    for s in (-1, 1):  # the sledge feet
        part(b, xbox(-W + 0.01, W - 0.01, min(s * 0.13, s * 0.24), max(s * 0.13, s * 0.24), SINK, FOOT), M["oak"], "foot")
    planks = 3
    h = (RIM - FOOT) / planks
    for s in (-1, 1):  # front and back, three planks each, a hair apart in depth
        for k in range(planks):
            out = D - rnd.uniform(0.0, 0.006)
            y0, y1 = sorted((s * out, s * (D - WALL)))
            part(b, xbox(-W, W, y0, y1, FOOT + h * k + PLANK_GAP / 2, FOOT + h * (k + 1) - PLANK_GAP / 2), M["oak"], "plank")
    for s in (-1, 1):  # the ends
        for k in range(planks):
            out = W - 0.004 - rnd.uniform(0.0, 0.005)
            x0, x1 = sorted((s * out, s * (W - WALL)))
            part(b, xbox(x0, x1, -D + 0.008, D - 0.008, FOOT + h * k + PLANK_GAP / 2, FOOT + h * (k + 1) - PLANK_GAP / 2), M["end"], "plank")
    inner = 0.02
    part(b, xbox(-W + inner, W - inner, -D + inner, D - inner, FOOT - 0.01, FOOT + 0.02), M["linen" if hollow else "oak"], "floor")
    if hollow:  # the lining: thin sheets against the planks, and one rumpled on the floor
        t = WALL + 0.006
        zs = (FOOT + 0.02, RIM - 0.025)
        part(b, xbox(-W + WALL, W - WALL, -D + WALL, -D + t, *zs), M["linen"], "lining")
        part(b, xbox(-W + WALL, W - WALL, D - t, D - WALL, *zs), M["linen"], "lining")
        part(b, xbox(-W + WALL, -W + t, -D + t, D - t, *zs), M["linen"], "lining")
        part(b, xbox(W - t, W - WALL, -D + t, D - t, *zs), M["linen"], "lining")
        for k in range(5):
            c = V((rnd.uniform(-0.33, 0.33), rnd.uniform(-0.12, 0.12), FOOT + 0.02))
            part(b, ellipsoid(c, (rnd.uniform(0.08, 0.14), rnd.uniform(0.03, 0.06), 0.022), n=8, rings=4), M["linen"], "lining")
    # The irons: straps down front and back, corner angles, the lock plate, the rings.
    for s in (-1, 1):
        y0, y1 = sorted((s * (D - 0.004), s * (D + 0.007)))
        for x in STRAPS:
            part(b, xbox(x - 0.030, x + 0.030, y0, y1, FOOT - 0.01, RIM - 0.004), M["iron"], "iron")
            for z in (0.12, 0.26, 0.40):
                nail(b, M, (x, s * (D + 0.007), z), (0, s, 0))
        for e in (-1, 1):
            x0, x1 = sorted((e * (W + 0.006), e * (W - 0.055)))
            for z0, z1 in ((FOOT - 0.012, FOOT + 0.075), (RIM - 0.079, RIM - 0.004)):
                part(b, xbox(x0, x1, y0, y1, z0, z1), M["iron"], "iron")
                xs = sorted((e * (W - 0.008), e * (W + 0.006)))
                ys = sorted((s * (D + 0.006), s * (D - 0.055)))
                part(b, xbox(*xs, *ys, z0, z1), M["iron"], "iron")
                nail(b, M, (e * (W - 0.028), s * (D + 0.007), (z0 + z1) / 2), (0, s, 0))
    part(b, xbox(-0.065, 0.065, -D - 0.012, -D + 0.004, RIM - 0.155, RIM - 0.006), M["iron"], "iron")
    part(b, xbox(-0.007, 0.007, -D - 0.0135, -D - 0.008, RIM - 0.135, RIM - 0.095), M["hole"], "lock")
    part(b, ellipsoid((0, -D - 0.011, RIM - 0.095), (0.013, 0.004, 0.013), n=9, rings=4), M["hole"], "lock")
    for e in (-1, 1):
        part(b, xbox(*sorted((e * (W - 0.006), e * (W + 0.010))), -0.035, 0.035, 0.31, 0.36), M["iron"], "iron")
        ring = [(V((e * (W + 0.016), 0.062 * math.sin(2 * math.pi * k / 14), 0.275 + 0.062 * math.cos(2 * math.pi * k / 14))), 0.008, 0.008)
                for k in range(14)]
        part(b, tube(ring, sub=1, n=6, ref=V((1, 0, 0)), closed=True), M["bright"], "ring")


def build_shut(b, M):
    body(b, M, False)
    lid(b, M, None)


def build_open(b, M):
    body(b, M, True)
    hinge = V((0, D + 0.012, RIM + 0.004))
    turn = Matrix.Rotation(-OPEN, 3, "X")
    lid(b, M, lambda v: hinge + turn @ (V(v) - hinge))


pg.COLL = "chests_new"
pg.MODELS = ["chest_shut", "chest_open"]
pg.BUILDERS = {"chest_shut": build_shut, "chest_open": build_open}
pg.TEX_SIZE = {"chest_shut": 1024, "chest_open": 1024}
pg.AO = {"chest_shut": 0.2, "chest_open": 0.25}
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
