"""What a town's streets are furnished with (plan town-props): market stalls, hanging signs, boats, the trade scales, a net
rack, a woodpile. Static decor, as village.py: real metres, origin on the ground at the middle, the front -Y here, +z in
the game's frame. Cheap on purpose: the models of a sheet share one 1024 texture (decor.tsv's `texture`), and the parts
they have in common (a sign's post, a stall's frame) their texels too.

    CLI:  tools/render.sh -b --python tools/blender/models/town_props.py -- [--export] [--only SHEET,...] [--review OUT_DIR]

A sheet (SHEETS) is built as one mesh, its parts 5 m apart, unwrapped and baked once; a model (MODELS) is a list of parts put
back together at the origin. A new sign: a part in build_signs and its line in MODELS; the sheet's other models get new UVs,
so export the whole sheet.

* town_signs: a post 3.5 m high with an arm to its +x side and a small roof; under the arm hangs the picture, 1.2 m
  across, its middle 0.86 m from the post and 2.6 m up, the same from both sides. Pictures, never letters. Balts and
  Slavs hang the thing itself (mug, boot, loaf, horseshoe, star, flame, cross) or the skin on a pale board (pelt), the Germanic towns a painted board (anvil,
  keys, helm, sword, book, scales). Box: the post.
* town_market: market_stall_{cloth,food,wares}: a counter 2.6 m wide under a striped awning (blue, linen, red) on four
  poles, the customers in front (-Y), 2 m free height under the front edge; market_table: a trestle table with cabbages, turnips
  and onions, no roof.
* town_boats: boat, a log boat 5.2 m long with its oars; river_boat, a broad planked Slavic river boat, 9 m, its mast
  down, the cargo under hides. Along Y, the bow -Y, the origin at the WATER's height (decor.tsv `floats`), the floors inside above it.
* town_yard: trade_scales (a beam on a post, two pans, stone weights), net_rack (a net over a rail), woodpile.
* hill_fort (plan medvegalis-fort-life): spear_rack (seven spears and two shields), horn_post (the war horn under a small
  roof), bench (a split log), amber_table (pieces, bowls and strings of amber on a dark cloth), iron_heap (bog iron, a
  basket, the smelted blooms), charcoal_pile (a heap between logs, a basket).
* town_fences (plan belozersk-town-life): board_fence, 4 m of pointed boards 1.25 m high, board_fence_short, 2 m of it; rail_fence, 4 m of
  three rough rails, for fields; horse_rail, a rail to tie horses to with a trough of hay under it (the horses in front, -Y). Few
  triangles; board_fence_long and rail_fence_long (8 m) are the same pieces in a row (ROWS), one draw call for all: a town has
  hundreds of metres of them. The posts stand 1 m inside the ends, so that pieces
  join end to end.
* town_order (plan ritterburg-quarters): market_cross, the Order's mark in stone on a shaft over two steps, 3.9 m, seen from
  front and back; hide_rack, a tanner's rail with three hides laced into frames; market_table_eggs, a trestle table with two baskets of eggs and two of mushrooms.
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
import trees  # noqa: E402
import village  # noqa: E402

importlib.reload(common)
importlib.reload(trees)
importlib.reload(village)
from common import REPO, Builder, ellipsoid, transform, tube  # noqa: E402
from trees import lumpy, revolve  # noqa: E402
from village import _face, barrel, box, disc, extrude, hanging_cloth, log, sheet, slab, stone, stroke, turn_z  # noqa: E402

COLL = "town_props_new"
GROUP = "village"
TEX = 1024
SPREAD = 5.0  # metres between a sheet's parts while it is baked: none shades another
SINK = 0.2

village.COL.update({
    "sign_cream": (0.88, 0.83, 0.68), "sign_steel": (0.52, 0.55, 0.58), "sign_black": (0.035, 0.035, 0.04), "sign_blue": (0.045, 0.13, 0.36),
    "sign_red": (0.42, 0.045, 0.03), "sign_gold": (0.85, 0.52, 0.09), "sign_green": (0.06, 0.20, 0.08), "sign_flame": (0.66, 0.10, 0.015), "sign_boot": (0.50, 0.055, 0.015),
    "sign_beer": (0.40, 0.13, 0.02), "crust": (0.52, 0.27, 0.09), "crust_pale": (0.74, 0.52, 0.26), "fox": (0.60, 0.22, 0.05),
    "cloth_red": (0.48, 0.06, 0.04), "cloth_ochre": (0.62, 0.40, 0.12), "cloth_green": (0.10, 0.22, 0.09), "wicker": (0.42, 0.29, 0.14),
    "egg": (0.82, 0.71, 0.55), "cap_brown": (0.38, 0.19, 0.08), "cap_yellow": (0.80, 0.47, 0.08), "clay_red": (0.44, 0.18, 0.09),
    "clay_dark": (0.10, 0.085, 0.075), "clay_glaze": (0.17, 0.25, 0.10), "fish": (0.36, 0.40, 0.41), "fish_smoked": (0.42, 0.25, 0.09),
    "cabbage": (0.30, 0.42, 0.17), "turnip": (0.66, 0.50, 0.52), "onion": (0.62, 0.32, 0.10), "hide": (0.25, 0.155, 0.09), "hide_pale": (0.44, 0.33, 0.22), "hide_mid": (0.33, 0.20, 0.10),
    "rope": (0.46, 0.37, 0.23), "net": (0.33, 0.27, 0.18), "bark": (0.17, 0.125, 0.09),
    "amber": (0.80, 0.33, 0.02), "amber_pale": (0.90, 0.58, 0.12), "amber_dark": (0.42, 0.11, 0.01), "ore": (0.33, 0.13, 0.045), "ore_pale": (0.50, 0.25, 0.09),
    "ore_dark": (0.13, 0.065, 0.04), "bloom": (0.16, 0.14, 0.135), "charcoal": (0.022, 0.021, 0.022), "charcoal_pale": (0.065, 0.062, 0.062), "horn": (0.52, 0.42, 0.27),
    "horn_dark": (0.14, 0.095, 0.06),
})
OWN = ["sign_cream", "sign_steel", "sign_black", "sign_blue", "sign_red", "sign_gold", "sign_green", "sign_flame", "sign_boot", "sign_beer", "crust", "crust_pale", "fox",
       "cloth_red", "cloth_ochre", "cloth_green", "wicker", "egg", "cap_brown", "cap_yellow", "clay_red", "clay_dark", "clay_glaze", "fish", "fish_smoked",
       "cabbage", "turnip", "onion", "hide", "hide_pale", "rope", "net", "bark",
       "amber", "amber_pale", "amber_dark", "ore", "ore_pale", "ore_dark", "bloom", "charcoal", "charcoal_pale", "horn", "horn_dark", "hide_mid"]


def materials():
    M = village.materials()
    M.update({name: village.flat_material(name, name, 0.2) for name in OWN})
    return M


class Sheet:
    """A sheet's parts in one Builder: part(name) starts the next one, `SPREAD` metres further on."""

    def __init__(self):
        self.b, self.owner, self.names = Builder(), [], []

    def part(self, name):
        self.close()
        self.names.append(name)

    def close(self):
        new = len(self.b.verts) - len(self.owner)
        if self.names and new:
            off = V((SPREAD * (len(self.names) - 1), 0, 0))
            self.b.verts[-new:] = [V(p) + off for p in self.b.verts[-new:]]
            self.owner += [self.names[-1]] * new


# ---------------------------------------------------------------- the signs

SX, SZ = 0.86, 2.62  # the picture's middle
BIG = 1.3  # the pictures below are drawn 0.9 across: hung this much bigger, to be read over the square


