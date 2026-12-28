"""The church the party raises in its own land (plan fort-church; design/quests.md), and the scaffold it goes up behind.
Static decor as plots.py, whose materials, build, bake and export it uses: real metres, origin on the ground at the plot's
middle, the front to -Y here (+z in the game's frame). All within the plot, 13 m a side.

    CLI:  tools/render.sh -b --python tools/blender/models/fort_church.py -- [--export] [--bake] [--only fort_church] [--review OUT_DIR]

* fort_church: a small church of field stones, 11 m long, bare: the mason's walls (the nave 6.6 x 7.6 m, a lower choir
  behind), the carpenter's roof of fresh shingles, his door of two plank leaves under a round arch. No cross, no bell, no
  sign of either faith. For plan fort-temple, which dresses it in two ways, what is empty: the arch over the front gable
  (BELL: a bell hangs there, or a bowl of fire stands), the ridge's ends (RIDGE), the wall over the door (SIGN), the strip
  round the walls. The door: 5.25 m before the middle. Boxes: the nave (first: the door is in it), the choir.
* fort_church_scaffold: the same walls 1.7 m high, the door's gap, the round window's centring, poles and planks along the
  front, a heap of stones, a trough of lime, the beams to come. Boxes: the walls with the scaffold, the heaps.
"""

import math
import os
import random
import sys

import bpy
from mathutils import Vector as V

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from order_church import solid, wall  # noqa: E402  (first: it loads village.py anew)
import plots  # noqa: E402  (its fresh wood)
import village  # noqa: E402
from common import REPO, ellipsoid  # noqa: E402
from village import arch, box, extrude, gable_roof, log, plinth, raised, ring_frame, slab, stone, turn_z  # noqa: E402

UP = V((0, 0, 1))
SINK = village.SINK
N, C = 3.3, 2.2  # half widths: the nave, the choir
Y0, Y1, Y2 = -5.2, 2.6, 5.4  # the front, the choir's start, its end
ZN, ZC = 3.7, 2.9  # the walls' tops
PITCH = math.radians(50)
APEX = ZN + N * math.tan(PITCH)
BELL = (0.0, Y0 + 0.3, APEX + 0.95)  # the empty arch's middle
RIDGE = ((0.0, Y0 + 0.6, APEX + 0.2), (0.0, Y1 + 0.3, APEX + 0.2))
SIGN = (0.0, Y0, 5.4)

village.COL.update({
    "dressed": (0.40, 0.375, 0.33),  # cut stone: arches, caps, sills
    "new_shingle": (0.40, 0.27, 0.15), "new_shingle_pale": (0.52, 0.37, 0.22), "new_shingle_dark": (0.12, 0.075, 0.04),
})


def materials():
    M = plots.materials()
    M["dressed"] = village.flat_material("dressed_rock", "dressed", 0.3)
    village.common.detail(M["dressed"], "rock")
    M.update({"new_shingle_" + a: village.shingle_material(a, "new_shingle") for a in "xy"})
    # order_church.py's parts by its names: field stones for its bricks, cut stone for its tiles.
    M.update({"brick": M["fieldstone"], "tile": M["dressed"], "ridge": M["dressed"]})
    return M


def round_arch(w, h, grow=0.0):
    return arch(w, h, w / 2, grow, n=7)


def voussoirs(b, M, o, along, w, h, wide=0.26, proud=0.1):
    """The cut stones round an opening's arch and sides, on a wall whose face goes through o."""
    out = V(along).cross(UP)
    b.add(ring_frame(round_arch(w, h), round_arch(w, h, wide), V(o) + out * (proud / 2), along, UP, proud), M["dressed"], "root", "frame")


def window(b, M, o, along, w=0.55, h=1.5):
    """A small round-headed window: dark, a wooden bar each way, cut stones round it, a sill."""
    o, along = V(o), V(along)
    out = along.cross(UP)
    b.add(extrude(round_arch(w, h), o + out * 0.01, along, UP, 0.06), M["pane"], "root", "pane")
    voussoirs(b, M, o, along, w, h, 0.18, 0.09)
    b.add(slab(o + out * 0.08 - UP * 0.07, along * (w / 2 + 0.24), out * 0.1, UP * 0.07), M["dressed"], "root", "frame")
    raised(b, o + out * 0.04 + UP * (h * 0.48), UP * (h * 0.48), along * 0.03, out * 0.03, M["fresh_z"], "bar")
    for f in (0.3, 0.62):
        raised(b, o + out * 0.04 + UP * (h * f), along * (w / 2), UP * 0.028, out * 0.025, M["fresh_x" if abs(along.x) > 0.5 else "fresh_y"], "bar")


