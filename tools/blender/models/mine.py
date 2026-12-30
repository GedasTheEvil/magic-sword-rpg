"""The old mine under Vilkakalnis (plan vilkakalnis-mine): the nykštukai's gate and draw-bench, the husk of the black stone and
what the strangers' trade left behind. Static decor as proving_grounds.py, whose materials, build and bake it uses: real
metres, origin on the floor at the middle, the front to -Y (+z in the game's frame).

    CLI:  tools/render.sh -b --python tools/blender/models/mine.py -- [--export] [--only city_gate,...] [--review OUT_DIR]

* city_gate: the shut gate of the nykštukai's city, 5 m wide and 5 m high against a wall (its origin on the wall's face): two granite
  leaves without a handle or a keyhole, a coil of black wire laid into them across the seam, a watcher's slit at their own eye height, shut.
* draw_bench: a wire-smith's bench, 2.2 m: the iron plate with its row of holes, a rod going in thick and coming out as black
  wire, the drum that pulls it, finished coils against the legs. Its top is 0.62 m high.
* sky_stone: what is left of the stone that fell: a scorched husk, chiselled hollow from one side, its top cut flat at 0.6 m.
* cube_stone (plan saturn-signs): a flat stone in the fort's yard, a black cube on it, the devil worshippers' crescent and
  Saturn painted beside it in blood red.
* black_wire, black_cube, tally_loads: the quest items as they lie (quest.tsv `lies`). --export also renders their inventory
  pictures (media/textures/inventory/quest/).
"""

import importlib
import math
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
from common import REPO, ellipsoid, tube  # noqa: E402
from trees import lumpy  # noqa: E402

GATE_W, GATE_H = 5.0, 5.0
LEAF, LEAF_H = 1.55, 3.95  # a leaf's width and height
CUBE = 0.13
# An item's picture: cells wide and high, the metres its height shows.
PICTURES = {"black_wire": (1, 1, 0.40), "black_cube": (1, 1, 0.26), "tally_loads": (1, 2, 0.60)}


def materials():
    solid = common.make_material
    return {
        "granite": pg.material("mn_granite", (0.17, 0.165, 0.16), (0.33, 0.32, 0.31), (0.47, 0.455, 0.44), 11.0),
        "leaf": pg.material("mn_leaf", (0.12, 0.12, 0.125), (0.225, 0.225, 0.235), (0.32, 0.32, 0.33), 9.0),
        "gap": solid("mn_gap", ("solid", "gap"), {"gap": (0.008, 0.008, 0.008)}),
        "black": solid("mn_black", ("solid", "black"), {"black": common.metal((0.075, 0.078, 0.095), 0.9)}),
        "iron": solid("mn_iron", ("solid", "iron"), {"iron": common.metal((0.27, 0.26, 0.25), 0.7)}),
        "copper": solid("mn_copper", ("solid", "copper"), {"copper": common.metal((0.50, 0.27, 0.13), 0.8)}),
        "oak": pg.material("mn_oak", (0.11, 0.07, 0.04), (0.26, 0.175, 0.10), (0.40, 0.285, 0.175), 7.0, (1, 6, 6)),
        "stick": pg.material("mn_stick", (0.32, 0.23, 0.13), (0.50, 0.385, 0.235), (0.63, 0.51, 0.34), 30.0, (6, 1, 6)),
        "cut": pg.material("mn_cut", (0.09, 0.06, 0.035), (0.14, 0.095, 0.055), (0.19, 0.13, 0.08), 40.0),
        "rust": pg.material("mn_rust", (0.27, 0.05, 0.03), (0.38, 0.08, 0.05), (0.46, 0.12, 0.07), 40.0),
        "husk": pg.material("mn_husk", (0.018, 0.018, 0.021), (0.055, 0.053, 0.056), (0.15, 0.14, 0.135), 7.0),
        "fresh": pg.material("mn_fresh", (0.13, 0.135, 0.15), (0.21, 0.215, 0.235), (0.32, 0.325, 0.345), 16.0),
        "cube": pg.material("mn_cube", (0.008, 0.008, 0.009), (0.016, 0.016, 0.018), (0.028, 0.028, 0.031), 30.0),
        "blood": pg.material("mn_blood", (0.10, 0.008, 0.01), (0.17, 0.02, 0.022), (0.22, 0.04, 0.035), 40.0),
    }