def build_signs(s, M):
    b = s.b
    s.part("post")
    b.add(tube([((0, 0, -SINK), 0.085, 0.085), ((0, 0, 1.6), 0.075, 0.075), ((0, 0, 3.52), 0.07, 0.07)], sub=1, n=8, ref=V((1, 0, 0))), M["wood_z"], "root", "post")
    b.add(log((-0.14, 0, 3.33), (1.56, 0, 3.33), 0.05, n=7), M["wood_x"], "root", "arm")
    b.add(log((0.03, 0, 2.98), (0.27, 0, 3.3), 0.034, n=6), M["wood_z"], "root", "brace")
    for side in (-1, 1):  # two boards over the arm, against the rain
        b.add(slab((0.71, side * 0.115, 3.485), (0.94, 0, 0), (0, 0.14, -side * 0.085), (0, side * 0.007, 0.012)), M["planks_y"], "root", "roof")
    for x in (SX - 0.3, SX + 0.3):
        b.add(log((x, 0, 3.3), (x, 0, 3.05), 0.012, n=5), M["iron"], "root", "hook")
    for a, r in ((20, 0.13), (150, 0.15), (265, 0.12)):
        stone(b, M, (0.15 * math.cos(math.radians(a)), 0.15 * math.sin(math.radians(a)), 0.02), (r, r * 0.8, 0.1), a)

    ex, ez, o = V((1, 0, 0)), V((0, 0, 1)), V((SX, 0, SZ))

    def put(points, col, thick=0.07):
        b.add(extrude([(u * BIG, v * BIG) for u, v in points], o, ex, ez, thick), M[col], "root", "sign")

    def board(col, w=0.46, h=0.42):
        """A painted board with its corners cut, in a dark frame."""
        shape = lambda w, h, c: [(-w + c, -h), (w - c, -h), (w, -h + c), (w, h - c), (w - c, h), (-w + c, h), (-w, h - c), (-w, -h + c)]  # noqa: E731
        put(shape(w, h, 0.1), "sign_black", 0.045)
        put(shape(w - 0.045, h - 0.045, 0.085), col, 0.06)

    s.part("mug")
    put([(-0.30, -0.40), (0.18, -0.40), (0.21, 0.20), (-0.33, 0.20)], "sign_beer", 0.14)
    for z in (-0.33, 0.08):
        put([(-0.345, z - 0.03), (0.225, z - 0.03), (0.225, z + 0.03), (-0.345, z + 0.03)], "sign_black", 0.16)
    put(stroke([(0.17, 0.10), (0.36, 0.10), (0.42, 0.0), (0.42, -0.16), (0.35, -0.27), (0.16, -0.27)], 0.085), "sign_beer", 0.08)
    put([(-0.37, 0.17), (0.25, 0.17), (0.28, 0.26), (0.2, 0.35), (0.07, 0.34), (-0.03, 0.41), (-0.17, 0.36), (-0.27, 0.39), (-0.38, 0.31), (-0.42, 0.22)], "sign_cream", 0.18)

    s.part("boot")
    put([(-0.30, 0.40), (0.06, 0.40), (0.05, 0.02), (0.13, -0.10), (0.34, -0.17), (0.43, -0.25), (0.43, -0.34), (-0.29, -0.34), (-0.31, -0.2), (-0.26, 0.0)], "sign_boot", 0.12)
    put([(-0.33, 0.29), (0.09, 0.29), (0.09, 0.42), (-0.33, 0.42)], "sign_cream", 0.15)
    put([(-0.31, -0.42), (-0.12, -0.42), (-0.10, -0.38), (0.44, -0.38), (0.45, -0.32), (-0.31, -0.32)], "sign_black", 0.15)

    s.part("loaf")  # a round loaf, a cross cut in its crust
    put([(-0.45, -0.24), (-0.36, -0.31), (0.36, -0.31), (0.45, -0.24), (0.44, -0.02), (0.36, 0.14), (0.2, 0.25), (0.0, 0.28), (-0.2, 0.25), (-0.36, 0.14), (-0.44, -0.02)], "crust", 0.15)
    for x in (-0.24, 0.0, 0.24):
        put(stroke([(x - 0.07, -0.13), (x, 0.03), (x + 0.03, 0.17)], 0.075), "crust_pale", 0.18)

    s.part("horseshoe")
    arc = [(0.31 * math.cos(math.radians(a)), 0.04 + 0.36 * math.sin(math.radians(a))) for a in range(-54, 235, 24)]
    put(stroke(arc, 0.15), "sign_steel", 0.07)
    for k in (1, 3, 5, 7, 9, 11):
        put(disc(0.028, 6, *arc[k]), "sign_black", 0.085)

    s.part("pelt")  # a fox's skin, stretched on a pale board: on bare logs its red is lost
    board("sign_cream")
    small = lambda points: [(u * 0.88, v * 0.8 + 0.02) for u, v in points]  # noqa: E731
    put(small([(0.0, 0.42), (0.10, 0.38), (0.13, 0.27), (0.36, 0.33), (0.42, 0.25), (0.23, 0.12), (0.20, -0.06), (0.36, -0.24), (0.30, -0.33), (0.10, -0.20), (0.06, -0.24),
         (0.09, -0.36), (0.0, -0.47), (-0.09, -0.36), (-0.06, -0.24), (-0.10, -0.20), (-0.30, -0.33), (-0.36, -0.24), (-0.20, -0.06), (-0.23, 0.12), (-0.42, 0.25), (-0.36, 0.33), (-0.13, 0.27), (-0.10, 0.38)]), "fox", 0.085)
    put(small([(0.0, 0.2), (0.08, 0.1), (0.07, -0.1), (0.0, -0.17), (-0.07, -0.1), (-0.08, 0.1)]), "sign_cream", 0.1)
    put(small([(0.075, -0.385), (0.0, -0.475), (-0.075, -0.385), (0.0, -0.34)]), "sign_black", 0.1)
    for side in (-1, 1):
        put(small(disc(0.024, 6, side * 0.04, 0.36)), "sign_black", 0.1)

    s.part("star")
    put([((0.45 if k % 4 == 0 else 0.34 if k % 2 == 0 else 0.15) * math.sin(k * math.pi / 8), (0.45 if k % 4 == 0 else 0.34 if k % 2 == 0 else 0.15) * math.cos(k * math.pi / 8)) for k in range(16)], "sign_gold", 0.07)
    put(disc(0.125, 12), "sign_blue", 0.1)
    put(disc(0.05, 8), "sign_cream", 0.12)

    s.part("flame")
    put([(-0.02, -0.40), (0.20, -0.33), (0.31, -0.15), (0.28, 0.04), (0.18, 0.18), (0.17, 0.02), (0.08, 0.16), (0.06, 0.44), (-0.10, 0.24), (-0.14, 0.06), (-0.22, 0.17), (-0.31, -0.06), (-0.28, -0.26), (-0.18, -0.37)], "sign_flame", 0.07)
    put([(0.0, -0.34), (0.12, -0.28), (0.16, -0.14), (0.08, -0.04), (0.0, 0.14), (-0.07, -0.05), (-0.16, -0.12), (-0.12, -0.28)], "sign_gold", 0.09)
    put([(-0.36, -0.48), (0.36, -0.48), (0.30, -0.38), (-0.30, -0.38)], "sign_black", 0.12)

    s.part("cross")
    put([(-0.07, -0.46), (0.07, -0.46), (0.07, 0.07), (0.29, 0.07), (0.29, 0.21), (0.07, 0.21), (0.07, 0.44), (-0.07, 0.44), (-0.07, 0.21), (-0.29, 0.21), (-0.29, 0.07), (-0.07, 0.07)], "sign_cream", 0.08)

    s.part("anvil")
    board("sign_cream")
    put([(-0.36, 0.17), (-0.20, 0.10), (-0.10, 0.02), (-0.07, -0.10), (-0.20, -0.20), (-0.20, -0.26), (0.22, -0.26), (0.22, -0.20), (0.09, -0.10), (0.12, 0.03), (0.30, 0.06), (0.30, 0.20), (-0.20, 0.20)], "sign_black", 0.085)

    s.part("keys")
    board("sign_blue")
    for m in (-1, 1):
        d, n = V((m * 0.72, 0.69, 0)).normalized(), V((-0.69, m * 0.72, 0)).normalized()
        at = lambda t, w: (d.x * t + n.x * w, d.y * t + n.y * w - 0.02)  # noqa: E731
        put([at(-0.36, -0.032), at(0.17, -0.032), at(0.17, 0.032), at(-0.36, 0.032)], "sign_gold", 0.085 + 0.01 * m)
        ring = disc(0.105, 10, *at(0.24, 0))
        put(ring, "sign_gold", 0.09 + 0.01 * m)
        put(disc(0.048, 8, *at(0.24, 0)), "sign_blue", 0.105 + 0.01 * m)
        for t in (-0.34, -0.23):
            put([at(t, -m * 0.02), at(t + 0.065, -m * 0.02), at(t + 0.065, -m * 0.14), at(t, -m * 0.14)], "sign_gold", 0.085 + 0.01 * m)

    s.part("helm")
    board("sign_red")
    put([(-0.24, -0.28), (-0.09, -0.28), (-0.055, -0.02), (0.055, -0.02), (0.09, -0.28), (0.24, -0.28), (0.26, 0.02), (0.20, 0.19), (0.08, 0.29), (0.0, 0.34), (-0.08, 0.29), (-0.20, 0.19), (-0.26, 0.02)], "sign_steel", 0.085)
    put([(-0.28, -0.02), (0.28, -0.02), (0.28, 0.05), (0.035, 0.05), (0.035, 0.3), (-0.035, 0.3), (-0.035, 0.05), (-0.28, 0.05)], "sign_gold", 0.1)
    put([(-0.035, -0.17), (0.035, -0.17), (0.035, 0.0), (-0.035, 0.0)], "sign_gold", 0.1)

    s.part("sword")
    board("sign_red")
    put([(-0.045, 0.10), (-0.045, -0.24), (0.0, -0.34), (0.045, -0.24), (0.045, 0.10)], "sign_steel", 0.085)
    put([(-0.19, 0.08), (0.19, 0.08), (0.19, 0.145), (-0.19, 0.145)], "sign_gold", 0.1)
    put([(-0.028, 0.14), (0.028, 0.14), (0.028, 0.27), (-0.028, 0.27)], "sign_black", 0.085)
    put(disc(0.05, 8, 0, 0.29), "sign_gold", 0.1)

    s.part("book")
    board("sign_green")
    for m in (-1, 1):
        put([(0.0, -0.22), (m * 0.16, -0.17), (m * 0.33, -0.21), (m * 0.33, 0.17), (m * 0.16, 0.21), (0.0, 0.16)], "sign_cream", 0.085)
        for z in (0.1, 0.02, -0.06, -0.14):
            put(stroke([(m * 0.06, z - 0.01), (m * 0.16, z + 0.02), (m * 0.28, z - 0.005)], 0.022), "sign_black", 0.095)
    put([(-0.018, -0.25), (0.018, -0.25), (0.018, 0.18), (-0.018, 0.18)], "sign_red", 0.1)

    s.part("scales")
    board("sign_blue")
    put([(-0.022, -0.27), (0.022, -0.27), (0.022, 0.27), (-0.022, 0.27)], "sign_gold", 0.085)
    put([(-0.13, -0.31), (0.13, -0.31), (0.06, -0.24), (-0.06, -0.24)], "sign_gold", 0.095)
    put(stroke([(-0.29, 0.17), (0.0, 0.215), (0.29, 0.17)], 0.05), "sign_gold", 0.095)
    for m in (-1, 1):
        put(stroke([(m * 0.27, 0.17), (m * 0.27 - 0.1, -0.08)], 0.02), "sign_gold", 0.08)
        put(stroke([(m * 0.27, 0.17), (m * 0.27 + 0.1, -0.08)], 0.02), "sign_gold", 0.08)
        put([(m * 0.27 - 0.125, -0.07), (m * 0.27 - 0.07, -0.15), (m * 0.27 + 0.07, -0.15), (m * 0.27 + 0.125, -0.07)], "sign_gold", 0.1)
    s.close()