def quoins(b, M, x, y, sx, sy, z0, z1, seed):
    """Cut stones up a corner, long and short in turn."""
    rnd = random.Random(seed)
    z, k = z0, 0
    while z < z1 - 0.12:
        h = min(rnd.uniform(0.3, 0.4), z1 - z)
        a, c = (0.62, 0.36) if k % 2 else (0.36, 0.62)
        b.add(box((x - sx * (a / 2 - 0.04), y - sy * (c / 2 - 0.04), z + h / 2), (a, c, h - 0.02)), M["dressed"], "root", "quoin")
        z += h
        k += 1


def door(b, M):
    w, h = 1.5, 2.55
    o = V((0, Y0, 0.3))
    b.add(extrude(round_arch(w, h), o + V((0, -0.02, 0)), (1, 0, 0), UP, 0.08), M["fresh_planks_x"], "root", "door")
    voussoirs(b, M, o, (1, 0, 0), w, h, 0.34, 0.16)
    raised(b, o + V((0, -0.06, h / 2 - 0.02)), UP * (h / 2 - 0.04), (0.02, 0, 0), (0, -0.015, 0), M["pane"], "bar")
    for x in (-1, 1):
        for z in (0.42, 1.55):
            raised(b, o + V((x * 0.42, -0.06, z)), (0.3, 0, 0), (0, 0, 0.045), (0, -0.03, 0), M["iron"], "iron")
        b.add(box(o + V((x * 0.12, -0.1, 1.05)), (0.045, 0.06, 0.18)), M["iron"], "root", "iron")
    for d, z, half in ((0.95, 0.15, 1.35), (0.5, 0.3, 1.1)):
        b.add(box((0, Y0 - d / 2, (z - SINK) / 2), (2 * half, d, z + SINK)), M["dressed"], "root", "step")


def build_fort_church(b, M):
    foot = 0.45
    for hw, a, c in ((N, Y0 + 0.16, Y1), (C, Y1, Y2)):  # the front stands before it: no two faces in one plane
        plinth(b, M, (0, (a + c) / 2, (foot - SINK) / 2), (2 * hw + 0.26, c - a + 0.26, foot + SINK))
    wall(b, M, (N, Y0), (N, Y1), foot - 0.05, ZN)
    wall(b, M, (-N, Y1), (-N, Y0), foot - 0.05, ZN)
    wall(b, M, (C, Y1), (C, Y2), foot - 0.05, ZC)
    wall(b, M, (-C, Y2), (-C, Y1), foot - 0.05, ZC)
    # The front: the wall and its gable in one, a little over the roof, capped with cut stones; the empty arch on it.
    t, lift = 0.6, 0.45
    flat = 0.85  # half the arch's foot
    zf = ZN + (N - flat) * math.tan(PITCH) + lift
    solid(b, M, [(-N, 0.0), (N, 0.0), (N, ZN + lift), (flat, zf), (-flat, zf), (-N, ZN + lift)], (0, Y0 + t / 2, 0), (1, 0, 0), UP, t)
    arched = round_arch(0.9, 1.45)[1:-1]  # from the right foot over the top to the left one
    foot_l, foot_r = (-0.45, 0.0), (0.45, 0.0)
    outer = [(flat - 0.05, 0.0), (flat - 0.05, 1.95), (0.0, 2.5), (-flat + 0.05, 1.95), (-flat + 0.05, 0.0)]
    inner = [foot_l] + [p for p in reversed(arched) if p not in (foot_l, foot_r)] + [foot_r]
    solid(b, M, outer + inner, (0, Y0 + t / 2, zf), (1, 0, 0), UP, t - 0.06)
    for s in (-1, 1):
        voussoirs(b, M, (0, Y0 + t / 2 + s * (t / 2 - 0.03), zf), (-s, 0, 0), 0.9, 1.45, 0.16, 0.05)
    # The gables behind: over the choir's roof, and the choir's own.
    for hw, y, z in ((N, Y1, ZN), (C, Y2, ZC)):
        rise = hw * math.tan(PITCH)
        solid(b, M, [(-hw, z if hw == C else 0.0), (hw, z if hw == C else 0.0), (hw, z), (0.0, z + rise), (-hw, z)] if hw == N else [(-hw, z), (hw, z), (0.0, z + rise)],
              (0, y - 0.2, 0), (-1, 0, 0), UP, 0.4, faces=(1,), cap="brick")
    wall(b, M, (C, Y2), (-C, Y2), foot - 0.05, ZC)
    for k, (x, y, sx, sy, z) in enumerate(((N, Y0, 1, -1, ZN), (-N, Y0, -1, -1, ZN), (N, Y1, 1, 1, ZN), (-N, Y1, -1, 1, ZN), (C, Y2, 1, 1, ZC), (-C, Y2, -1, 1, ZC))):
        quoins(b, M, x, y, sx, sy, foot, z, 30 + k)
    # The carpenter's: the roofs, the rafters' ends under them, the door.
    R = {**M, "shingle_y": M["new_shingle_y"], "wood_y": M["fresh_y"]}
    for hw, a, c, z in ((N, Y0 + t, Y1 + 0.35, ZN), (C, Y1 - 0.1, Y2 + 0.35, ZC)):
        gable_roof(b, R, c - a, hw, z, PITCH, "shingle", 0.42, 0.42, heads=False, mat_axis="y", place=lambda g, m=(a + c) / 2: turn_z(g, 90, (0, m, 0)))
        n = round((c - a) / 0.8)
        for k in range(n):
            y = a + 0.25 + (c - a - 0.5) * k / (n - 1)
            for s in (-1, 1):
                p = V((s * (hw - 0.05), y, z - 0.03))
                q = V((s * (hw + 0.38), y, z - 0.03 - 0.43 * math.tan(PITCH)))
                b.add(slab((p + q) / 2, (q - p) / 2, (0, 0.05, 0), V((0.05 * s * math.sin(PITCH), 0, 0.05 * math.cos(PITCH)))), M["fresh_x"], "root", "rafter")
        for s in (-1, 1):  # the barge boards of the back gable
            village.barge(b, M["fresh_z"], s, c + 0.03, z + hw * math.tan(PITCH), PITCH, (hw + 0.42) / math.cos(PITCH), 0.13, -0.12)
    door(b, M)
    for s in (-1, 1):
        for y in (-3.1, -0.4 - 0.3):
            window(b, M, (s * N, y, 1.55), (0, s, 0))
        window(b, M, (s * C, (Y1 + Y2) / 2 + 0.1, 1.2), (0, s, 0), 0.45, 1.1)
    window(b, M, (0, Y2, 1.35), (-1, 0, 0), 0.6, 1.5)
    # A round window high in the front gable, over the wall kept free for a sign.
    ring = lambda r: [(r * math.cos(2 * math.pi * k / 16), r * math.sin(2 * math.pi * k / 16)) for k in range(16)]  # noqa: E731
    o = V((0, Y0, 6.05))
    b.add(extrude(ring(0.3), o + V((0, -0.01, 0)), (1, 0, 0), UP, 0.06), M["pane"], "root", "pane")
    b.add(ring_frame(ring(0.3), ring(0.5), o + V((0, -0.05, 0)), (1, 0, 0), UP, 0.1), M["dressed"], "root", "frame")