def block(x0, x1, y0, y1, z0, z1, r=0.02):
    """A box with its edges broken by r."""
    c = ((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2)
    h = ((x1 - x0) / 2, (y1 - y0) / 2, (z1 - z0) / 2)
    verts, index = [], {}
    for sx in (-1, 1):
        for sy in (-1, 1):
            for sz in (-1, 1):
                s = (sx, sy, sz)
                for a in range(3):  # the corner's point on the face across axis a
                    index[s, a] = len(verts)
                    verts.append(V([c[k] + s[k] * (h[k] - (0 if k == a else r)) for k in range(3)]))
    faces = []

    def face(points):
        mid = sum((verts[p] for p in points), V()) / len(points)
        n = (verts[points[1]] - verts[points[0]]).cross(verts[points[2]] - verts[points[1]])
        faces.append(points if n.dot(mid - V(c)) > 0 else points[::-1])

    for a in range(3):
        u, v = [k for k in range(3) if k != a]

        def corner(sa, su, sv, a=a, u=u, v=v):
            s = [0, 0, 0]
            s[a], s[u], s[v] = sa, su, sv
            return tuple(s)

        for sa in (-1, 1):
            face([index[corner(sa, su, sv), a] for su, sv in ((-1, -1), (1, -1), (1, 1), (-1, 1))])
        for su in (-1, 1):  # the edges along axis a
            for sv in (-1, 1):
                lo, hi = corner(-1, su, sv), corner(1, su, sv)
                face([index[lo, u], index[hi, u], index[hi, v], index[lo, v]])
    for sx in (-1, 1):
        for sy in (-1, 1):
            for sz in (-1, 1):
                face([index[(sx, sy, sz), a] for a in range(3)])
    return verts, faces, [[(0, 0)] * len(f) for f in faces]


def coil(c, r, turns, wire, n=16, lean=0.0, rnd=None):
    """A hand's coil of wire round Z at c: turns lying over each other, a little out of true."""
    keys = []
    for k in range(int(turns * n) + 1):
        a = 2 * math.pi * k / n
        rr = r + (rnd.uniform(-0.12, 0.12) * r * 0.4 if rnd else 0) + wire * 1.3 * math.sin(a * 0.37)
        keys.append((V((rr * math.cos(a), rr * math.sin(a) * math.cos(lean), wire * (1 + 0.9 * k / n) + rr * math.sin(a) * math.sin(lean)))
                     + V(c), wire, wire))
    return tube(keys, sub=1, n=5, ref=V((0, 0, 1)))


def build_city_gate(b, M):
    rnd = random.Random(61)
    w, t = GATE_W / 2, LEAF_H + 0.12
    b.add(block(-w + 0.2, w - 0.2, -0.05, 0.1, 0, GATE_H - 0.1), M["gap"], "root", "gap")
    for side in (-1, 1):  # the jambs: great blocks, each course a little in or out
        for k in range(5):
            z0, z1 = k * t / 5, (k + 1) * t / 5
            x = sorted((side * (LEAF + 0.08), side * (w - 0.02 * rnd.uniform(0, 1.5))))
            b.add(block(x[0], x[1], -0.52 - rnd.uniform(0, 0.03), 0.1, z0 + 0.008, z1 - 0.008, 0.035), M["granite"], "root", "jamb")
        x = sorted((side * (LEAF + 0.02), side * (LEAF + 0.10)))
        b.add(block(x[0], x[1], -0.42, 0.1, 0, t, 0.02), M["granite"], "root", "jamb")
    b.add(block(-w - 0.06, w + 0.06, -0.62, 0.1, t, t + 0.55, 0.05), M["granite"], "root", "lintel")
    b.add(block(-w + 0.35, w - 0.35, -0.54, 0.1, t + 0.55, GATE_H, 0.05), M["granite"], "root", "lintel")
    b.add(block(-0.42, 0.42, -0.70, -0.5, t + 0.04, GATE_H - 0.12, 0.05), M["granite"], "root", "key")  # the keystone, a hammer on it
    b.add(block(-0.24, 0.24, -0.735, -0.69, t + 0.44, t + 0.62, 0.012), M["black"], "root", "sign")
    b.add(block(-0.035, 0.035, -0.73, -0.69, t + 0.12, t + 0.46, 0.01), M["black"], "root", "sign")
    for side in (-1, 1):  # the leaves
        x = sorted((side * 0.012, side * LEAF))
        b.add(block(x[0], x[1], -0.28, 0.05, 0.02, LEAF_H, 0.025), M["leaf"], "root", "leaf")
        for z in (0.42, 3.52):
            b.add(block(x[0] + 0.03, x[1] - 0.03, -0.315, -0.27, z - 0.13, z + 0.13, 0.012), M["iron"], "root", "band")
            for k in range(5):
                b.add(ellipsoid(V((side * (0.17 + 0.30 * k), -0.317, z)), (0.045, 0.028, 0.045), n=9, rings=5), M["iron"], "root", "stud")
        # A line of wire let into the leaf all round.
        c0, c1, z0, z1 = side * 0.14, side * (LEAF - 0.13), 0.72, 3.22
        frame = [V((c0, -0.283, z0)), V((c1, -0.283, z0)), V((c1, -0.283, z1)), V((c0, -0.283, z1)), V((c0, -0.283, z0))]
        for p, q in zip(frame, frame[1:]):
            b.add(tube([(p, 0.016, 0.016), (q, 0.016, 0.016)], sub=1, n=6, ref=V((0, 1, 0))), M["copper"], "root", "line")
    turns, n = 4.0, 26  # the coil across the seam: their sign, a wire wound outwards
    keys = []
    for k in range(int(turns * n) + 1):
        a = 2 * math.pi * k / n
        r = 0.07 + 0.80 * k / (turns * n)
        keys.append((V((r * math.sin(a), -0.292, 2.0 + r * math.cos(a))), 0.034, 0.034))
    b.add(tube(keys, sub=1, n=6, ref=V((0, 1, 0))), M["black"], "root", "coil")
    b.add(block(0.52, 0.90, -0.33, -0.27, 0.95, 1.09, 0.012), M["iron"], "root", "slit")  # the slit's shutter, shut
    b.add(block(0.55, 0.87, -0.338, -0.32, 1.014, 1.026, 0.002), M["gap"], "root", "slit")


def build_draw_bench(b, M):
    rnd = random.Random(67)
    top = 0.62
    b.add(block(-1.1, 1.1, -0.27, 0.27, top - 0.10, top, 0.015), M["oak"], "root", "plank")
    for x in (-0.9, 0.9):
        for y in (-0.2, 0.2):
            b.add(tube([(V((x * 1.06, y * 1.35, -0.02)), 0.05, 0.05), (V((x, y, top - 0.08)), 0.045, 0.045)], sub=1, n=8, ref=V((1, 0, 0))),
                  M["oak"], "root", "leg")
    b.add(block(-0.95, 0.95, -0.035, 0.035, 0.16, 0.22, 0.01), M["oak"], "root", "stretcher")
    b.add(block(-0.19, -0.13, -0.24, 0.24, top - 0.02, top + 0.30, 0.008), M["iron"], "root", "plate")
    for y in (-0.17, 0.17):  # what holds the plate
        b.add(block(-0.13, 0.04, y - 0.04, y + 0.04, top - 0.01, top + 0.22, 0.01), M["oak"], "root", "stay")
    for k in range(6):  # its holes, each narrower than the last
        y, r = -0.18 + 0.072 * k, 0.022 - 0.0028 * k
        for x in (-0.192, -0.128):
            b.add(tube([(V((x - 0.002, y, top + 0.235)), r, r), (V((x + 0.002, y, top + 0.235)), r, r)], sub=1, n=9, ref=V((0, 0, 1))), M["gap"],
                  "root", "hole")
    z = top + 0.12
    b.add(tube([(V((-1.02, 0.01, z - 0.02)), 0.024, 0.024), (V((-0.6, 0.0, z)), 0.023, 0.023), (V((-0.18, 0, z)), 0.020, 0.020)], sub=2, n=8,
               ref=V((0, 0, 1))), M["black"], "root", "rod")  # going in as a rod
    b.add(tube([(V((-0.14, 0, z)), 0.0085, 0.0085), (V((0.3, 0, z + 0.012)), 0.0085, 0.0085), (V((0.70, 0.02, z + 0.02)), 0.0085, 0.0085)], sub=2, n=6,
               ref=V((0, 0, 1))), M["black"], "root", "wire")  # and out as wire
    c = V((0.72, 0, z - 0.03))  # the drum that pulls it, its axle across, four bars to turn it
    b.add(tube([(c - V((0, 0.17, 0)), 0.085, 0.085), (c + V((0, 0.17, 0)), 0.085, 0.085)], sub=1, n=14, ref=V((1, 0, 0))), M["oak"], "root", "drum")
    b.add(tube([(c - V((0, 0.40, 0)), 0.022, 0.022), (c + V((0, 0.27, 0)), 0.022, 0.022)], sub=1, n=8, ref=V((1, 0, 0))), M["iron"], "root", "axle")
    for y in (-0.22, 0.22):
        b.add(block(0.66, 0.78, y - 0.03, y + 0.03, top - 0.01, z + 0.03, 0.01), M["oak"], "root", "stay")
    for k in range(4):
        a = math.pi / 4 + k * math.pi / 2
        d = V((math.cos(a), 0, math.sin(a)))
        p = c - V((0, 0.36, 0))
        b.add(tube([(p, 0.017, 0.017), (p + d * 0.27, 0.014, 0.014)], sub=1, n=6, ref=V((0, 1, 0))), M["oak"], "root", "bar")
    for k in range(5):  # wound wire on it
        y = -0.06 + 0.022 * k
        ring = [(c + V((0.094 * math.cos(2 * math.pi * j / 14), y, 0.094 * math.sin(2 * math.pi * j / 14))), 0.009, 0.009) for j in range(14)]
        b.add(tube(ring, sub=1, n=5, ref=V((0, 1, 0)), closed=True), M["black"], "root", "wire")
    b.add(coil((0.42, -0.42, 0.0), 0.15, 5, 0.010, rnd=rnd), M["black"], "root", "coil")  # finished coils on the floor
    b.add(coil((0.02, -0.44, 0.0), 0.13, 4, 0.010, rnd=rnd), M["black"], "root", "coil")
    b.add(coil((-0.75, 0.12, top), 0.09, 3, 0.008, rnd=rnd), M["copper"], "root", "coil")
    b.add(block(0.18, 0.40, 0.06, 0.13, top, top + 0.07, 0.01), M["iron"], "root", "hammer")  # a hammer left lying
    b.add(tube([(V((0.29, 0.10, top + 0.035)), 0.014, 0.014), (V((0.33, -0.22, top + 0.02)), 0.014, 0.014)], sub=1, n=6, ref=V((0, 0, 1))),
          M["oak"], "root", "hammer")


def build_sky_stone(b, M):
    c = V((0, 0, 0.0))
    verts, faces, fuv = lumpy(ellipsoid(c, (1.0, 0.85, 0.95), n=30, rings=18), c, 0.16, 2.2, 5, flat=1.0)
    out = []
    for v in verts:
        p = V(v)
        if p.z > 0.6:
            p.z = 0.6 + (p.z - 0.6) * 0.05  # the top cut flat
        p.z = max(p.z, -0.12)
        d = math.hypot(p.x - 0.15, p.y + 0.95)  # chiselled hollow from the front
        if d < 0.75 and p.z > 0.02 and p.y < 0:
            p.y += (0.75 - d) * 0.75
        out.append(p)
    b.add((out, faces, fuv), M["husk"], "root", "husk")
    rnd = random.Random(71)
    for k in range(9):  # the chisels' marks, still bright
        x, z = -0.28 + 0.10 * (k % 5) + rnd.uniform(-0.03, 0.03), 0.16 + 0.17 * (k // 5) + rnd.uniform(-0.02, 0.05)
        y = min((q.y for q in out if abs(q.x - x) < 0.13 and abs(q.z - z) < 0.13), default=-0.4)
        p = V((x + 0.12, y + 0.015, z))
        b.add(tube([(p, 0.018, 0.012), (p + V((0.03, 0.01, 0.15)), 0.010, 0.008)], sub=1, n=5, ref=V((0, 1, 0))), M["fresh"], "root", "mark")
    for k in range(12):  # chips round it
        a, d = rnd.uniform(-math.pi, 0), rnd.uniform(1.0, 1.35)
        q = V((d * math.cos(a), d * math.sin(a) * 0.95, 0.02))
        r = rnd.uniform(0.03, 0.08)
        b.add(lumpy(ellipsoid(q, (r, r * 0.8, r * 0.6), n=6, rings=4), q, 0.3, 9.0, k), M["fresh" if k % 3 == 0 else "husk"], "root", "chip")


def build_black_wire(b, M):
    rnd = random.Random(73)
    b.add(coil((0, 0, 0), 0.125, 5, 0.0065, n=18, rnd=rnd), M["black"], "root", "coil")
    z = 0.045  # its end, never pulled through: as thick as a finger
    b.add(tube([(V((0.118, -0.03, 0.03)), 0.0065, 0.0065), (V((0.10, 0.03, z)), 0.0075, 0.0075), (V((0.04, 0.09, z + 0.01)), 0.014, 0.014),
                (V((-0.05, 0.125, z + 0.01)), 0.019, 0.019), (V((-0.15, 0.13, z)), 0.020, 0.020)], sub=3, n=9, ref=V((0, 0, 1))),
          M["black"], "root", "rod")
    for a in (0.9, 2.9, 5.0):  # tied in three places
        p = V((0.125 * math.cos(a), 0.125 * math.sin(a), 0.028))
        ring = [(p + (V((math.cos(a), math.sin(a), 0)) * math.cos(t) + V((0, 0, 1)) * math.sin(t)) * 0.033, 0.004, 0.004)
                for t in (2 * math.pi * j / 10 for j in range(10))]
        b.add(tube(ring, sub=1, n=5, ref=V((-math.sin(a), math.cos(a), 0)), closed=True), M["copper"], "root", "tie")


def build_black_cube(b, M):
    h = CUBE / 2
    b.add(block(-h, h, -h, h, 0, CUBE, 0.002), M["cube"], "root", "cube")


def flat_band(outer, inner, z):
    """A strip on the stone's top between two outlines of as many points, `z` its height."""
    verts = [V((x, y, z)) for x, y in outer] + [V((x, y, z)) for x, y in inner]
    n = len(outer)
    faces = [(k, k + 1, n + k + 1, n + k) for k in range(n - 1)]
    return verts, faces, [[(0.0, 0.0), (1.0, 0.0), (1.0, 1.0), (0.0, 1.0)] for _ in faces]


def build_cube_stone(b, M):
    """Plan saturn-signs: what the steward found in the fort's yard. A flat field stone, on it a black cube the size of a man's
    head, the same as the small one of the mine; painted on the stone in blood red, their signs: the crescent, horns up, and
    Saturn in its ring."""
    top = 0.24
    b.add(block(-0.75, 0.75, -0.5, 0.5, 0.0, top, 0.07), M["granite"], "root", "stone")
    b.add(block(-0.125, 0.125, -0.25, 0.0, top, top + 0.25, 0.004), M["cube"], "root", "cube")
    z, n = top + 0.002, 15
    span, size, cx, cy = math.radians(125), 0.2, -0.42, 0.18
    outer, inner = [], []
    for k in range(n + 1):
        a = span * (2 * k / n - 1)
        w = 0.42 * size * math.cos(a / span * math.pi / 2) ** 0.8
        outer.append((cx + size * math.sin(a), cy + size * math.cos(a)))
        inner.append((cx + (size - w) * math.sin(a), cy + (size - w) * math.cos(a)))
    b.add(flat_band(outer, inner, z), M["blood"], "root", "sign")
    c, r = (0.42, 0.18), 0.07
    disc = [(c[0] + r * math.cos(2 * math.pi * k / 16), c[1] + r * math.sin(2 * math.pi * k / 16)) for k in range(17)]
    b.add(flat_band(disc, [c] * 17, z), M["blood"], "root", "sign")
    tilt = math.radians(20)

    def ring(rx, ry):
        pts = []
        for k in range(25):
            t = 2 * math.pi * k / 24
            x, y = rx * math.cos(t), ry * math.sin(t)
            pts.append((c[0] + x * math.cos(tilt) - y * math.sin(tilt), c[1] + x * math.sin(tilt) + y * math.cos(tilt)))
        return pts
    b.add(flat_band(ring(0.19, 0.06), ring(0.15, 0.04), z + 0.001), M["blood"], "root", "sign")


def build_tally_loads(b, M):
    long, n = 0.52, 14
    b.add(block(-0.030, 0.030, -long / 2, long / 2, 0.0, 0.026, 0.006), M["stick"], "root", "stick")
    b.add(block(-0.030, 0.030, long / 2 - 0.004, long / 2 + 0.002, 0.002, 0.024, 0.001), M["cut"], "root", "split")
    for k in range(n):  # a notch a load, a red mark by each: paid
        y = -0.215 + 0.0285 * k
        b.add(block(-0.031, 0.010, y - 0.0035, y + 0.0035, 0.018, 0.0268, 0.001), M["cut"], "root", "notch")
        b.add(ellipsoid(V((0.020, y, 0.0255)), (0.0055, 0.0055, 0.0018), n=8, rings=4), M["rust"], "root", "mark")
    y = -0.215 + 0.0285 * n + 0.012  # and across the whole stick: closed
    b.add(block(-0.031, 0.031, y - 0.006, y + 0.006, 0.016, 0.0268, 0.001), M["cut"], "root", "notch")
    b.add(block(-0.031, 0.031, y + 0.012, y + 0.018, 0.018, 0.0268, 0.001), M["rust"], "root", "notch")


pg.COLL = "mine_new"
pg.MODELS = ["city_gate", "draw_bench", "sky_stone", "black_wire", "black_cube", "tally_loads", "cube_stone"]
pg.BUILDERS = {name: globals()["build_" + name] for name in pg.MODELS}
pg.TEX_SIZE = {"city_gate": 1024, "black_cube": 64, "black_wire": 256, "tally_loads": 256, "cube_stone": 512}
pg.AO = {"city_gate": 0.5, "draw_bench": 0.2, "sky_stone": 0.4, "black_wire": 0.02, "black_cube": 0.02, "tally_loads": 0.01, "cube_stone": 0.1}
pg.materials = materials


def picture(obj, objs, path, cells_w, cells_h, metres):
    """An item's inventory picture, on a clear ground, 64 px a cell: from above, the cube aslant."""
    scene = bpy.context.scene
    scene.render.engine = "BLENDER_WORKBENCH"
    scene.display.shading.light = "STUDIO"
    scene.display.shading.color_type = "TEXTURE"
    scene.render.film_transparent = True
    scene.render.resolution_x, scene.render.resolution_y = 64 * cells_w, 64 * cells_h
    scene.render.image_settings.color_mode = "RGBA"
    cam = bpy.data.objects.new("mine_cam", bpy.data.cameras.new("mine_cam"))
    scene.collection.objects.link(cam)
    cam.data.type = "ORTHO"
    cam.data.ortho_scale = metres
    cam.data.clip_start = 0.01
    d = V((0.55, -0.75, 0.75)).normalized() if obj.name == "black_cube" else V((0, 0, 1))
    cam.location = V((0, 0, CUBE / 2 if obj.name == "black_cube" else 0)) + d
    cam.rotation_euler = (-d).to_track_quat("-Z", "Y").to_euler()
    scene.camera = cam
    for o in objs.values():
        o.hide_render = o is not obj
    scene.render.filepath = path
    bpy.ops.render.render(write_still=True)
    for o in objs.values():
        o.hide_render = False
    scene.render.film_transparent = False


def main():
    args = sys.argv[sys.argv.index("--") + 1:]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    only = args[args.index("--only") + 1].split(",") if "--only" in args else None
    exporting = "--export" in args
    objs = pg.build(only, exporting)
    if "--review" in args:
        flora.review(args[args.index("--review") + 1], objs)
    if exporting:
        flora.export(objs, os.path.join(REPO, "media", "models", *pg.GROUP))
        for name, (w, h, metres) in PICTURES.items():
            if name in objs:
                picture(objs[name], objs, os.path.join(REPO, "media", "textures", "inventory", "quest", name + ".png"), w, h, metres)


if __name__ == "__main__" and "--" in sys.argv:
    main()