# ---------------------------------------------------------------- the market

CT = 0.93  # a counter's top


def awning(b, M, a, c):
    """A striped cloth over the stall, its front edge lower, tongues hanging from it."""
    strips, x0, w = 8, -1.6, 0.4
    for k in range(strips):
        mat = M[a if k % 2 == 0 else c]

        def at(u, v, k=k):
            x = x0 + (k + u) * w
            sag = 0.09 * math.sin(math.pi * min(1, max(0, v))) * (0.6 + 0.4 * math.sin(math.pi * (x - x0) / 3.2)) + 0.05 * math.sin(math.pi * (x - x0) / 3.2)
            return V((x, -1.0 + 2.15 * v, 2.24 + 0.46 * v - sag))

        b.add(sheet(at, 1, 4, 0.02), mat, "root", "awning")
        foot = at(0.5, 0).z
        b.add(extrude([(-w / 2, 0.01), (-w / 2, -0.13), (-w / 5, -0.2), (w / 5, -0.2), (w / 2, -0.13), (w / 2, 0.01)], (x0 + (k + 0.5) * w, -1.0, foot), (1, 0, 0), (0, 0, 1), 0.012),
              mat, "root", "awning")


def basket(b, M, x, y, z, r, h, n=9):
    b.add(transform(revolve([(0.0, h * 0.7), (r * 0.9, h * 0.7), (r * 0.94, h), (r * 1.04, h), (r * 0.8, 0.0), (0.0, 0.0)], n), lambda p: p + V((x, y, z))), M["wicker"], "root", "basket")
    return z + h * 0.7


def heap(rnd, x, y, r, n):
    """n places in a basket r wide: a ring, then the middle, a little higher."""
    out = []
    for k in range(n):
        ring = k < n * 0.7
        a = 2 * math.pi * k / max(1, round(n * 0.7)) if ring else rnd.uniform(0, 6.28)
        d = r * (0.62 if ring else 0.22)
        out.append((x + d * math.cos(a), y + d * math.sin(a), 0.0 if ring else 0.05))
    return out


def tabletop(b, M, wide, y, deep, top, rnd):
    """Four boards along X, their upper face at `top`."""
    for k in range(4):
        b.add(box((rnd.uniform(-0.02, 0.02), y + deep * (k - 1.5) / 4, top - 0.025 - 0.004 * (k % 2)), (wide * rnd.uniform(0.98, 1.0), deep / 4 - 0.008, 0.05)), M["wood_x"], "root", "counter")


def build_market(s, M):
    b, rnd = s.b, random.Random(41)
    s.part("frame")
    for x in (-1.42, 1.42):
        b.add(log((x, -0.8, -SINK), (x, -0.8, 2.2), 0.045, n=6), M["wood_z"], "root", "pole")
        b.add(log((x, 1.0, -SINK), (x, 1.0, 2.6), 0.045, n=6), M["wood_z"], "root", "pole")
    b.add(log((-1.6, -0.86, 2.1), (1.6, -0.86, 2.1), 0.035, n=6), M["wood_x"], "root", "rail")
    b.add(log((-1.6, 0.94, 2.5), (1.6, 0.94, 2.5), 0.035, n=6), M["wood_x"], "root", "rail")
    tabletop(b, M, 2.72, -0.3, 0.8, CT, rnd)
    b.add(slab((0, -0.62, CT / 2), (1.28, 0, 0), (0, 0, CT / 2 - 0.05), (0, -0.018, 0)), M["planks_x"], "root", "counter")
    for x in (-1.27, 1.27):
        b.add(box((x, -0.3, CT / 2 - 0.03), (0.06, 0.62, CT - 0.02)), M["planks_y"], "root", "counter")
    b.add(box((0.85, 0.72, 0.21), (0.62, 0.42, 0.42)), M["planks_z"], "root", "crate")
    b.add(transform(lumpy(ellipsoid((0, 0, 0.27), (0.26, 0.24, 0.32), n=8, rings=5), (0, 0, 0.27), 0.12, 3.0, 4), lambda p: p + V((-0.85, 0.72, 0))), M["hide_pale"], "root", "sack")

    s.part("cloth")
    awning(b, M, "cloth_blue", "linen")
    r = 0.075
    for x, cols in ((-0.95, ("cloth_red", "cloth_blue", "cloth_red")), (-0.42, ("linen", "cloth_ochre", "linen")), (0.95, ("cloth_green", "cloth_blue", "cloth_ochre"))):
        for (dx, dz), col in zip(((-r, r), (r, r), (0, r * 2.72)), cols):
            b.add(tube([((x + dx, -0.62, CT + dz), r, r), ((x + dx, 0.02, CT + dz), r, r)], sub=1, n=8, ref=V((0, 0, 1))), M[col], "root", "roll")
    z = CT
    for col, w in (("cloth_red", 0.38), ("linen", 0.36), ("cloth_blue", 0.37), ("cloth_ochre", 0.34)):
        b.add(turn_z(box((0, 0, z + 0.03), (w, 0.3, 0.058)), rnd.uniform(-6, 6), (0.3, -0.3, 0)), M[col], "root", "fold")
        z += 0.06
    for x, col, band in ((-0.75, "cloth_red", None), (0.25, "cloth_ochre", None)):
        hanging_cloth(b, M[col], x, 0.94, 2.52, 0.75, 1.1, 0.5, 3 + x)

    s.part("food")
    awning(b, M, "linen", "sign_cream")
    for i, (x, y) in enumerate(((-1.05, -0.5), (-0.74, -0.5), (-1.08, -0.18), (-0.76, -0.17), (-0.92, -0.34))):
        c = (x, y, CT + 0.06 + (0.11 if i == 4 else 0))
        b.add(lumpy(ellipsoid(c, (0.155, 0.155, 0.095), n=9, rings=5), c, 0.06, 5.0, i), M["crust"], "root", "loaf")
    for i in range(4):
        y = -0.58 + 0.15 * i
        b.add(tube([((-0.42, y, CT + 0.05), 0.03, 0.03), ((-0.33, y, CT + 0.06), 0.06, 0.05), ((-0.07, y, CT + 0.06), 0.06, 0.05), ((0.02, y, CT + 0.05), 0.03, 0.03)], sub=1, n=7, ref=V((0, 0, 1))),
              M["crust_pale"], "root", "loaf")
    top = basket(b, M, 0.42, -0.32, CT, 0.23, 0.17)
    for x, y, dz in heap(rnd, 0.42, -0.32, 0.23, 12):
        b.add(ellipsoid((x, y, top + 0.02 + dz), (0.036, 0.036, 0.046), n=6, rings=4, axis=V((rnd.uniform(-1, 1), rnd.uniform(-1, 1), 0.6))), M["egg"], "root", "egg")
    top = basket(b, M, 0.96, -0.32, CT, 0.25, 0.15)
    for k, (x, y, dz) in enumerate(heap(rnd, 0.96, -0.32, 0.25, 11)):
        col = "cap_yellow" if k % 3 == 0 else "cap_brown"
        b.add(transform(revolve([(0.0, 0.055), (0.05, 0.04), (0.07, 0.0), (0.022, -0.005), (0.018, -0.06), (0.0, -0.06)], 7), lambda p, x=x, y=y, dz=dz: p + V((x, y, top + 0.05 + dz))), M[col], "root", "mushroom")
    for k in range(5):  # onions in a plait from the back rail
        for x in (-0.9, 0.7):
            b.add(ellipsoid((x + 0.05 * (-1) ** k, 0.9, 2.36 - 0.1 * k), (0.055, 0.055, 0.06), n=6, rings=4), M["onion"], "root", "onion")

    s.part("wares")
    awning(b, M, "cloth_red", "linen")
    jug = [(0.0, 0.25), (0.052, 0.25), (0.06, 0.31), (0.075, 0.31), (0.068, 0.24), (0.125, 0.15), (0.11, 0.05), (0.075, 0.0), (0.0, 0.0)]
    bowl = [(0.0, 0.03), (0.1, 0.045), (0.145, 0.105), (0.16, 0.105), (0.115, 0.02), (0.06, 0.0), (0.0, 0.0)]
    for prof, x, y, z, k, col in ((jug, -1.1, -0.45, 0, 1.0, "clay_red"), (jug, -0.82, -0.12, 0, 1.15, "clay_dark"), (jug, -1.12, -0.1, 0, 0.85, "clay_glaze"), (bowl, -0.72, -0.5, 0, 1.0, "clay_red"),
                                  (bowl, -0.72, -0.5, 0.05, 0.95, "clay_red"), (bowl, -0.72, -0.5, 0.1, 0.9, "clay_red"), (jug, -0.42, -0.2, 0, 1.0, "clay_red"), (bowl, -0.38, -0.52, 0, 1.0, "clay_glaze")):
        b.add(transform(revolve(prof, 9), lambda p, x=x, y=y, z=z, k=k: V((p.x * k + x, p.y * k + y, p.z * k + CT + z))), M[col], "root", "pot")
    b.add(slab((0.65, -0.32, CT + 0.05), (0.52, 0, 0), (0, 0.29, 0.05), (0, -0.003, 0.02)), M["honey_x"], "root", "tray")

    def fish(at, d, up, k, col):
        """A flat fish from `at` along d (its head first), `up` its back's side."""
        at, d, up = V(at), V(d).normalized(), V(up).normalized()
        n = d.cross(up)
        b.add(tube([(at, 0.012 * k, 0.02 * k), (at + d * 0.09 * k, 0.026 * k, 0.05 * k), (at + d * 0.2 * k, 0.022 * k, 0.045 * k), (at + d * 0.31 * k, 0.006 * k, 0.014 * k)], sub=1, n=6, ref=up), M[col], "root", "fish")
        b.add(extrude([(0.3 * k, -0.01 * k), (0.39 * k, -0.055 * k), (0.365 * k, 0.0), (0.39 * k, 0.055 * k), (0.3 * k, 0.01 * k)], at + n * 0.001, d, up, 0.008), M[col], "root", "fish")

    for i in range(6):
        fish((0.25 + 0.16 * i, -0.52 + 0.02 * (i % 2), CT + 0.065), (0.12, 1, 0.17), (1, 0, 0), 1.05, "fish")
    for i in range(7):
        fish((-0.55 + 0.19 * i, 0.9, 2.16), (0, 0, 1), (1, 0, 0), 0.95, "fish_smoked")

    s.part("table")
    tabletop(b, M, 2.1, 0, 0.8, 0.805, rnd)
    for x in (-0.8, 0.8):
        for m in (-1, 1):
            b.add(log((x, m * 0.36, -0.05), (x, -m * 0.12, 0.76), 0.032, n=6), M["wood_z"], "root", "leg")
    b.add(log((-0.8, 0, 0.42), (0.8, 0, 0.42), 0.028, n=5), M["wood_x"], "root", "leg")
    for i, (x, y, z) in enumerate(((-0.85, -0.2, 0), (-0.58, -0.22, 0), (-0.72, 0.05, 0), (-0.45, 0.06, 0), (-0.65, -0.1, 0.16))):
        c = (x, y, 0.92 + z)
        b.add(lumpy(ellipsoid(c, (0.13, 0.13, 0.115), n=8, rings=5), c, 0.14, 6.0, 20 + i), M["cabbage"], "root", "cabbage")
    for i, (x, y, z) in enumerate(((-0.12, -0.22, 0), (0.04, -0.24, 0), (0.2, -0.22, 0), (-0.04, -0.07, 0), (0.13, -0.08, 0), (0.05, -0.16, 0.1))):
        c = V((x, y, 0.87 + z))
        b.add(ellipsoid(c, (0.075, 0.075, 0.062), n=7, rings=4), M["turnip"], "root", "turnip")
        b.add(common.cone(c + V((0, 0, 0.05)), (0.3 * (-1) ** i, 0.4, 1), 0.12, 0.022, n=4), M["leaf"], "root", "leaf")
    top = basket(b, M, 0.7, -0.05, 0.805, 0.26, 0.18)
    for x, y, dz in heap(rnd, 0.7, -0.05, 0.26, 11):
        b.add(ellipsoid((x, y, top + 0.03 + dz), (0.055, 0.055, 0.06), n=6, rings=4), M["onion"], "root", "onion")
    s.close()