def heap(b, M, c, size, n, seed, big=0.24):
    rnd = random.Random(seed)
    for k in range(n):
        a, r = rnd.uniform(0, 2 * math.pi), math.sqrt(rnd.random())
        s = big * rnd.uniform(0.7, 1.15)
        stone(b, M, (c[0] + size[0] * r * math.cos(a), c[1] + size[1] * r * math.sin(a), 0.1 + size[2] * (1 - r) * rnd.uniform(0.7, 1)), (s * 1.2, s, s * 0.8), seed * 50 + k)


def build_fort_church_scaffold(b, M):
    # The walls so far, each stretch ending where its last course does.
    rnd = random.Random(5)
    t = 0.6
    runs = [((-N, Y0), (-0.78, Y0)), ((0.78, Y0), (N, Y0)), ((N, Y0), (N, Y1)), ((N, Y1), (C, Y1)), ((C, Y1), (C, Y2)), ((C, Y2), (-C, Y2)),
            ((-C, Y2), (-C, Y1)), ((-C, Y1), (-N, Y1)), ((-N, Y1), (-N, Y0))]
    for p0, p1 in runs:
        a, c = V((*p0, 0)), V((*p1, 0))
        d = (c - a).normalized()
        inward = UP.cross(d)
        length = (c - a).length
        n = max(1, round(length / 1.3))
        for k in range(n):
            h = 1.55 + rnd.uniform(-0.28, 0.28) - (0.45 if p0[1] >= Y1 and p1[1] >= Y1 else 0.0)
            m = a + d * (length * (k + 0.5) / n) + inward * (t / 2) + UP * ((h - SINK) / 2)
            b.add(slab(m, d * (length / n / 2 + (0.02 if k % 2 else 0.0)), inward * (t / 2 - (0.012 if k % 2 else 0.0)), UP * ((h + SINK) / 2)), M["fieldstone"], "root", "wall")
    for x, y, sx, sy in ((N, Y0, 1, -1), (-N, Y0, -1, -1)):
        quoins(b, M, x, y, sx, sy, 0.0, 1.5, 60 + int(x))
    for s in (-1, 1):  # the door's cut stones; the centring its arch will be laid on
        b.add(box((s * 0.93, Y0 + 0.2, 0.98), (0.3, 0.72, 1.96 + 2 * SINK)), M["dressed"], "root", "jamb")
    b.add(extrude([(0.75 * math.cos(math.pi * k / 10), 0.75 * math.sin(math.pi * k / 10)) for k in range(11)], (0, Y0 + 0.2, 2.0), (1, 0, 0), UP, 0.4), M["fresh_planks_x"], "root", "centring")
    b.add(log((0, Y0 + 0.2, -SINK), (0, Y0 + 0.2, 2.05), 0.07, n=6), M["fresh_z"], "root", "prop")
    # The carpenter's scaffold along the front's two sides, off the way to the door.
    y0, y1 = Y0 - 0.2, Y0 - 1.05
    for s in (-1, 1):
        for x in (1.25, 3.6):
            for y in (y0, y1):
                b.add(log((s * x, y, -SINK), (s * x, y, 3.3 if y == y1 else 2.9), 0.06, n=6), M["fresh_z"], "root", "pole")
            b.add(log((s * x, y0 + 0.12, 1.5), (s * x, y1 - 0.18, 1.5), 0.05, n=6), M["fresh_y"], "root", "pole")
        for z in (1.4, 2.6):
            b.add(log((s * 1.05, y1, z), (s * 3.85, y1, z), 0.045, n=6), M["fresh_x"], "root", "rail")
        for k in range(3):
            b.add(box((s * 2.4 + 0.06 * (k - 1), y0 - 0.12 - 0.29 * k, 1.58), (2.8, 0.26, 0.05)), M["fresh_planks_x"], "root", "plank")
    b.add(log((-3.6, y1, 0.1), (-1.25, y1, 1.4), 0.04, n=6), M["fresh_x"], "root", "brace")
    for x in (3.0, 3.42):  # the ladder
        b.add(log((x, y1 - 0.18, -SINK), (x, y1 - 0.02, 2.3), 0.035, n=6), M["fresh_z"], "root", "ladder")
    for k in range(6):
        z = 0.3 + 0.33 * k
        b.add(log((2.97, y1 - 0.17 + 0.02 * k, z), (3.45, y1 - 0.17 + 0.02 * k, z), 0.022, n=5), M["fresh_x"], "root", "rung")
    # What waits: field stones, squared beams, a trough of lime with its hoe, inside the nave a stack of planks.
    heap(b, M, (5.1, -1.2), (0.95, 1.5, 0.6), 34, 3)
    heap(b, M, (-5.0, 2.7), (0.8, 0.9, 0.35), 16, 4)
    for row, count in enumerate((4, 3)):
        for k in range(count):
            b.add(box((-5.1 + (k - (count - 1) / 2) * 0.3, -1.6, 0.13 + row * 0.27), (0.25, 4.4, 0.25)), M["fresh_y"], "root", "beam")
    b.add(box((4.95, 2.6, 0.14), (1.5, 0.9, 0.28)), M["fresh_x"], "root", "trough")
    b.add(ellipsoid((4.95, 2.6, 0.26), (0.66, 0.36, 0.1), n=14, rings=4), M["lime"], "root", "lime")
    b.add(log((4.6, 2.5, 0.3), (5.6, 3.3, 1.1), 0.032, n=5), M["wood_x"], "root", "hoe")
    for k in range(5):
        b.add(box((-0.9 + 0.03 * (k % 2), -1.2, 0.05 + 0.06 * k), (0.9, 4.2, 0.05)), M["fresh_planks_x"], "root", "stack")


BUILDERS = {"fort_church": build_fort_church, "fort_church_scaffold": build_fort_church_scaffold}
village.COLL = "fort_church_new"
village.BUILDERS, village.MODELS = BUILDERS, list(BUILDERS)
village.materials = materials
village.TEX_SIZE = {"fort_church": 2048}
village.BOOST = {}
village.SHARP = {name: 40 for name in BUILDERS}
build, export, review = village.build, village.export, village.review


if __name__ == "__main__" and "--" in sys.argv:
    args = sys.argv[sys.argv.index("--") + 1 :]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    only = args[args.index("--only") + 1].split(",") if "--only" in args else None
    exporting = "--export" in args
    tex_dir = os.path.join(REPO, "media", "textures", "decor", "buildings")
    objs = build(bake=exporting or "--bake" in args, tex_dir=tex_dir if exporting else None, only=only)
    if "--review" in args:
        review(args[args.index("--review") + 1], objs)
    if exporting:
        export(objs, os.path.join(REPO, "media", "models", "decor", "buildings"))
