"""The insides of the buildings (plans building-screen, building-pictures): the pictures behind the building screen, a scene a function
(SCENES), rendered with Cycles from a camera in the room. Not a model: nothing is exported. Run by tools/interiors.py:

    tools/render.sh -b --python tools/blender/models/interiors.py -- --out DIR [--only home_baltic] [--samples 256] [--scale 100]

In metres: x to the right, y into the room, z up; the camera stands near y = 0. No people (the portraits say who is
there). What matters stays in the middle 65 % of the width (a 4:3 window cuts the sides) and 70 % of the height (21:9);
at the bottom left lies the text box. The parts: interior_parts.py; rooms and furniture: interior_props.py; more scenes:
interior_trades.py, interior_halls.py. This file holds the homes.
"""

import argparse
import math
import os
import random
import sys

import bpy
from mathutils import Matrix
from mathutils import Vector as V

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import interior_halls  # noqa: E402
import interior_trades  # noqa: E402
from interior_parts import bench, bundle, camera, candle, cauldron, haze, hearth, table  # noqa: E402
from interior_props import *  # noqa: E402,F403

W, H = 1920, 1080


# ---------------------------------------------------------------- the scenes


def home_baltic():
    """A Baltic log house: a clay floor, an open hearth under a smoke-black roof, a table laid for the house, a long bench,
    herbs and flax drying on the tie beams, a woven red band on the wall. Warm brown wood, neither new nor old."""
    random.seed(11)
    M = Materials()
    X, Y, Z = 3.5, 5.6, 2.35  # half the width, the back wall, the walls' height
    mesh("floor", [(-5, -2, 0), (5, -2, 0), (5, 7, 0), (-5, 7, 0)], [[0, 1, 2, 3]], M["floor"])
    straw_on(M["straw"], -X, X, 0.6, Y, 1500)
    win = (-0.95, 1.52, 0.62, 0.56)  # x, z, w, h
    log_wall(M, (-X - 0.3, Y, 0), (X + 0.3, Y, 0), Z + 0.1, [(win[0] - win[2] / 2 + X + 0.3, win[0] + win[2] / 2 + X + 0.3, win[1] - win[3] / 2, win[1] + win[3] / 2)])
    log_wall(M, (-X, -1.5, 0.12), (-X, Y + 0.3, 0.12), Z)
    log_wall(M, (X, -1.5, 0.12), (X, Y + 0.3, 0.12), Z)
    window(M, win[:2], win[2], win[3], Y)
    # the roof: tie beams, rafters, boards black with smoke; the gable's logs
    for y in (1.75, 3.35, 4.95):
        beam((-X - 0.2, y, Z + 0.05), (X + 0.2, y, Z + 0.05), 0.19, 0.21, M["beam"], bevel=0.025)
        for s in (-1, 1):
            beam((s * (X + 0.2), y, Z + 0.1), (0, y, Z + 2.9), 0.13, 0.15, M["beam"])
    for s in (-1, 1):
        for i in range(13):
            t = (i + 0.5) / 13
            p = V((s * (X + 0.25) * (1 - t), 0, Z + 0.22 + 2.9 * t))
            beam(p + V((0, -1.5, 0)), p + V((0, Y + 0.4, 0)), 0.33, 0.03, M["beam"], up=V((s * 0.63, 0, 0.77)))
    z = Z + 0.35
    while z < Z + 2.7:
        half = (X + 0.2) * (1 - (z - Z) / 2.95)
        log((-half, Y, z), (half, Y, z), 0.135, M["log"])
        z += 0.25

    # the hearth, right of the middle, its cauldron from the beam
    hx, hy = 1.12, 3.55
    hearth(M, (hx, hy), 0.55)
    cauldron(M, (hx, hy - 0.02, 0.74), 0.21, Z)
    for i in range(9):  # firewood by it
        x, zz = 2.35 + 0.13 * (i % 4) + 0.06 * (i // 4), 0.07 + 0.115 * (i // 4)
        log((x, 3.2 + random.uniform(-0.03, 0.03), zz), (x + 0.02, 3.72, zz), 0.058, M["log"])

    # the table, left of the middle, and its benches
    tx, ty, th = -1.0, 3.35, 0.78
    table(M, (tx, ty), 1.75, 0.78, th)
    bench(M, tx - 0.95, tx + 0.85, ty - 0.72, 0.28, 0.46)
    draped("runner", [(tx - 0.88, ty - 0.17, th + 0.006), (tx + 0.88, ty - 0.17, th + 0.006), (tx + 0.88, ty + 0.17, th + 0.006), (tx - 0.88, ty + 0.17, th + 0.006)],
           M["linen"], folds=0.006)
    lathe([(0.001, 0), (0.12, 0.0), (0.158, 0.035), (0.14, 0.085), (0.08, 0.115), (0.001, 0.122)], (tx + 0.18, ty + 0.02, th + 0.02), M["bread"], wobble=0.07)
    bowl((tx - 0.45, ty - 0.2, th + 0.01), 0.105, 0.075, M["pale"], M["bread"])
    bowl((tx + 0.55, ty - 0.18, th + 0.01), 0.105, 0.075, M["pale"], M["yarrow"])
    bowl((tx - 0.52, ty + 0.24, th + 0.01), 0.10, 0.07, M["clay"])
    jug((tx - 0.14, ty + 0.12, th + 0.01), 0.085, 0.25, M["clay"], 2.6)
    candle(M, (tx + 0.55, ty + 0.17, th + 0.01))
    beam((tx + 0.02, ty - 0.22, th + 0.016), (tx + 0.25, ty - 0.26, th + 0.016), 0.022, 0.004, M["iron"], up=UP, bevel=0.001)

    # the back wall: a long bench with a chest and pots, a shelf, the woven band
    bench(M, -2.9, 0.62, Y - 0.38, 0.42, 0.45, "board")
    beam((0.55, Y - 0.27, 1.55), (2.75, Y - 0.27, 1.55), 0.27, 0.045, M["board"])
    for x in (0.8, 1.65, 2.5):
        beam((x, Y - 0.12, 1.33), (x, Y - 0.36, 1.52), 0.05, 0.05, M["beam"])
    for x, r, h, m in ((0.76, 0.10, 0.20, "clay"), (1.02, 0.085, 0.26, "clay_dark"), (1.30, 0.12, 0.19, "clay"), (1.95, 0.105, 0.23, "clay_dark"), (2.22, 0.085, 0.15, "clay"), (2.5, 0.11, 0.24, "clay")):
        pot((x, Y - 0.27, 1.575), r, h, M[m])
    bowl((1.63, Y - 0.27, 1.575), 0.12, 0.08, M["pale"])
    bowl((1.63, Y - 0.27, 1.615), 0.115, 0.08, M["pale"])
    for x, r, h in ((0.95, 0.07, 0.13), (1.25, 0.06, 0.11), (2.1, 0.07, 0.14), (2.38, 0.055, 0.1)):  # cups and ladles on pegs under it
        rope([(x, Y - 0.15, 1.42), (x, Y - 0.24, 1.40), (x, Y - 0.25, 1.36)], 0.008, M["beam"])
        rope([(x, Y - 0.25, 1.38), (x + 0.005, Y - 0.24, 1.2), (x, Y - 0.23, 1.06)], 0.009, M["pale"])
        lathe([(0.001, 0), (0.7 * r, 0.1 * r), (r, 0.6 * r), (0.9 * r, 0.6 * r), (0.001, 0.2 * r)], (x, Y - 0.23, 1.0), M["pale"], tilt=Matrix.Rotation(1.2, 3, "X"))
    draped("band", [(-2.62, Y - 0.17, 2.12), (-1.62, Y - 0.17, 2.12), (-1.62, Y - 0.16, 1.02), (-2.62, Y - 0.16, 1.02)], M["wool"], folds=0.022)
    beam((-2.72, Y - 0.17, 2.13), (-1.52, Y - 0.17, 2.13), 0.035, 0.035, M["pale"])
    # on the bench: a chest, a basket of onions, a pot
    beam((-2.55, Y - 0.38, 0.62), (-1.85, Y - 0.38, 0.62), 0.34, 0.27, M["board"], bevel=0.015)
    beam((-2.58, Y - 0.38, 0.775), (-1.82, Y - 0.38, 0.775), 0.37, 0.045, M["beam"])
    for x in (-2.4, -2.0):
        beam((x, Y - 0.56, 0.48), (x, Y - 0.56, 0.79), 0.035, 0.012, M["iron"], up=V((0, -1, 0)), bevel=0.002)
    pot((-1.42, Y - 0.38, 0.48), 0.14, 0.27, M["clay_dark"])
    lathe([(0.001, 0), (0.13, 0), (0.17, 0.08), (0.185, 0.15), (0.17, 0.15), (0.15, 0.06), (0.001, 0.05)], (-0.35, Y - 0.38, 0.48), M["straw"], wobble=0.03)
    for i in range(12):
        a, q = i * 2.4, 0.045 * math.sqrt(i)
        lathe([(0.001, 0), (0.03, 0.008), (0.043, 0.035), (0.03, 0.062), (0.006, 0.075), (0.003, 0.1)], (-0.35 + q * math.cos(a), Y - 0.38 + q * math.sin(a), 0.58 + 0.02 * (12 - i) / 6), M["onion"], k=18,
              wobble=0.05)

    # the right: a barrel; the left: a broom
    barrel(M, (2.75, 4.75, 0), 0.31, 0.82)
    bowl((2.72, 4.72, 0.80), 0.13, 0.09, M["pale"])
    # by it a stool with a spun hank of flax
    lathe([(0.001, 0.40), (0.17, 0.40), (0.18, 0.42), (0.18, 0.45), (0.17, 0.46), (0.001, 0.46)], (0.22, 2.72, 0), M["board"], wobble=0.02)
    for a in (0.5, 2.6, 4.7):
        d = V((math.cos(a), math.sin(a), 0))
        beam(V((0.22, 2.72, 0.41)) + d * 0.09, V((0.22, 2.72, 0)) + d * 0.18, 0.038, 0.038, M["beam"])
    draped("fur", [(0.03, 2.60, 0.475), (0.40, 2.56, 0.475), (0.42, 2.88, 0.475), (0.04, 2.90, 0.475)], M["fur"], folds=0.03, hang=0.05)
    beam((-3.2, 4.55, 0.02), (-3.32, 4.75, 1.45), 0.032, 0.032, M["pale"])
    strands("broom", [(V((-3.215, 4.57, 0.38)), V((-3.2 + random.gauss(0, 0.075), 4.52 + random.gauss(0, 0.05), 0.01))) for _ in range(170)], M["herb_dry"], 0.0028)

    # drying on the tie beams
    for x, y, m, sp in ((-2.35, 3.24, "herb", 0.11), (-1.85, 3.24, "yarrow", 0.12), (-0.25, 3.24, "herb_dry", 0.11), (0.22, 3.24, "herb", 0.12), (1.95, 3.24, "yarrow", 0.10), (2.4, 3.24, "herb_dry", 0.12),
                        (-0.1, 4.84, "herb", 0.11), (0.35, 4.84, "yarrow", 0.10)):
        rope([(x, y, Z + 0.14), (x, y, Z - 0.02)], 0.004, M["flax"])
        bundle((x, y, Z - 0.07), random.uniform(0.34, 0.46), sp, M["herb_dry"], M[m], M["wool"])
    bundle((-1.35, 3.22, Z - 0.06), 0.62, 0.07, M["flax"], M["flax"], M["wool"], 240, 1)
    for i in range(15):  # a string of onions
        a = i * 2.1
        lathe([(0.001, 0), (0.028, 0.008), (0.04, 0.033), (0.028, 0.058), (0.005, 0.07)], (2.12 + 0.04 * math.cos(a), 4.83 + 0.04 * math.sin(a), Z - 0.16 - 0.035 * i), M["onion"], k=18, wobble=0.05)
    rope([(2.12, 4.84, Z + 0.1), (2.12, 4.83, Z - 0.7)], 0.008, M["straw"])

    # light: the fire, the day at the window, a little of it from the door behind the camera
    light("POINT", (hx, hy - 0.05, 0.62), 95, (1.0, 0.42, 0.13), 0.13)
    light("POINT", (hx - 0.05, hy - 0.5, 0.75), 38, (1.0, 0.46, 0.16), 0.2)
    light("SPOT", (win[0] - 1.0, Y + 2.8, 3.55), 9000, (1.0, 0.88, 0.68), 0.04, (win[0] + 0.12, Y, win[1]), 0.5)
    light("AREA", (win[0], Y - 0.12, win[1]), 16, (0.70, 0.83, 1.0), 0.55, (win[0], 0, 0.6))
    light("AREA", (-1.6, -1.2, 2.3), 60, (1.0, 0.80, 0.58), 1.6, (-0.4, 3.6, 0.6))
    haze(0.011)
    camera((-0.25, -0.55, 1.58), (0.10, 3.9, 1.13), 23.5)


def home_germanic():
    """A Germanic house: lime between dark timbers, a brick fireplace, a scrubbed table with bowls turned over in a straight
    row, plates on a rack, wooden shoes by their size, a leaded window."""
    random.seed(12)
    M = Materials()
    X, Y, Z = 3.5, 5.6, 2.5
    floor(M)
    win = (-1.05, 1.68, 1.0, 0.85)
    frame_room(M, X, Y, Z, [win], posts=[-3.41, -2.65, -1.68, -0.42, 0.55, 2.55, 3.41], bars=(4, 4))
    fireplace(M, 1.55, Y, 1.7, 0.7, 1.05, 0.9, Z)
    cauldron(M, (1.55, Y - 0.42, 0.62), 0.15, 1.05)
    for i, (r, h, m) in enumerate(((0.07, 0.2, "pewter"), (0.09, 0.24, "glaze_white"), (0.06, 0.15, "pewter"), (0.085, 0.22, "clay"))):
        jug((0.95 + 0.38 * i, Y - 0.68, 1.42), r, h, M[m], 3.6)
    heart = [(0, -0.5), (0.42, -0.02), (0.45, 0.22), (0.3, 0.4), (0.12, 0.38), (0, 0.24), (-0.12, 0.38), (-0.3, 0.4), (-0.45, 0.22), (-0.42, -0.02)]
    flat(heart, (1.55, Y - 0.6, 1.95), 0.36, M["cloth_red"], 0.012)
    # the table, seven bowls in a row
    long_table(M, -1.95, 0.15, 3.1, 3.85, 0.77, "scrubbed", "frame")
    form(M, -1.95, 0.1, 2.55, 2.83, 0.45, "scrubbed", "frame")
    form(M, -1.95, 0.1, 4.12, 4.4, 0.45, "scrubbed", "frame")
    for i in range(7):
        lathe([(0.105, 0), (0.09, 0.04), (0.05, 0.07), (0.05, 0.08), (0.001, 0.08)], (-1.74 + 0.275 * i, 3.38, 0.772), M["pale"], wobble=0.01)
    candle(M, (-0.9, 3.66, 0.772), 0.2)
    jug((-0.5, 3.66, 0.772), 0.085, 0.25, M["glaze_white"], 3.4)
    # plates on their rack, a chest, shoes from the largest to the smallest
    for z in (1.35, 1.75):
        block(M["frame"], (-2.62, Y - 0.16, z - 0.03), (-1.76, Y - 0.02, z), 0.006)
        block(M["frame"], (-2.62, Y - 0.17, z + 0.11), (-1.76, Y - 0.15, z + 0.13), 0.004)
        for i in range(4):
            plate(M, (-2.52 + 0.215 * i, Y - 0.09, z + 0.12), 0.105, "pewter" if z < 1.5 else "glaze_blue", lean(80))
    chest(M, (-2.2, Y - 0.35, 0), 0.95, 0.5, 0.55, 0, "frame")
    for i in range(6):
        s = 1.0 - 0.11 * i
        for d in (0, 0.12 * s):
            with placed((0.42 + 0.28 * i + d, 4.32, 0.012), 0, None, s):
                ob = lathe([(0.001, 0), (0.045, 0), (0.055, 0.03), (0.05, 0.08), (0.035, 0.085), (0.03, 0.05), (0.001, 0.04)], (0, 0, 0), M["pale"])
                ob.matrix_basis = Matrix.Diagonal((1, 2.6, 1, 1))
                ball((0, -0.09, 0.045), (0.05, 0.065, 0.045), M["pale"])
    stool(M, (0.75, 3.05), 0.44)
    basket(M, (2.75, 4.35, 0), 0.24, 0.3, None)
    for i in range(6):
        log((2.62 + 0.05 * i, 4.2, 0.2 + 0.05 * (i % 3)), (2.68 + 0.05 * i, 4.5, 0.42 + 0.03 * (i % 2)), 0.035, M["log"])
    xs = pegs(M, 2.62, 3.3, Y - 0.02, 1.85, 2, "frame")
    cloak(M, (xs[0], Y - 0.1, 1.84), "cloth_grey", 0.36, 1.05)
    cloak(M, (xs[1], Y - 0.1, 1.84), "cloth_blue", 0.36, 1.0)
    day(win, Y, 9000, 30)
    fill(95)
    haze(0.007)
    camera((-0.25, -0.55, 1.58), (0.10, 3.9, 1.13), 23.5)


def home_slavic():
    """An izba, as well off as a Baltic house and no richer (the user, 2026-12-26: neither is poor, no wood floors): yellow
    logs, a clay floor, a whitewashed stove with a few painted flowers and a quilt on it, an icon under its towel, a laid
    table, a chest, a shelf of pots, a carved window."""
    random.seed(13)
    M = Materials()
    X, Y, Z = 3.5, 5.6, 2.4
    floor(M)
    straw_on(M["straw"], -X, X, 0.6, Y, 1300)
    win = (-0.95, 1.5, 0.62, 0.56)
    izba_room(M, X, Y, Z, [win], trim=("red", "board_gold"))
    pech(M, 0.95, 3.15, 3.95, Y - 0.1, 1.72, 2.4, open_x=1.85, paint=False)
    for x, z in ((1.24, 1.27), (2.62, 1.27)):
        flower_painted(M, (x, 3.948, z), 0.105)
    draped("quilt", [(1.0, 3.98, 1.74), (1.6, 3.98, 1.74), (1.6, 5.3, 1.76), (1.0, 5.3, 1.76)], M["wool"], folds=0.05)
    draped("quilt", [(1.02, 3.86, 1.50), (1.58, 3.86, 1.46), (1.58, 3.93, 1.77), (1.02, 3.93, 1.77)], M["wool"], folds=0.03)
    # the corner with its icon and a towel
    saint(M, (-2.35, Y - 0.24, 1.66), 0.34, 0.42, "red", "blue", "board_gold", 2, bust=True)
    for s in (-1, 1):
        draped("towel", [(-2.35 + s * 0.25 - 0.08, Y - 0.27, 2.18), (-2.35 + s * 0.25 + 0.08, Y - 0.27, 2.18), (-2.35 + s * 0.26 + 0.09, Y - 0.27, 1.45), (-2.35 + s * 0.26 - 0.09, Y - 0.27, 1.45)], M["towel"], folds=0.02)
    block(M["board_gold"], (-2.62, Y - 0.34, 1.60), (-2.08, Y - 0.14, 1.64), 0.006)
    taper(M, (-2.15, Y - 0.30, 1.64), 0.09, 0.012, 3)
    # the table, laid; the benches
    long_table(M, -2.1, 0.0, 3.55, 4.25, 0.78, "board_gold", "beam")
    form(M, -2.15, -0.05, 3.0, 3.28, 0.46, "board_gold", "beam")
    form(M, -3.3, 0.75, Y - 0.58, Y - 0.17, 0.46, "board_gold", "beam")
    draped("runner", [(-2.05, 3.76, 0.787), (-0.05, 3.76, 0.787), (-0.05, 4.04, 0.787), (-2.05, 4.04, 0.787)], M["towel"], folds=0.006)
    loaf(M, (-1.15, 3.9, 0.79), 0.16)
    bowl((-1.65, 3.83, 0.79), 0.12, 0.08, M["pale"], M["grain"])
    bowl((-0.62, 3.80, 0.79), 0.11, 0.08, M["pale"], M["bread"])
    jug((-0.82, 4.08, 0.79), 0.085, 0.25, M["clay"], 2.8)
    for x in (-1.88, -1.4):
        mug(M, (x, 4.1, 0.785), 0.045, 0.11, "pale")
    candle(M, (-0.3, 3.98, 0.79))
    # on the bench a chest, birch-bark boxes, a basket; over it a shelf of pots
    chest(M, (-1.65, Y - 0.4, 0.46), 0.66, 0.34, 0.3, 0, "board")
    for x, h in ((-0.35, 0.2), (-0.08, 0.15)):
        lathe([(0.001, 0), (0.09, 0), (0.09, h), (0.095, h), (0.095, h + 0.03), (0.001, h + 0.035)], (x, Y - 0.38, 0.46), M["birch"])
    basket(M, (0.32, Y - 0.38, 0.46), 0.17, 0.17, "onion")
    bracket_shelf(M, -0.3, 0.85, Y - 0.13, 1.62, 0.26, "board_gold")
    for x, r, h, m in ((-0.12, 0.10, 0.2, "clay"), (0.13, 0.085, 0.25, "clay_dark"), (0.38, 0.11, 0.18, "clay"), (0.66, 0.09, 0.22, "clay")):
        pot((x, Y - 0.27, 1.642), r, h, M[m])
    # the distaff by the stove, dried fish and herbs, the oven's peel and fork, firewood
    block(M["board_gold"], (0.36, 4.0, 0.0), (0.76, 4.17, 0.06), 0.01)
    block(M["board_gold"], (0.40, 4.06, 0.03), (0.45, 4.11, 0.98), 0.008)
    lathe([(0.02, 0), (0.09, 0.08), (0.10, 0.2), (0.05, 0.36), (0.001, 0.42)], (0.425, 4.085, 0.92), M["flax"], wobble=0.15)
    fish_string(M, -1.75, 3.35, Z - 0.05, 6, 0.25, 0.085)
    for x, m in ((0.1, "herb"), (0.55, "yarrow")):
        bundle((x, 3.42, Z - 0.05), 0.36, 0.10, M["herb_dry"], M[m], M["wool"])
    for x in (2.5, 2.8):
        beam((x, 3.72, 0.02), (x + 0.16, 3.93, 1.65), 0.028, 0.028, M["pale"])
    bucket(M, (0.62, 3.2, 0), 0.16, 0.28)
    for i in range(7):
        x, zz = 2.3 + 0.13 * (i % 4) + 0.06 * (i // 4), 0.07 + 0.115 * (i // 4)
        log((x, 3.05, zz), (x + 0.02, 3.55, zz), 0.055, M["log"])
    day(win, Y, 8500, 20)
    fill(75)
    haze(0.009)
    camera((-0.25, -0.55, 1.58), (0.10, 3.9, 1.13), 23.5)


SCENES = {"home_baltic": home_baltic, "home_germanic": home_germanic, "home_slavic": home_slavic, **interior_trades.SCENES, **interior_halls.SCENES}


def setup(samples, scale):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.render.engine = "CYCLES"
    sc.cycles.device = "CPU"
    sc.cycles.samples = samples
    sc.cycles.use_denoising = True
    sc.cycles.adaptive_threshold = 0.05  # with the denoiser no difference to see, a third of the time saved
    sc.cycles.max_bounces = 5
    sc.cycles.diffuse_bounces = 4
    sc.cycles.transparent_max_bounces = 24
    sc.cycles.sample_clamp_indirect = 6.0
    sc.render.resolution_x, sc.render.resolution_y, sc.render.resolution_percentage = W, H, scale
    sc.render.image_settings.file_format = "PNG"
    sc.render.image_settings.color_mode = "RGB"
    sc.view_settings.view_transform = "AgX"
    sc.view_settings.look = "AgX - Medium High Contrast"
    sc.view_settings.exposure = 0.35
    world = bpy.data.worlds.new("world")
    sc.world = world
    world.use_nodes = True
    world.node_tree.nodes["Background"].inputs["Color"].default_value = (0.004, 0.003, 0.002, 1)


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", required=True)
    ap.add_argument("--only", default="")
    ap.add_argument("--samples", type=int, default=32)
    ap.add_argument("--scale", type=int, default=100)
    args = ap.parse_args(argv)
    for name in args.only.split(",") if args.only else SCENES:
        setup(args.samples, args.scale)
        SCENES[name]()
        print("scene", name, len(bpy.data.objects), "objects", flush=True)
        bpy.context.scene.render.filepath = os.path.join(args.out, name + ".png")
        bpy.ops.render.render(write_still=True)


if __name__ == "__main__":
    main(sys.argv[sys.argv.index("--") + 1:])