# ---------------------------------------------------------------- the boats


def hull(b, M, L, W, draft, side, rise, floor, wall, out_mat, in_mat, strakes=0, stations=16, blunt=2.6):
    """A hull L long along Y and W wide, its keel `draft` under the water (z = 0), its sides `side` above it amidships and
    `rise` more at the ends; inside `wall` thinner, its floor at `floor`. strakes: so many overlapping planks a side.
    Returns (half width, gunwale height) at y."""
    def at(y):
        e = min(1.0, abs(2 * y / L))
        return max(0.05, W / 2 * (1 - e ** blunt) ** 0.62), side + rise * e ** 2.6, -draft + (draft + side * 0.75) * e ** 7

    rows = strakes if strakes else 5
    ring = []  # (angle from the gunwale to the keel, how far out of the round), one side
    for k in range(rows):
        a0, a1 = math.pi / 2 * k / rows, math.pi / 2 * (k + 1) / rows
        ring += [(a0, 0.0), (a1, 0.022)] if strakes else [(a0, 0.0)]
    ring.append((math.pi / 2, 0.0))
    ring += [(math.pi - a, o) for a, o in ring[-2::-1]]

    def outline(y, inset):
        w, top, keel = at(y)
        pts = []
        for a, o in ring if not inset else [(math.pi * k / 8, 0.0) for k in range(9)]:
            c, sn = math.cos(a), math.sin(a)
            x = (max(0.02, w - inset) + o * abs(c)) * math.copysign(abs(c) ** 0.7, c)
            z = top - (top - keel) * sn ** 0.9 - o * sn * 0.4
            pts.append(V((x, y, max(z, floor) if inset else z)))
        return pts

    ys = [L / 2 * math.sin(math.pi / 2 * (-1 + 2 * k / stations)) for k in range(stations + 1)]
    for inset, mat, sign in ((0.0, out_mat, 1), (wall, in_mat, -1)):
        verts, faces, fuv = [], [], []
        lines = [outline(y * (1 - 2 * inset / L), inset) for y in ys]
        n = len(lines[0])
        for line in lines:
            verts += line
        for i in range(stations):
            for j in range(n - 1):
                f = [i * n + j, i * n + j + 1, (i + 1) * n + j + 1, (i + 1) * n + j]
                mid = sum((verts[k] for k in f), V()) / 4
                want = V((mid.x, 0.15 * mid.y / L, mid.z - at(mid.y)[1] - 0.02)) * sign
                _face(faces, fuv, verts, f, [(ys[i], j), (ys[i], j + 1), (ys[i + 1], j + 1), (ys[i + 1], j)], want)
        for i in (0, stations):
            _face(faces, fuv, verts, [i * n + j for j in range(n)], [(0, 0)] * n, V((0, (-1 if i == 0 else 1) * sign, 0)))
        b.add((verts, faces, fuv), M[mat], "root", "hull" if sign > 0 else "inside")
    for m in (-1, 1):  # the gunwale over both edges
        keys = [((m * (at(y)[0] - wall / 2), y, at(y)[1]), wall * 0.62 + 0.012, 0.028) for y in ys[::2]]
        b.add(tube(keys, sub=1, n=5, ref=V((0, 0, 1))), M[in_mat], "root", "gunwale")
    return lambda y: at(y)[:2]


def oar(b, M, p, q, blade=0.55):
    p, q = V(p), V(q)
    d = (q - p).normalized()
    b.add(log(p, q, 0.022, n=5), M["honey_y"], "root", "oar")
    b.add(slab(q + d * blade / 2, d * blade / 2, d.cross(V((0, 0, 1))).normalized() * 0.07, (0, 0, 0.012)), M["honey_y"], "root", "oar")


def build_boats(s, M):
    b = s.b
    s.part("boat")
    rim = hull(b, M, 5.2, 0.92, 0.17, 0.27, 0.16, 0.035, 0.055, "smoked_y", "wood_y", blunt=3.4)
    for y in (-1.25, 0.2, 1.5):
        w, z = rim(y)
        b.add(box((0, y, z - 0.07), (2 * w - 0.08, 0.24, 0.035)), M["wood_x"], "root", "thwart")
    oar(b, M, (-0.16, 1.9, 0.27), (-0.1, -1.0, 0.31))
    oar(b, M, (0.12, 1.75, 0.27), (0.2, -1.15, 0.31))
    for k in range(3):  # the painter coiled in the bow
        b.add(tube([((0.12 * math.cos(t) * (1 - 0.1 * k), -1.95 + 0.12 * math.sin(t), 0.06 + 0.03 * k), 0.016, 0.016) for t in (2 * math.pi * i / 8 for i in range(8))], sub=1, n=4, ref=V((0, 0, 1)), closed=True,
                   caps=(False, False)), M["rope"], "root", "rope")

    s.part("river_boat")
    rim = hull(b, M, 8.8, 2.3, 0.38, 0.62, 0.55, 0.09, 0.07, "tarred_y", "wood_y", strakes=5, stations=16, blunt=2.8)
    for m in (-1, 1):  # the stems, up and a little back
        top = rim(m * 4.4)[1]
        b.add(tube([((0, m * 4.05, -0.18), 0.055, 0.07), ((0, m * 4.38, 0.45), 0.06, 0.08), ((0, m * 4.5, top + 0.1), 0.055, 0.075), ((0, m * 4.42, top + 0.42), 0.05, 0.06), ((0, m * 4.27, top + 0.5), 0.03, 0.04)],
                   sub=1, n=6, ref=V((1, 0, 0))), M["tarred_z"], "root", "stem")
    for y in (-3.0, -2.2, 2.0, 2.9):
        w, z = rim(y)
        b.add(box((0, y, z - 0.16), (2 * w - 0.1, 0.27, 0.045)), M["wood_x"], "root", "thwart")
    # The cargo amidships under hides, roped down; two barrels before it.
    c = (0, -0.05, 0.42)
    b.add(lumpy(ellipsoid(c, (0.88, 1.62, 0.62), n=14, rings=8), c, 0.16, 1.7, 7, flat=0.9), M["hide"], "root", "hides")
    c = (0.12, 0.75, 0.55)
    b.add(lumpy(ellipsoid(c, (0.72, 0.8, 0.56), n=12, rings=7), c, 0.13, 2.1, 9, flat=0.9), M["hide_pale"], "root", "hides")
    for y in (-0.95, -0.25):
        k = math.sqrt(max(0.0, 1 - ((y + 0.05) / 1.62) ** 2))
        b.add(tube([((-1.0, y, 0.6), 0.014, 0.014), ((-0.72 * k, y, 0.47 + 0.42 * k), 0.014, 0.014), ((0, y + 0.03, 0.47 + 0.66 * k), 0.014, 0.014), ((0.72 * k, y, 0.47 + 0.42 * k), 0.014, 0.014), ((1.0, y, 0.6), 0.014, 0.014)],
                   sub=2, n=4, ref=V((0, 1, 0))), M["rope"], "root", "rope")
    for x in (-0.36, 0.36):
        barrel(b, M, lambda g, x=x: transform(g, lambda p: V((p.x * 0.85 + x, p.y * 0.85 - 2.62 + 0.96, p.z * 0.85 + 0.09))))
    # The mast down, on two crutches, its sail rolled round the yard beside it.
    for y in (-2.65, 2.45):
        w, z = rim(y)
        b.add(box((-0.55, y, z + 0.1), (0.09, 0.07, 0.62)), M["wood_z"], "root", "crutch")
        b.add(box((-0.55, y, z + 0.42), (0.34, 0.08, 0.06)), M["wood_x"], "root", "crutch")
    z0, z1 = rim(-2.65)[1] + 0.52, rim(2.45)[1] + 0.52
    b.add(tube([((-0.62, -3.5, z0 + 0.02), 0.04, 0.04), ((-0.62, 0, (z0 + z1) / 2), 0.065, 0.065), ((-0.62, 3.2, z1), 0.075, 0.075)], sub=1, n=7, ref=V((0, 0, 1))), M["honey_y"], "root", "mast")
    b.add(tube([((-0.45, -2.75, z0 + 0.03), 0.03, 0.03), ((-0.45, -2.3, z0 + 0.03), 0.09, 0.08), ((-0.45, 1.8, z1 + 0.03), 0.1, 0.09), ((-0.45, 2.5, z1 + 0.02), 0.03, 0.03)], sub=2, n=7, ref=V((0, 0, 1))), M["linen"], "root", "sail")
    for x, y in ((0.75, 2.7), (0.88, 2.5)):
        oar(b, M, (x, y, rim(2.4)[1] + 0.01), (x - 0.1, y - 4.7, rim(-2.3)[1] + 0.03), 0.7)
    # The steering oar over the quarter.
    b.add(log((0.62, 3.3, 1.45), (1.02, 4.25, -0.25), 0.035, n=6), M["wood_z"], "root", "oar")
    s.close()


# ---------------------------------------------------------------- the yard


def build_yard(s, M):
    b, rnd = s.b, random.Random(23)
    s.part("trade_scales")
    for d in ((1, 0), (0, 1)):
        b.add(slab((0, 0, 0.07), (0.62 * d[0] + 0.08 * d[1], 0, 0), (0, 0.62 * d[1] + 0.08 * d[0], 0), (0, 0, 0.09)), M["wood_x" if d[0] else "wood_y"], "root", "sill")
    b.add(box((0, 0, 1.38), (0.17, 0.17, 2.7)), M["honey_z"], "root", "post")
    for a in (0, 90, 180, 270):
        c, sn = math.cos(math.radians(a)), math.sin(math.radians(a))
        b.add(log((0.5 * c, 0.5 * sn, 0.12), (0.07 * c, 0.07 * sn, 0.72), 0.04, n=6), M["wood_z"], "root", "brace")
    b.add(slab((0, 0, 2.78), (0.17, 0, 0), (0, 0.17, 0), (0, 0, 0.03)), M["carved"], "root", "cap")
    b.add(tube([((0, -0.14, 2.42), 0.03, 0.03), ((0, -0.36, 2.42), 0.03, 0.03)], sub=1, n=6, ref=V((0, 0, 1))), M["iron"], "root", "pin")
    # The beam before the post, a little down on the side of the weights.
    tilt, y = 0.05, -0.25
    b.add(tube([((-1.15, y, 2.4 - tilt * 1.15), 0.035, 0.03), ((0, y, 2.42), 0.07, 0.04), ((1.15, y, 2.4 + tilt * 1.15), 0.035, 0.03)], sub=1, n=6, ref=V((0, 1, 0))), M["honey_x"], "root", "beam")
    b.add(box((0, y, 2.42), (0.09, 0.1, 0.2)), M["iron"], "root", "strap")
    for m in (-1, 1):
        x, zt = m * 1.08, 2.4 + m * tilt * 1.08
        zp = zt - 1.78
        b.add(transform(revolve([(0.0, 0.025), (0.42, 0.025), (0.42, 0.075), (0.45, 0.075), (0.45, -0.02), (0.0, -0.02)], 14), lambda p, x=x, zp=zp: p + V((x, y, zp))), M["wood_x"], "root", "pan")
        for a in (90, 210, 330):
            b.add(log((x + 0.43 * math.cos(math.radians(a)), y + 0.43 * math.sin(math.radians(a)), zp + 0.05), (x, y, zt - 0.03), 0.011, n=4), M["rope"], "root", "rope")
        if m < 0:
            for i, (dx, dy, r) in enumerate(((-0.13, 0.05, 0.16), (0.17, 0.1, 0.12), (0.08, -0.18, 0.1))):
                stone(b, M, (x + dx, y + dy, zp + 0.02 + r * 0.75), (r, r, r * 0.8), 60 + i, amp=0.05)
                ring = [((x + dx + 0.045 * math.cos(t), y + dy, zp + 0.045 + r * 1.5 + 0.045 * math.sin(t)), 0.01, 0.01) for t in (2 * math.pi * k / 8 for k in range(8))]
                b.add(tube(ring, sub=1, n=4, ref=V((0, 1, 0)), closed=True, caps=(False, False)), M["iron"], "root", "ring")
        else:
            c = (x, y, zp + 0.26)
            b.add(lumpy(ellipsoid(c, (0.25, 0.23, 0.25), n=9, rings=6), c, 0.1, 3.0, 8), M["hide_pale"], "root", "sack")
            b.add(common.cone(V((x, y, zp + 0.46)), (0.1, 0, 1), 0.16, 0.08, n=6), M["hide_pale"], "root", "sack")

    s.part("net_rack")
    for x in (-1.5, 0.0, 1.5):
        b.add(log((x, -0.32, -SINK), (x, 0.05, 1.85), 0.04, n=6), M["wood_z"], "root", "leg")
        b.add(log((x + 0.08, 0.38, -SINK), (x + 0.08, -0.05, 1.85), 0.04, n=6), M["wood_z"], "root", "leg")
    b.add(log((-1.75, 0, 1.76), (1.75, 0, 1.76), 0.042, n=6), M["wood_x"], "root", "rail")
    wide, down = 2.9, 1.3

    def net(u, v):
        """u 0..1 along the rail, v 0..1 from the rail down the front."""
        sag = 0.16 * abs(math.sin(math.pi * u * 2)) * v
        return V((-wide / 2 + wide * u + 0.05 * math.sin(5 * v + 7 * u), -0.05 - 0.34 * v - 0.07 * math.sin(9 * u) * v, 1.81 - down * v + sag))

    step = 0.19 / wide
    k = down / wide
    for m in (-1, 1):
        u0 = -k if m > 0 else step / 2
        while u0 < (1.0 if m > 0 else 1.0 + k):
            v0, v1 = max(0.0, -u0 / k if m > 0 else (u0 - 1) / k), min(1.0, (1 - u0) / k if m > 0 else u0 / k)
            if v1 - v0 > 0.05:
                pts = [v0 + (v1 - v0) * i / 4 for i in range(5)]
                b.add(tube([(net(u0 + m * k * v, v), 0.008, 0.008) for v in pts], sub=1, n=3, ref=V((0, 1, 0)), caps=(False, False)), M["net"], "root", "net")
            u0 += step
    b.add(tube([(net(i / 12, 1.0), 0.012, 0.012) for i in range(13)], sub=1, n=4, ref=V((0, 1, 0))), M["rope"], "root", "rope")
    for i in range(7):
        p = net((i + 0.5) / 7, 1.0)
        b.add(ellipsoid(p - V((0, 0, 0.03)), (0.04, 0.035, 0.05), n=6, rings=4), M["rock"], "root", "sinker")
    for i in range(6):  # its floats of bark, on the rail
        x = -1.25 + 0.5 * i
        b.add(log((x - 0.05, -0.03, 1.84), (x + 0.05, -0.03, 1.84), 0.045, n=6), M["crust_pale"], "root", "float")

    s.part("woodpile")
    r, rows = 0.105, 6
    for x in (-1.12, 1.12):
        for y in (-0.2, 0.2):
            b.add(log((x, y, -SINK), (x * 1.03, y, 1.32), 0.038, n=6), M["wood_z"], "root", "stake")
    for j in range(rows):
        n = 10 - j % 2
        for i in range(n):
            x = (i - (n - 1) / 2) * 0.212
            z = 0.09 + j * 0.186
            rr, length, turn = r * rnd.uniform(0.86, 1.04), 0.29 + rnd.uniform(-0.03, 0.03), rnd.uniform(0, 6)
            sides = rnd.choice((3, 5, 6)) if j else 6
            grow = 1.18 if sides == 3 else 1.0
            pts = [(rr * grow * math.cos(turn + 2 * math.pi * k / sides), rr * grow * math.sin(turn + 2 * math.pi * k / sides)) for k in range(sides)]
            geo = extrude(pts, (x, 0, z), (1, 0, 0), (0, 0, 1), 2 * length)
            verts, faces, fuv = geo
            b.add((verts, faces[2:], fuv[2:]), M["bark"], "root", "log")  # its sides, then its sawn ends
            b.add((verts, faces[:2], fuv[:2]), M["cut_wood"], "root", "end")
    s.close()


# ---------------------------------------------------------------- the hill fort and what its village lives of


def shield(b, M, c, lean, face, band):
    """A round shield 0.8 m across leaning back by `lean` degrees, its face -Y: a painted board, a rim, an iron boss."""
    a = math.radians(lean)
    n, up, c = V((0, -math.cos(a), math.sin(a))), V((0, math.sin(a), math.cos(a))), V(c)
    b.add(extrude(disc(0.4, 16), c, (1, 0, 0), up, 0.03), M[face], "root", "shield")
    b.add(extrude([(-0.385, -0.07), (0.385, -0.07), (0.385, 0.07), (-0.385, 0.07)], c + n * 0.017, (1, 0, 0), up, 0.006), M[band], "root", "shield")
    b.add(tube([(c + V((1, 0, 0)) * 0.4 * math.cos(t) + up * 0.4 * math.sin(t), 0.02, 0.028) for t in (2 * math.pi * k / 16 for k in range(16))], sub=1, n=5, ref=n, closed=True,
               caps=(False, False)), M["leather"], "root", "rim")
    b.add(ellipsoid(c + n * 0.03, (0.085, 0.085, 0.06), n=8, rings=5, axis=n, ref=V((1, 0, 0))), M["iron"], "root", "boss")


def lumps(b, M, rnd, c, r, h, n, size, cols, tag):
    """A heap r wide and h high round c: n lumps lying close over a dark cone of the last colour."""
    cone = revolve([(0.0, h * 0.86), (r * 0.35, h * 0.68), (r * 0.72, h * 0.28), (r * 0.92, 0.0), (r * 0.9, -0.1), (0.0, -0.1)], 11)
    b.add(transform(cone, lambda p: p + V(c)), M[cols[-1]], "root", "foot")
    for i in range(n):
        t, k = 2.4 * i, math.sqrt((i + 0.4) / n)
        q = size * rnd.uniform(0.75, 1.3)
        p = V(c) + V((r * k * math.cos(t), r * k * math.sin(t), h * (1 - k ** 1.25) + q * 0.1))
        lean = V((rnd.uniform(-0.6, 0.6), rnd.uniform(-0.6, 0.6), 1))
        turn = V((math.cos(i * 1.7), math.sin(i * 1.7), 0))
        geo = ellipsoid(p, (q, q * rnd.uniform(0.65, 0.95), q * rnd.uniform(0.5, 0.8)), n=5, rings=4, axis=lean, ref=turn)
        b.add(lumpy(geo, p, 0.35, 0.7 / size, i, flat=1.0), M[cols[rnd.randrange(len(cols))]], "root", tag)


def build_hill_fort(s, M):
    b, rnd = s.b, random.Random(7)
    s.part("spear_rack")
    for x in (-1.3, 1.3):
        b.add(log((x, 0.1, -SINK), (x, 0.1, 1.45), 0.06, n=7), M["wood_z"], "root", "post")
        b.add(log((x, 0.62, -0.05), (x, 0.13, 0.95), 0.04, n=6), M["wood_z"], "root", "brace")
        b.add(log((x, -0.42, 0.06), (x, 0.55, 0.06), 0.045, n=6), M["wood_y"], "root", "foot")
    b.add(log((-1.42, 0.02, 1.28), (1.42, 0.02, 1.28), 0.045, n=6), M["wood_x"], "root", "rail")
    b.add(box((0, -0.36, 0.09), (2.7, 0.14, 0.1)), M["planks_x"], "root", "rail")
    for i in range(7):
        x = -1.08 + 0.36 * i + rnd.uniform(-0.03, 0.03)
        foot, top = V((x + rnd.uniform(-0.05, 0.05), -0.36, 0.13)), V((x, 0.13, 2.05 + rnd.uniform(-0.08, 0.1)))
        d = (top - foot).normalized()
        b.add(log(foot, top, 0.017, n=6), M["honey_z"], "root", "shaft")
        side = V((1, 0, 0))
        b.add(tube([(top - d * 0.1, 0.022, 0.022), (top + d * 0.03, 0.018, 0.018)], sub=1, n=6, ref=side), M["iron"], "root", "head")
        b.add(extrude([(0, 0.0), (0.038, 0.09), (0.0, 0.31), (-0.038, 0.09)], top, side, d, 0.014), M["sign_steel"], "root", "head")
    shield(b, M, (-0.72, -0.62, 0.42), 16, "paint_red", "linen")
    shield(b, M, (0.66, -0.62, 0.42), 14, "linen", "paint_red")

    s.part("horn_post")
    b.add(tube([((0, 0, -SINK), 0.11, 0.11), ((0, 0, 1.2), 0.1, 0.1), ((0, 0, 2.42), 0.09, 0.09)], sub=1, n=8, ref=V((1, 0, 0))), M["wood_z"], "root", "post")
    for z in (0.95, 1.02, 2.0):  # carved rings
        b.add(tube([((0, 0, z - 0.02), 0.118, 0.118), ((0, 0, z + 0.02), 0.118, 0.118)], sub=1, n=8, ref=V((1, 0, 0))), M["carved_old"], "root", "ring")
    for side in (-1, 1):
        b.add(slab((side * 0.27, -0.1, 2.42), (0.31, 0, -side * 0.17), (0, 0.42, 0), (side * 0.008, 0, 0.015)), M["planks_y"], "root", "roof")
    b.add(log((0, -0.46, 2.27), (0, 0.24, 2.27), 0.04, n=6), M["wood_y"], "root", "arm")
    # The horn, an aurochs', in two straps from the arm: its mouthpiece up left, its bell to the right.
    way = [((-0.52, -0.3, 1.92), 0.018), ((-0.44, -0.3, 1.74), 0.032), ((-0.24, -0.3, 1.56), 0.05), ((0.02, -0.3, 1.5), 0.068), ((0.28, -0.3, 1.58), 0.088), ((0.46, -0.3, 1.75), 0.108)]
    b.add(tube([(p, r, r) for p, r in way], sub=2, n=9, ref=V((0, 1, 0))), M["horn"], "root", "horn")
    b.add(tube([(way[0][0], 0.024, 0.024), ((V(way[0][0]) + V(way[1][0])) / 2, 0.031, 0.031)], sub=1, n=8, ref=V((0, 1, 0))), M["horn_dark"], "root", "horn")
    d = (V(way[5][0]) - V(way[4][0])).normalized()
    e = V(way[5][0])
    b.add(tube([(e - d * 0.05, 0.112, 0.112), (e + d * 0.012, 0.117, 0.117)], sub=1, n=9, ref=V((0, 1, 0))), M["sign_steel"], "root", "bell")
    b.add(tube([(e + d * 0.008, 0.095, 0.095), (e + d * 0.016, 0.095, 0.095)], sub=1, n=9, ref=V((0, 1, 0))), M["horn_dark"], "root", "bell")
    for x, z, r in ((-0.2, 1.545, 0.062), (0.26, 1.575, 0.094)):
        b.add(tube([((x - 0.02, -0.3, z), r, r), ((x + 0.025, -0.3, z + 0.005), r, r)], sub=1, n=9, ref=V((0, 1, 0))), M["leather"], "root", "strap")
        b.add(log((x, -0.3, z + r * 0.8), (0, -0.3, 2.25), 0.012, n=4), M["leather"], "root", "strap")

    s.part("bench")
    half = [(0.19 * math.cos(math.pi * k / 6), -0.15 * math.sin(math.pi * k / 6)) for k in range(7)]  # flat side up
    b.add(extrude(half, (0, 0, 0.47), (0, 1, 0), (0, 0, 1), 2.1), M["wood_x"], "root", "seat")
    b.add(box((0, 0, 0.476), (2.08, 0.35, 0.012)), M["honey_x"], "root", "top")
    for x in (-0.78, 0.78):
        for m in (-1, 1):
            b.add(log((x + 0.1 * (1 if x > 0 else -1), m * 0.24, -0.06), (x, m * 0.07, 0.4), 0.035, n=6), M["wood_z"], "root", "leg")

    s.part("amber_table")
    top = 0.8
    tabletop(b, M, 1.9, 0, 0.8, top, rnd)
    for x in (-0.7, 0.7):
        for m in (-1, 1):
            b.add(log((x, m * 0.36, -0.05), (x, -m * 0.12, top - 0.045), 0.032, n=6), M["wood_z"], "root", "leg")
    b.add(log((-0.7, 0, 0.42), (0.7, 0, 0.42), 0.028, n=5), M["wood_x"], "root", "leg")
    b.add(box((0, -0.03, top + 0.008), (1.5, 0.72, 0.012)), M["cloth_deep"], "root", "cloth")
    b.add(slab((0, -0.415, top - 0.15), (0.75, 0, 0), (0, 0, 0.155), (0, -0.006, 0)), M["cloth_deep"], "root", "cloth")
    z = top + 0.014
    ambers = ("amber", "amber_pale", "amber", "amber_dark")
    for i, x in enumerate((-0.52, -0.12)):  # two bowls heaped with it
        prof = [(0.0, 0.03), (0.11, 0.045), (0.155, 0.10), (0.17, 0.10), (0.125, 0.02), (0.06, 0.0), (0.0, 0.0)]
        b.add(transform(revolve(prof, 10), lambda p, x=x: p + V((x, 0.1, z))), M["honey_x"], "root", "bowl")
        for k, (hx, hy, dz) in enumerate(heap(rnd, x, 0.1, 0.15, 12)):
            r = rnd.uniform(0.026, 0.042)
            b.add(ellipsoid((hx, hy, z + 0.075 + dz), (r, r * 0.8, r * 0.75), n=6, rings=4, axis=V((rnd.uniform(-1, 1), rnd.uniform(-1, 1), 1))), M[ambers[(k + i) % 4]], "root", "amber")
    for k in range(11):  # the big pieces in front, one by one
        x, y = -0.62 + 0.125 * k + rnd.uniform(-0.02, 0.02), -0.26 + 0.09 * (k % 2)
        r = rnd.uniform(0.03, 0.058)
        c = (x, y, z + r * 0.45)
        b.add(lumpy(ellipsoid(c, (r, r * 0.75, r * 0.6), n=7, rings=5), c, 0.2, 9.0, k), M[ambers[k % 4]], "root", "amber")
    for k, r in enumerate((0.15, 0.11)):  # strings of beads laid in rings
        for i in range(16 - 4 * k):
            t = 2 * math.pi * i / (16 - 4 * k)
            b.add(ellipsoid((0.42 + r * math.cos(t), 0.08 + r * 0.8 * math.sin(t), z + 0.018), (0.024, 0.024, 0.022), n=6, rings=4), M["amber" if k else "amber_pale"], "root", "bead")
    b.add(box((0.80, 0.12, top + 0.09), (0.2, 0.34, 0.18)), M["planks_y"], "root", "chest")

    s.part("iron_heap")
    lumps(b, M, rnd, (-0.25, 0, 0), 0.95, 0.62, 68, 0.17, ("ore", "ore_pale", "ore", "ore_dark"), "ore")
    t = basket(b, M, 1.05, -0.35, 0, 0.27, 0.3)
    for k, (x, y, dz) in enumerate(heap(rnd, 1.05, -0.35, 0.27, 10)):
        b.add(lumpy(ellipsoid((x, y, t + 0.02 + dz), (0.075, 0.07, 0.06), n=6, rings=4), (x, y, t + dz), 0.25, 6.0, k), M["ore" if k % 3 else "ore_pale"], "root", "ore")
    for i, (x, y, z) in enumerate(((0.92, 0.32, 0.09), (1.18, 0.28, 0.09), (1.04, 0.42, 0.24))):  # blooms from the smelting
        b.add(lumpy(ellipsoid((x, y, z), (0.15, 0.13, 0.1), n=8, rings=5), (x, y, z), 0.2, 5.0, 40 + i), M["bloom"], "root", "bloom")

    s.part("charcoal_pile")
    for y in (-0.78, 0.78):
        b.add(log((-1.1, y, 0.1), (1.1, y, 0.1), 0.11, n=7), M["bark"], "root", "log")
    b.add(log((-1.0, -0.85, 0.29), (-1.0, 0.85, 0.29), 0.1, n=7), M["bark"], "root", "log")
    lumps(b, M, rnd, (0.0, 0, 0), 0.82, 0.66, 56, 0.155, ("charcoal", "charcoal_pale", "charcoal"), "coal")
    for i in range(14):  # sticks still in their shape
        t, k = 2.4 * i, 0.25 + 0.6 * (i % 5) / 5
        c = V((0.8 * k * math.cos(t), 0.8 * k * math.sin(t), 0.66 * (1 - k) + 0.05))
        d = V((-math.sin(t + 0.5), math.cos(t + 0.5), rnd.uniform(-0.2, 0.2))).normalized() * rnd.uniform(0.12, 0.2)
        b.add(log(c - d, c + d, 0.032, n=5), M["charcoal_pale"], "root", "coal")
    t = basket(b, M, 1.32, -0.2, 0, 0.27, 0.3)
    for x, y, dz in heap(rnd, 1.32, -0.2, 0.27, 12):
        b.add(ellipsoid((x, y, t + 0.02 + dz), (0.07, 0.05, 0.05), n=5, rings=4, axis=V((rnd.uniform(-1, 1), rnd.uniform(-1, 1), 0.6))), M["charcoal"], "root", "coal")
    s.close()


def build_fences(s, M):
    b, rnd = s.b, random.Random(5)
    for name, half, posts in (("board_fence", 2.0, (-1.0, 1.0)), ("board_fence_short", 1.0, (0.0,))):
        s.part(name)
        n = round(half * 2 / 0.25)
        for i in range(n):
            x, w = -half + 0.25 * (i + 0.5), rnd.uniform(0.108, 0.117)
            low, top = -0.12, 1.12 + rnd.uniform(-0.035, 0.035)
            b.add(extrude([(-w, low), (w, low), (w, top), (0, top + 0.12), (-w, top)], (x, -0.045 + rnd.uniform(-0.006, 0.006), 0), (1, 0, 0), (0, 0, 1), 0.03),
                  M["honey_z" if i % 5 != 3 else "wood_z"], "root", "board")
        for z in (0.32, 0.92):
            b.add(box((0, 0.0, z), (half * 2, 0.05, 0.09)), M["honey_x"], "root", "rail")
        for x in posts:
            b.add(log((x, 0.09, -SINK), (x, 0.09, 1.3), 0.075, n=6), M["wood_z"], "root", "post")
    s.part("rail_fence")
    for x in (-1.0, 1.0):
        b.add(log((x, 0.07, -SINK), (x + rnd.uniform(-0.03, 0.03), 0.07, 1.15), 0.07, n=6), M["wood_z"], "root", "post")
    for z in (0.34, 0.68, 1.0):
        b.add(log((-2.03, -0.02, z + rnd.uniform(-0.03, 0.03)), (2.03, -0.02, z + rnd.uniform(-0.03, 0.03)), 0.05, n=5), M["wood_x"], "root", "rail")
    s.part("horse_rail")
    for x in (-1.45, 1.45):
        b.add(log((x, 0, -SINK), (x, 0, 1.2), 0.085, n=7), M["honey_z"], "root", "post")
    b.add(log((-1.8, 0, 1.08), (1.8, 0, 1.08), 0.06, n=7), M["honey_x"], "root", "rail")
    for y in (0.17, 0.57):
        b.add(slab((0, y, 0.47), (1.25, 0, 0), (0, (0.06 if y > 0.3 else -0.06), 0.15), (0, 0.015, 0)), M["planks_x"], "root", "trough")
    b.add(box((0, 0.37, 0.33), (2.4, 0.34, 0.04)), M["planks_x"], "root", "trough")
    for x in (-1.24, 1.24):
        b.add(box((x, 0.37, 0.32), (0.05, 0.52, 0.62)), M["planks_y"], "root", "trough")
    c = V((0, 0.37, 0.5))
    b.add(lumpy(ellipsoid(c, (1.17, 0.21, 0.17), n=9, rings=5, axis=V((0, 0, 1)), ref=V((1, 0, 0))), c, 0.12, 5.0, 3), M["hay"], "root", "hay")
    s.close()


def build_order(s, M):
    b = s.b
    s.part("market_cross")
    M = {**M, "stone": M["cobble_pale"]}
    for size, z0, z1 in ((1.7, -SINK, 0.2), (1.15, 0.2, 0.42), (0.62, 0.42, 0.86)):
        b.add(box((0, 0, (z0 + z1) / 2), (size, size, z1 - z0)), M["stone"], "root", "step")
    b.add(revolve([(0.0, 2.86), (0.27, 2.86), (0.27, 2.72), (0.145, 2.6), (0.21, 0.98), (0.27, 0.84), (0.0, 0.84)], 8), M["stone"], "root", "shaft")
    o, ex, ez = V((0, 0, 3.42)), V((1, 0, 0)), V((0, 0, 1))
    w, arm, foot, ring = 0.075, 0.46, 0.60, 0.335  # paper_doll.order_mark's shape, a little sturdier
    b.add(extrude([(-w, -foot), (w, -foot), (w, -w), (arm, -w), (arm, w), (w, w), (w, arm), (-w, arm), (-w, w), (-arm, w), (-arm, -w), (-w, -w)], o, ex, ez, 0.17), M["stone"], "root", "mark")
    n = 20  # the ring: a band round the cross, thinner than it
    for k in range(n):
        a0, a1 = 2 * math.pi * k / n, 2 * math.pi * (k + 1) / n
        pts = [(r * math.cos(a), r * math.sin(a)) for r, a in ((ring - 0.05, a0), (ring + 0.05, a0), (ring + 0.05, a1), (ring - 0.05, a1))]
        b.add(extrude(pts, o, ex, ez, 0.12), M["stone"], "root", "mark")

    s.part("hide_rack")
    for x in (-1.72, -0.57, 0.57, 1.72):
        b.add(log((x, 0, -SINK), (x, 0, 1.86), 0.05, n=6), M["wood_z"], "root", "post")
    for z in (0.32, 1.76):
        b.add(log((-1.85, 0, z), (1.85, 0, z), 0.04, n=6), M["wood_x"], "root", "rail")
    for x in (-1.72, 1.72):
        b.add(log((x, 0.62, -SINK), (x, 0.02, 1.4), 0.035, n=6), M["wood_z"], "root", "brace")
    # A hide: neck up, four legs, the belly drawn in between them; each a little other.
    hide = [(-0.09, 0.62), (0.10, 0.63), (0.14, 0.50), (0.38, 0.56), (0.44, 0.46), (0.30, 0.30), (0.27, 0.02), (0.31, -0.24), (0.46, -0.44), (0.38, -0.55), (0.17, -0.46),
            (0.02, -0.60), (-0.16, -0.47), (-0.39, -0.56), (-0.45, -0.43), (-0.30, -0.24), (-0.28, 0.03), (-0.31, 0.31), (-0.45, 0.45), (-0.37, 0.57), (-0.13, 0.49)]
    for i, (x, col, k) in enumerate(((-1.145, "hide_pale", 1.0), (0.0, "hide", 0.96), (1.145, "hide_mid", 1.02))):
        mid = V((x, 0, 1.04))
        flip = -1 if i == 1 else 1
        pts = [(flip * u * k, v * k) for u, v in hide]
        b.add(extrude(pts, mid, ex, ez, 0.018), M[col], "root", "hide")
        for u, v, to in ((-0.44, 0.45, (-0.56, 0.60)), (0.44, 0.46, (0.56, 0.60)), (-0.45, -0.43, (-0.56, -0.58)), (0.46, -0.44, (0.56, -0.58)), (0.0, 0.62, (0.0, 0.72)), (0.02, -0.60, (0.02, -0.72)),
                         (-0.28, 0.03, (-0.56, 0.05)), (0.27, 0.02, (0.56, 0.05))):
            b.add(log(mid + V((flip * u * k, 0, v * k)), mid + V((flip * to[0], 0, to[1])), 0.009, n=4), M["rope"], "root", "rope")

    s.part("market_table_eggs")
    rnd = random.Random(17)
    tabletop(b, M, 2.1, 0, 0.8, 0.805, rnd)
    for x in (-0.8, 0.8):
        for m in (-1, 1):
            b.add(log((x, m * 0.36, -0.05), (x, -m * 0.12, 0.76), 0.032, n=6), M["wood_z"], "root", "leg")
    b.add(log((-0.8, 0, 0.42), (0.8, 0, 0.42), 0.028, n=5), M["wood_x"], "root", "leg")
    for x0, r in ((-0.74, 0.25), (-0.2, 0.22)):
        top = basket(b, M, x0, -0.06, 0.805, r, 0.17)
        for x, y, dz in heap(rnd, x0, -0.06, r, 13):
            b.add(ellipsoid((x, y, top + 0.03 + dz), (0.04, 0.04, 0.052), n=6, rings=4, axis=V((rnd.uniform(-1, 1), rnd.uniform(-1, 1), 0.6))), M["egg"], "root", "egg")
    for x0, r, yellow in ((0.32, 0.25, 9), (0.8, 0.22, 2)):  # chanterelles, boletes
        top = basket(b, M, x0, -0.04, 0.805, r, 0.15)
        for k, (x, y, dz) in enumerate(heap(rnd, x0, -0.04, r, 12)):
            b.add(transform(revolve([(0.0, 0.055), (0.05, 0.04), (0.07, 0.0), (0.022, -0.005), (0.018, -0.06), (0.0, -0.06)], 7), lambda p, x=x, y=y, dz=dz, top=top: p + V((x, y, top + 0.06 + dz))),
                  M["cap_yellow" if k % yellow else "cap_brown"] if yellow > 5 else M["cap_brown"], "root", "mushroom")
    s.close()


SHEETS = {"town_signs": build_signs, "town_market": build_market, "town_boats": build_boats, "town_yard": build_yard, "hill_fort": build_hill_fort,
          "town_fences": build_fences, "town_order": build_order}
SIGNS = ["mug", "boot", "loaf", "horseshoe", "pelt", "star", "flame", "cross", "anvil", "keys", "helm", "sword", "book", "scales"]
MODELS = {  # model: (its sheet, its parts)
    **{"sign_" + n: ("town_signs", ["post", n]) for n in SIGNS},
    **{"market_stall_" + n: ("town_market", ["frame", n]) for n in ("cloth", "food", "wares")},
    "market_table": ("town_market", ["table"]),
    "boat": ("town_boats", ["boat"]), "river_boat": ("town_boats", ["river_boat"]),
    "trade_scales": ("town_yard", ["trade_scales"]), "net_rack": ("town_yard", ["net_rack"]), "woodpile": ("town_yard", ["woodpile"]),
    **{n: ("town_fences", [n]) for n in ("board_fence", "board_fence_short", "rail_fence", "horse_rail")},
    **{n: ("hill_fort", [n]) for n in ("spear_rack", "horn_post", "bench", "amber_table", "iron_heap", "charcoal_pile")},
    "market_cross": ("town_order", ["market_cross"]), "hide_rack": ("town_order", ["hide_rack"]),
    "market_table_eggs": ("town_order", ["market_table_eggs"]),
}
# A part set down several times, at these x: one draw call for a long run of fence, the texels shared.
ROWS = {"board_fence_long": ("board_fence", (-2.0, 2.0)), "rail_fence_long": ("rail_fence", (-2.0, 2.0))}
# Parts that would get too few texels, or need none: their scale in the unwrap.
BOOST = {"town_signs": {"sign": 1.5, "post": 0.7, "rock": 0.6}, "town_market": {"fish": 1.5, "pot": 1.3, "egg": 1.3, "mushroom": 1.3, "awning": 0.7},
         "town_boats": {"hull": 0.8}, "town_yard": {"net": 1.6, "log": 0.7},
         "hill_fort": {"amber": 2.0, "bead": 1.6, "horn": 1.6, "bell": 1.5, "head": 1.4, "shield": 1.2, "log": 0.7, "foot": 0.6}, "town_fences": {"post": 0.7},
         "town_order": {"mark": 1.5, "step": 0.8, "egg": 1.3, "mushroom": 1.3}}


def pick(whole, s, name, parts, coll):
    """The model: the sheet's object without the other parts, its own back at the origin."""
    import bmesh

    obj = whole.copy()
    obj.data = whole.data.copy()
    obj.name = obj.data.name = name
    coll.objects.link(obj)
    bm = bmesh.new()
    bm.from_mesh(obj.data)
    bm.verts.ensure_lookup_table()
    gone = []
    for v, owner in zip(bm.verts, s.owner):
        if owner in parts:
            v.co.x -= SPREAD * s.names.index(owner)
        else:
            gone.append(v)
    bmesh.ops.delete(bm, geom=gone, context="VERTS")
    bm.to_mesh(obj.data)
    bm.free()
    return obj


def in_row(one, name, xs, coll):
    """The model of the object `one` set down at each x of xs."""
    import bmesh
    from mathutils import Matrix

    obj = one.copy()
    obj.data = one.data.copy()
    obj.name = obj.data.name = name
    coll.objects.link(obj)
    bm = bmesh.new()
    for x in xs:
        bm.from_mesh(one.data)
        new = [v for v in bm.verts if not v.tag]
        bmesh.ops.transform(bm, matrix=Matrix.Translation((x, 0, 0)), verts=new)
        for v in bm.verts:
            v.tag = True
    bm.to_mesh(obj.data)
    bm.free()
    return obj


def build(bake=True, tex_dir=None, only=None):
    """Returns {name: obj}, all at the origin."""
    coll = common.clear_collection(COLL)
    M = materials()
    objs = {}
    for sheet_name, builder in SHEETS.items():
        if only and sheet_name not in only:
            continue
        s = Sheet()
        builder(s, M)
        whole = common.finish_mesh(s.b, coll, sheet_name)
        assert len(whole.data.vertices) == len(s.owner), sheet_name + ": validate() dropped vertices"
        whole.data.set_sharp_from_angle(angle=math.radians(50))
        # The boosts scale each part round its own middle: the unwrap only looks at the size.
        common.uv_unwrap(whole, s.b.tags, {tag: ((0, 0, 0), k) for tag, k in BOOST[sheet_name].items()})
        if bake:
            out = tex_dir or bpy.app.tempdir or "/tmp"
            tex = common.bake_texture(whole, os.path.join(out, sheet_name + ".png"), TEX, sheet_name, ao_distance=0.35)
            common.use_baked_material(whole, tex)
        for name, (of, parts) in MODELS.items():
            if of != sheet_name:
                continue
            obj = objs[name] = pick(whole, s, name, parts, coll)
            (x0, x1), (y0, y1), (z0, z1) = trees.extents(obj)
            print("{}: {} tris, x {:.2f}..{:.2f}, y {:.2f}..{:.2f}, z {:.2f}..{:.2f} (m)".format(name, common.tri_count(obj), x0, x1, y0, y1, z0, z1))
        for name, (part, xs) in ROWS.items():
            if part in s.names:
                obj = objs[name] = in_row(objs[part], name, xs, coll)
                print("{}: {} tris".format(name, common.tri_count(obj)))
        whole.hide_render = True  # the next sheet's bake is not shaded by it
        for obj in objs.values():
            obj.hide_render = True
        bpy.data.objects.remove(whole)
        bpy.context.view_layer.update()
    for obj in objs.values():
        obj.hide_render = False
    return objs


def main():
    args = sys.argv[sys.argv.index("--") + 1:]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    only = args[args.index("--only") + 1].split(",") if "--only" in args else None
    exporting = "--export" in args
    tex_dir = os.path.join(REPO, "media", "textures", "decor", GROUP)
    objs = build(tex_dir=tex_dir if exporting else None, only=only)
    if "--review" in args:
        village.review(args[args.index("--review") + 1], objs)
    if exporting:
        village.export(objs, os.path.join(REPO, "media", "models", "decor", GROUP))


if __name__ == "__main__" and "--" in sys.argv:
    main()
