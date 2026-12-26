"""The insides of the trades (plan building-pictures): stables, taverns, smithies, stores, the granary; a scene a
function, SCENES at the end; run by interiors.py."""

import math
import random

from interior_parts import UP, Materials, barrel, beam, bowl, bundle, camera, candle, cauldron, draped, flame, haze, hearth, jug, lathe, light, log, pot, rope, straw_on, strands
from interior_props import *  # noqa: F403
from mathutils import Vector as V


def wide_door(M, x, w, h, y, wood="beam", leaf="board", open_leaves=True):
    """An open gate in the back wall: the day behind it, posts, a lintel, the leaves swung in."""
    sky = flat([(-w, -0.2), (w, -0.2), (w, h + 0.4), (-w, h + 0.4)], (x, y + 0.6, 0), 1.0, M["day"], 0.01)
    sky.visible_shadow = False
    ground = solid(M["sand"], (x - w, y + 0.12, -0.05), (x + w, y + 0.6, 0.015))
    ground.visible_shadow = False
    for s in (-1, 1):
        block(M[wood], (x + s * w / 2, y - 0.16, 0), (x + s * (w / 2 + 0.16), y + 0.16, h + 0.02), 0.015)
        if open_leaves:
            with placed((x + s * (w / 2 + 0.06), y - 0.18, 0), s * 97):
                for k in range(4):
                    a = s * -1 * (0.02 + k * w / 8)
                    block(M[leaf], (min(a, a - s * w / 8 * 0.97), -0.02, 0.05), (max(a, a - s * w / 8 * 0.97), 0.02, h - 0.03), 0.006)
                for z in (0.35, h - 0.4):
                    block(M[wood], (0, 0.02, z - 0.06), (-s * w / 2, 0.06, z + 0.06), 0.006)
    block(M[wood], (x - w / 2 - 0.25, y - 0.18, h), (x + w / 2 + 0.25, y + 0.18, h + 0.2), 0.015)


def door_light(x, w, h, y, sun=14000, sky=55):
    light("SPOT", (x - 1.6, y + 4.0, 3.9), sun, (1.0, 0.88, 0.68), 0.04, (x + 0.1, y - 0.2, 1.0), 0.75)
    light("AREA", (x, y - 0.05, h * 0.55), sky, (0.75, 0.86, 1.0), min(w, h), (x + 0.6, 0, 0.8))


def stable_baltic():
    """Grey-brown logs, a clay floor deep in straw; three small horses in their stalls, a covered wagon by the open gate."""
    random.seed(21)
    M = Materials()
    X, Y, Z = 4.3, 6.9, 2.6
    floor(M)
    straw_on(M["straw"], -X, X, 0.6, Y, 5200)
    log_room(M, X, Y, Z, holes=[(-1.75, 1.05, 2.3, 2.3)], beams_at=(2.3, 4.6), rise=3.0)
    wide_door(M, -1.75, 2.2, 2.15, Y)
    model("decor/village/coach", (-1.72, 5.0, 0), 174, 0.95)
    for i, (coat, h) in enumerate((("horse", 1.72), ("horse_bay", 1.80), ("horse", 1.68))):
        x = 0.35 + 1.3 * i
        stall(M, x - 0.62, x + 0.66, 4.3, Y - 0.15, gate=True)
        animal("horse", coat, (x + 0.02, 5.05, 0.02), (10, -12, 14)[i], h, "idle", (10, 25, 120)[i])
    for i, x in enumerate((-0.25, 1.05, 2.35)):  # harness on the stalls' posts
        if i:
            bridle(M, (x - 0.01, 4.25, 1.72))
    harness(M, (3.45, 3.9, 1.75), 1.0)
    block(M["beam"], (3.38, 3.88, 0), (3.52, 4.02, 2.6), 0.015)
    hay(M, (2.75, 3.0, 0), 0.62, 0.62)
    beam((2.05, 2.95, 0.0), (2.35, 3.35, 1.55), 0.034, 0.034, M["pale"])  # a fork in the heap
    for d in (-0.07, 0, 0.07):
        rope([(2.05 + d * 0.3, 2.95, 0.3), (2.03 + d, 2.92, 0.18), (1.99 + d, 2.88, 0.0)], 0.011, M["pale"])
    bucket(M, (1.55, 3.7, 0), 0.17, 0.3)
    sack(M, (0.35, 4.05, 0), 0.23, 0.5, open_with="grain")
    barrel(M, (-3.55, 5.6, 0), 0.3, 0.8)
    wheel(M, (-3.75, 3.95, 0), 0.48, 62, lean(-10))
    form(M, -3.3, -2.0, 2.75, 3.05, 0.42)
    lantern(M, (0.55, 3.6, 1.78), 2.65, 30)
    door_light(-1.75, 2.2, 2.15, Y)
    fill(110, (0.8, -1.4, 2.3), (1.4, 4.6, 0.7))
    light("AREA", (1.2, 2.6, 2.4), 75, (1.0, 0.80, 0.56), 1.2, (1.7, 5.0, 1.2))
    haze(0.012, (-6, -2.4, -0.1), (6, 8.5, 6))
    camera((-0.1, -0.7, 1.6), (0.1, 4.6, 1.17), 23.5)


def stable_germanic():
    """Lime and dark timber, a swept clay floor (the user, 2026-12-26: never another in a stable); tall dark horses in straight stalls, every harness on its marked peg."""
    random.seed(22)
    M = Materials()
    X, Y, Z = 4.3, 6.9, 2.75
    floor(M)
    straw_on(M["straw"], -0.4, 3.6, 4.4, Y, 1300)
    win = (2.0, 2.18, 1.5, 0.42)
    frame_room(M, X, Y, Z, [win], posts=[-4.2, -3.05, -0.4, 0.62, 3.38, 4.2], bars=(5, 0))
    for a, b in ((-2.98, -0.5),):  # the gate stands before the wall's lime
        solid(M["black"], (a, Y - 0.012, 0), (b, Y + 0.01, 2.25))
        gate = flat([(a, 0), (b, 0), (b, 2.25), (a, 2.25)], (0, Y - 0.02, 0), 1.0, M["day"], 0.004)
        gate.visible_shadow = False
    wide_door(M, -1.74, 2.3, 2.2, Y - 0.05, "frame", "frame")
    model("decor/village/coach", (-1.85, 4.7, 0), 176)
    for i, (coat, h) in enumerate((("horse_dark", 1.98), ("horse_dark", 1.94), ("horse_bay", 1.92))):
        x = 0.35 + 1.32 * i
        stall(M, x - 0.64, x + 0.66, 4.45, Y - 0.1, "frame", "frame")
        animal("horse", coat, (x + 0.02, 5.25, 0.02), (6, -6, 6)[i], h, "idle", (30, 80, 130)[i])
    # the right wall's pegs, a mark over each: one stroke, two, three
    for i, y in enumerate((4.05, 3.45, 2.85)):
        block(M["board"], (X - 0.06, y - 0.27, 1.72), (X - 0.03, y + 0.27, 1.96), 0.005)
        for k in range(i + 1):
            block(M["chalk"], (X - 0.068, y - 0.02 + (k - i / 2) * 0.09 - 0.012, 1.77), (X - 0.058, y - 0.02 + (k - i / 2) * 0.09 + 0.012, 1.91), 0.002)
        with placed((X - 0.02, y, 1.62), 90):
            beam((0, 0, 0), (0, -0.16, 0.04), 0.03, 0.03, M["frame"])
        with placed((X - 0.02, y, 1.62), 90):
            harness(M, (0, 0, 0), 0.8)
    # before the stalls: a stool, pails in a row, a broom, a corn chest
    for i in range(3):
        bucket(M, (0.62 + 0.42 * i, 4.05, 0), 0.15, 0.28, "water" if i != 1 else "grain")
    chest(M, (2.72, 4.0, 0), 1.0, 0.5, 0.6)
    beam((-0.42, 4.4, 0.02), (-0.40, 4.52, 1.5), 0.032, 0.032, M["pale"])
    strands("broom", [(V((-0.42, 4.41, 0.38)), V((-0.42 + random.gauss(0, 0.075), 4.38 + random.gauss(0, 0.05), 0.01))) for _ in range(170)], M["herb_dry"], 0.0028)
    lantern(M, (0.5, 3.4, 1.95), 2.75, 34)
    day(win, Y, 5000, 10)
    door_light(-1.74, 2.3, 2.2, Y - 0.1, 15000, 60)
    light("AREA", (1.2, 2.6, 2.4), 105, (1.0, 0.86, 0.66), 1.2, (1.7, 5.2, 1.2))
    fill(170, (0.8, -1.4, 2.3), (1.2, 4.6, 0.7))
    haze(0.008, (-6, -2.4, -0.1), (6, 8.5, 6))
    camera((-0.1, -0.7, 1.6), (0.1, 4.6, 1.17), 23.5)


def stable_slavic():
    """Yellow logs; a wagon with a red shaft bow and bells, furs in it, horses in painted stalls, tubs of fish and wax."""
    random.seed(23)
    M = Materials()
    X, Y, Z = 4.3, 6.9, 2.6
    floor(M)
    straw_on(M["straw"], -X, X, 0.6, Y, 5200)
    log_room(M, X, Y, Z, wood="log_gold", gap="flax", r=0.14, roof="board_gold", beams="board_gold", beams_at=(2.3, 4.6), rise=3.0, holes=[(1.95, 1.05, 2.3, 2.3)])
    wide_door(M, 1.95, 2.2, 2.15, Y, "board_gold", "board_gold")
    x = 1.95  # the gate's painted head
    pts = [(-1.35, 0.0)]
    for k in range(18):
        a = -1.35 + 2.7 * k / 18
        pts += [(a, -0.03), (a + 0.075, -0.12), (a + 0.15, -0.03)]
    flat([*pts, (1.35, 0), (1.35, 0.1), (0.0, 0.34), (-1.35, 0.1)], (x, Y - 0.2, 2.3), 1.0, M["red"], 0.03)
    flower_painted(M, (x, Y - 0.235, 2.43), 0.08, stem=False, col="chalk")
    model("decor/village/coach_bow", (2.55, 5.05, 0.02), -58, 0.95)  # harnessed, ready for the road
    animal("horse_harnessed", "horse_bay", (2.55 - 2.75 * math.sin(math.radians(58)), 5.05 - 2.75 * math.cos(math.radians(58)), 0.03), -58, 1.78, "idle", 15)
    for i, (coat, h) in enumerate((("horse", 1.72), ("horse_dark", 1.76))):
        x = -3.0 + 1.36 * i
        stall(M, x - 0.64, x + 0.66, 4.75, Y - 0.15, "board_gold", "board_gold")
        animal("horse", coat, (x + 0.02, 5.5, 0.03), (-6, 8)[i], h, "idle", (20, 70)[i])
        flat(disc(0.075, 18), (x - 0.64, 4.68, 1.62), 1.0, M["red"], 0.012)
        flat(disc(0.04, 14), (x - 0.64, 4.667, 1.62), 1.0, M["ochre"], 0.01)
    # tubs of salted fish, cakes of wax by the wall; furs on the rail
    tub(M, (3.35, 5.3, 0.03), 0.3, 0.45, None)
    for k in range(16):  # fish in the tub
        a = 0.4 * k
        lathe([(0.001, 0), (0.03, 0.06), (0.032, 0.12), (0.012, 0.23), (0.001, 0.25)], (3.35 + 0.13 * math.cos(a), 5.3 + 0.13 * math.sin(a), 0.30 + 0.01 * (k % 3)), M["fish"], k=14, tilt=lean(25 * math.cos(a), "Y"))
    fish_string(M, 2.6, 4.45, 2.45, 7, 0.3, 0.09)
    fur_throw(M, [(-3.3, 4.62, 0.98), (-2.7, 4.62, 0.98), (-2.7, 4.78, 0.98), (-3.3, 4.78, 0.98)], "fur_brown", 1500)
    bucket(M, (-1.6, 4.2, 0.03), 0.16, 0.28)
    hay(M, (-2.75, 3.7, 0.03), 0.55, 0.5)
    lantern(M, (-1.65, 3.9, 1.95), 2.65, 34)
    door_light(1.95, 2.2, 2.15, Y)
    light("AREA", (-0.9, 1.6, 2.5), 60, (1.0, 0.86, 0.66), 1.2, (0.3, 4.0, 1.0))
    fill(95, (0.0, -1.4, 2.3), (0.2, 4.6, 0.7))
    haze(0.010, (-6, -2.4, -0.1), (6, 8.5, 6))
    camera((-0.1, -0.7, 1.6), (0.1, 4.6, 1.17), 23.5)


# ---------------------------------------------------------------- the taverns


def cask(M, at, r=0.36, long=0.8, tap=True, turn=0.0):
    """A barrel on its side, its head to the camera, a tap in it."""
    x, y, z = at
    with placed((x, y, z), turn, lean(90)):
        barrel(M, (0, 0, 0), r, long)
    if tap:
        with placed((x, y, z), turn):
            log((0, -long - 0.01, -r * 0.55), (0, -long - 0.14, -r * 0.55), 0.017, M["pale"])
            beam((0, -long - 0.10, -r * 0.55), (0, -long - 0.10, -r * 0.55 + 0.09), 0.014, 0.03, M["pale"], bevel=0.004)


def cask_rack(M, xs, y, r=0.36, long=0.8, wood="beam", upper=()):
    """Casks lying on two sleepers, more in the hollows above."""
    x0, x1 = min(xs) - r, max(xs) + r
    for yy in (y - long * 0.22, y - long * 0.78):
        block(M[wood], (x0, yy - 0.06, 0), (x1, yy + 0.06, 0.24), 0.012)
    for x in xs:
        cask(M, (x, y, 0.22 + r), r, long)
    for x in upper:
        cask(M, (x, y, 0.22 + r + r * 1.72), r, long, False)


def supper(M, x, y, z, seed=0, things=("mug", "bowl", "loaf", "jug", "mug", "plate"), across=0.22, along=0.5, wood="board"):
    """Mugs, bowls and bread down a table along y."""
    rnd = random.Random(seed)
    for i, t in enumerate(things):
        at = (x + (across if i % 2 else -across) * rnd.uniform(0.5, 1.0), y + along * i, z)
        if t == "mug":
            mug(M, at, 0.05, 0.13, wood, rnd.uniform(-1, 1))
        elif t == "bowl":
            bowl(at, 0.1, 0.07, M["pale"], M["bread"])
        elif t == "loaf":
            loaf(M, at, 0.13, 1.2, rnd.uniform(0, 90))
        elif t == "jug":
            jug(at, 0.08, 0.24, M["clay"], rnd.uniform(3, 6))
        elif t == "plate":
            plate(M, at, 0.12, "pale")
            cheese(M, (at[0], at[1], z + 0.02), 0.06, 0.06)
        elif t == "candle":
            candle(M, at)


def tavern_baltic():
    """The karčema: low smoked beams, a long table and its benches, a clay hearth in the middle, beer casks, dried fish."""
    random.seed(31)
    M = Materials()
    X, Y, Z = 3.9, 6.2, 2.3
    floor(M)
    straw_on(M["straw"], -X, X, 0.6, Y, 1800)
    win = (-2.35, 1.5, 0.62, 0.5)
    log_room(M, X, Y, Z, [win], beams_at=(1.75, 3.1, 4.45, 5.6), rise=2.6)
    cask_rack(M, (0.62, 1.44, 2.26), Y - 0.15, 0.38, 0.85, upper=(1.03, 1.85))
    # the long table into the room, its benches rubbed pale
    long_table(M, -1.75, -0.85, 2.55, 5.3, 0.77)
    form(M, -2.25, -1.93, 2.5, 5.3, 0.45, "pale")
    form(M, -0.68, -0.36, 2.7, 5.2, 0.45, "pale")
    supper(M, -1.3, 2.85, 0.775, 4, ("mug", "loaf", "mug", "bowl", "jug", "mug"), 0.24, 0.42)
    candle(M, (-1.28, 3.62, 0.775))
    # the hearth and what hangs over it
    hx, hy = 1.15, 3.75
    hearth(M, (hx, hy), 0.5)
    cauldron(M, (hx, hy, 0.74), 0.24, Z)
    fish_string(M, 0.42, 3.0, Z - 0.04, 8, 0.27, 0.085)
    fish_string(M, 1.55, 3.0, Z - 0.04, 7, 0.25, 0.085)
    for x in (-0.55, -0.2, 0.13):
        sausage(M, x, 3.02, Z - 0.03, 0.10)
    ham(M, 2.45, 4.4, Z - 0.15, 1.0)
    ham(M, 2.8, 4.42, Z - 0.13, 0.9)
    # by the right wall a table of mugs, a stool at the fire
    long_table(M, 2.55, 3.25, 3.1, 4.5, 0.77)
    for i in range(7):
        mug(M, (2.68 + 0.19 * (i % 3), 3.3 + 0.24 * (i // 3) + 0.04 * (i % 2), 0.775), 0.05, 0.13, random.choice(("board", "pale", "clay")), 2.6)
    jug((2.8, 4.1, 0.775), 0.11, 0.3, M["clay_dark"], 3.4)
    stool(M, (0.25, 2.95), 0.44)
    stool(M, (1.95, 3.0), 0.44)
    # the left: cloaks on pegs, an elk's horns over them
    xs = pegs(M, -1.75, -0.45, Y - 0.13, 1.75, 4)
    cloak(M, (xs[0], Y - 0.2, 1.74), "cloth_grey", 0.42, 1.0)
    cloak(M, (xs[2], Y - 0.2, 1.74), "cloth_green", 0.42, 0.95)
    fire_light((hx, hy - 0.05, 0.62), 100)
    fire_light((hx - 0.05, hy - 0.5, 0.75), 42, 0.2)
    day(win, Y, 7000, 14)
    fill(70)
    haze(0.013)
    camera((-0.15, -0.6, 1.56), (0.10, 3.9, 1.13), 23.5)


def crossed_keys(M, at, size, mat="brass"):
    x, y, z = at
    for s in (-1, 1):
        with placed((x, y - (0.02 if s > 0 else 0.0), z), 0, lean(s * 42, "Y"), size):
            log((0, 0, -0.5), (0, 0, 0.32), 0.035, M[mat])
            ring((0, 0, 0.44), 0.12, 0.034, M[mat], (0, 1, 0))
            for dz in (-0.47, -0.33):
                block(M[mat], (0, -0.02, dz), (s * -0.17, 0.02, dz + 0.08), 0.006)
            ring((0, 0, 0.29), 0.045, 0.016, M[mat])


def tavern_germanic():
    """The Crossed Keys: lime and dark timber, tables in two straight rows, a stair to the beds, a slate by the cask."""
    random.seed(32)
    M = Materials()
    X, Y, Z = 3.9, 6.2, 2.55
    floor(M, "tiles")
    win = (-2.2, 1.68, 0.95, 0.8)
    frame_room(M, X, Y, Z, [win], posts=[-3.81, -2.78, -1.62, -0.4, 0.75, 2.05, 3.81], bars=(3, 3))
    for x0, x1 in ((-1.75, -1.05), (0.95, 1.65)):  # the two rows
        for y0, y1 in ((2.5, 3.75), (4.15, 5.3)):
            long_table(M, x0, x1, y0, y1, 0.76, "scrubbed", "frame")
            form(M, x0 - 0.42, x0 - 0.14, y0, y1, 0.45, "scrubbed", "frame")
            form(M, x1 + 0.14, x1 + 0.42, y0, y1, 0.45, "scrubbed", "frame")
            for i in range(2):
                for s in (-1, 1):
                    y = y0 + (y1 - y0) * (0.28 + 0.44 * i)
                    plate(M, ((x0 + x1) / 2 + s * 0.2, y, 0.762), 0.105)
                    mug(M, ((x0 + x1) / 2 + s * 0.2 + 0.02, y + 0.2, 0.762), 0.043, 0.13, "pewter", 0.3)
            candle(M, ((x0 + x1) / 2, (y0 + y1) / 2 - 0.05, 0.762), 0.18)
    # the bar at the back: a cask on its trestle, the slate, mugs in a row
    counter(M, -1.32, 0.62, Y - 0.85, 0.5, 1.0, "frame", "scrubbed")
    block(M["frame"], (-0.05, Y - 0.98, 1.0), (0.52, Y - 0.62, 1.07), 0.01)
    cask(M, (0.24, Y - 0.45, 1.34), 0.27, 0.62)
    for i in range(6):
        mug(M, (-1.2 + 0.15 * i, Y - 0.98, 1.0), 0.045, 0.13, "pewter", 0.4)
    jug((-0.3, Y - 0.85, 1.0), 0.08, 0.26, M["glaze_white"], 3.6)
    block(M["frame"], (0.92, Y - 0.10, 1.32), (1.72, Y - 0.05, 2.02), 0.008)
    block(M["slate"], (0.97, Y - 0.115, 1.37), (1.67, Y - 0.09, 1.97), 0.003)
    for r in range(3):  # tallies, four strokes and one across
        for g in range((3, 2, 1)[r]):
            u, v = 1.05 + 0.2 * g, 1.80 - 0.17 * r
            for k in range(4):
                block(M["chalk"], (u + 0.03 * k, Y - 0.122, v - 0.05), (u + 0.03 * k + 0.009, Y - 0.114, v + 0.05), 0.001)
            beam((u - 0.015, Y - 0.121, v - 0.03), (u + 0.115, Y - 0.121, v + 0.03), 0.007, 0.009, M["chalk"], bevel=0.001)
    block(M["frame"], (-0.95, Y - 0.12, 1.42), (-0.05, Y - 0.06, 2.12), 0.012)
    block(M["green"], (-0.90, Y - 0.135, 1.47), (-0.10, Y - 0.11, 2.07), 0.004)
    crossed_keys(M, (-0.5, Y - 0.16, 1.78), 0.62)
    stairs(M, 1.95, Y - 0.55, 3.95, Y - 0.55, 2.2, 9, "frame", 0.85)
    for i, x in enumerate((-2.15, -1.88, 1.95, 2.22)):
        for k in range(9):
            lathe([(0.001, 0), (0.03, 0.008), (0.042, 0.035), (0.03, 0.06), (0.005, 0.075)], (x + 0.035 * math.cos(2.1 * k), 3.75 + 0.035 * math.sin(2.1 * k), Z - 0.30 - 0.042 * k), M["onion"], k=16)
        rope([(x, 3.75, Z - 0.1), (x + 0.004, 3.75, Z - 0.3), (x, 3.75, Z - 0.66)], 0.008, M["straw"])
    chandelier(M, (-0.05, 4.4, 1.78), 0.42, Z - 0.1, 8, "iron", 85)
    day(win, Y, 9000, 30)
    fill(110)
    light("POINT", (2.6, 3.6, 2.0), 30, WARM, 0.3)
    haze(0.007)
    camera((-0.05, -0.6, 1.62), (0.0, 3.9, 1.13), 23.5)


def tavern_slavic():
    """Yellow logs, a green-tiled stove as big as a cart with a bed on it, long benches, black bread, a tub of kvass."""
    random.seed(33)
    M = Materials()
    X, Y, Z = 3.9, 6.1, 2.6
    plank_floor(M, X, Y, "board_gold", 0.3)
    wins = [(-2.35, 1.55, 0.6, 0.62), (-0.75, 1.55, 0.6, 0.62)]
    izba_room(M, X, Y, Z, wins)
    tile_stove(M, 0.75, 2.95, 4.35, Y - 0.1, 1.85, 0.22)
    block(M["cloth_white"], (0.9, 4.55, 1.87), (1.35, 5.1, 2.02), 0.06)  # the boatmen's bed
    draped("blanket", [(1.3, 4.2, 1.90), (2.75, 4.2, 1.90), (2.75, 5.6, 1.96), (1.3, 5.6, 1.96)], M["cloth_red"], folds=0.05)
    draped("blanket", [(1.45, 4.18, 1.38), (2.6, 4.18, 1.46), (2.65, 4.24, 1.915), (1.4, 4.24, 1.915)], M["cloth_red"], folds=0.03)
    solid(M["white"], (2.25, 5.2, 1.85), (2.85, 5.8, 3.0))
    # the long table under the windows
    long_table(M, -2.5, -0.35, 3.75, 4.55, 0.78, "board_gold", "board_gold")
    form(M, -2.6, -0.25, 3.25, 3.55, 0.46, "board_gold", "board_gold")
    form(M, -3.6, 0.45, Y - 0.6, Y - 0.17, 0.46, "board_gold", "board_gold")
    draped("cloth", [(-2.3, 3.98, 0.785), (-0.55, 3.98, 0.785), (-0.55, 4.32, 0.785), (-2.3, 4.32, 0.785)], M["towel"], folds=0.006)
    for x, y in ((-2.05, 4.12), (-1.45, 4.2)):
        loaf(M, (x, y, 0.79), 0.15, 1.15, 20)
    for x, y in ((-2.25, 3.92), (-1.7, 3.88), (-0.95, 3.9), (-0.55, 4.05), (-1.1, 4.38), (-1.8, 4.42)):
        mug(M, (x, y, 0.785), 0.05, 0.12, "pale", random.uniform(-1, 1))
    bowl((-0.75, 4.2, 0.79), 0.13, 0.09, M["red"], M["grain"])
    candle(M, (-1.1, 4.14, 0.79), 0.2)
    # the tub of kvass with its ladle
    tub(M, (0.15, 3.0, 0.03), 0.36, 0.62, "glass_brown", "board_gold")
    with placed((0.02, 2.86, 0.62), 25, lean(-12, "Y")):
        bowl((0, 0, -0.04), 0.09, 0.07, M["red"])
        rope([(0.07, 0, 0.02), (0.2, 0, 0.07), (0.34, 0, 0.16), (0.40, 0, 0.13)], 0.013, M["red"])
    cask(M, (3.4, 5.2, 0.6), 0.34, 0.75)
    block(M["board_gold"], (3.05, 4.5, 0.0), (3.75, 5.15, 0.25), 0.01)
    for x in (-3.15, -1.55):  # painted plates and a towel between the windows
        plate(M, (x, Y - 0.2, 1.75), 0.15, "red", lean(82))
        plate(M, (x, Y - 0.215, 1.75), 0.09, "ochre", lean(82))
    fish_string(M, -0.05, 4.0, Z - 0.22, 5, 0.3, 0.1)
    fire_light((1.5, 3.3, 1.2), 45, 0.3)
    for w in wins:
        day(w, Y, 7000, 22)
    fill(120, (-1.0, -1.2, 2.3), (0.6, 4.6, 1.0))
    light("POINT", (-1.1, 3.0, 2.2), 26, WARM, 0.25)
    haze(0.007)
    camera((-0.15, -0.6, 1.6), (0.05, 3.9, 1.16), 23.5)


# ---------------------------------------------------------------- the smithies


def smithy_baltic():
    """A log smithy: a forge of field stones under a clay hood, bellows, two anvils, blades and spear heads in rows."""
    random.seed(41)
    M = Materials()
    X, Y, Z = 3.8, 6.0, 2.5
    floor(M)
    win = (2.45, 1.55, 0.62, 0.52)
    log_room(M, X, Y, Z, [win], wood="log", beams_at=(1.75, 3.35, 4.95), rise=2.7)
    forge(M, -0.55, Y - 0.75, 1.45, 1.0, 0.82, "clay_dark", "clay", 2.6, True, 110)
    bellows(M, (-2.05, Y - 0.75, 0.86), 0, 1.0)
    anvil(M, (0.78, 3.75, 0), 12, 1.15)
    beam((0.62, 3.72, 0.93), (1.18, 3.80, 0.93), 0.03, 0.02, M["hot"], bevel=0.004)  # the iron on it, hot
    hammer(M, (0.52, 3.62, 0.93), 160)
    anvil(M, (2.35, 4.55, 0), -20, 1.0)
    # blades in a row along the wall, tools by the forge
    xs = pegs(M, 0.85, 2.0, Y - 0.13, 2.02, 5)
    for x in xs:
        sword(M, (x, Y - 0.24, 1.98), random.uniform(0.85, 1.0))
    xs = pegs(M, -1.95, -1.35, Y - 0.13, 1.95, 3)
    hung_tools(M, xs, Y - 0.1, 1.95)
    long_table(M, 1.35, 3.35, 5.05, 5.55, 0.8)  # spear heads on a plank
    for i in range(9):
        spear(M, (1.5 + 0.2 * i, 5.12, 0.83), (1.5 + 0.2 * i, 5.46, 0.835), 0.012, "iron", 0.27)
    round_shield(M, (3.1, Y - 0.24, 1.85), 0.34, "red", "rays")
    tub(M, (-0.25, 3.15, 0), 0.33, 0.46)
    for i in range(3):
        spear(M, (3.35 + 0.09 * i, 4.7 + 0.1 * i, 0), (3.55 + 0.04 * i, 5.3 + 0.12 * i, 2.15), 0.016)
    mail_stand(M, (3.0, 3.75, 0), "plate", -25)
    basket(M, (-1.65, 3.7, 0), 0.3, 0.32)
    for i in range(26):  # charcoal
        a, q = i * 2.4, 0.05 * math.sqrt(i)
        stone((-1.65 + q * math.cos(a), 3.7 + q * math.sin(a), 0.32 + 0.004 * (26 - i)), (0.055, 0.045, 0.04), M["black"])
    log((-2.7, 3.7, 0.12), (-2.0, 4.2, 0.12), 0.1, M["log"])
    day(win, Y, 8000, 18, from_x=0.9)
    light("POINT", (0.9, 3.3, 1.7), 14, FIRE, 0.25)
    fill(80, (0.6, -1.3, 2.3), (0.8, 3.8, 0.7))
    haze(0.013)
    camera((-0.1, -0.55, 1.58), (0.10, 3.9, 1.13), 23.5)


def smithy_germanic():
    """The armoury: a brick forge, helms on pegs by their size, plates and mail on stands, a steel bow clamped on the bench."""
    random.seed(42)
    M = Materials()
    X, Y, Z = 3.9, 6.1, 2.75
    floor(M, "tiles")
    win = (-2.55, 1.75, 0.8, 0.85)
    frame_room(M, X, Y, Z, [win], posts=[-3.81, -3.12, -1.95, -0.15, 1.2, 2.55, 3.81], bars=(3, 3))
    forge(M, -1.05, Y - 0.62, 1.4, 1.0, 0.82, "brick", "brick", 2.8, False, 100)
    # helms by their size, from the smallest
    xs = pegs(M, 0.0, 3.4, Y - 0.02, 2.05, 6, "frame")
    for i, x in enumerate(xs):
        helm(M, (x, Y - 0.2, 1.93), 0.095 + 0.013 * i, "kettle" if i % 2 else "pot")
    block(M["frame"], (0.0, Y - 0.34, 1.33), (3.4, Y - 0.04, 1.38), 0.008)
    for i in range(6):  # breastplates under them
        lathe([(0.12, 0), (0.15, 0.08), (0.165, 0.2), (0.15, 0.29), (0.08, 0.33), (0.07, 0.33), (0.14, 0.2), (0.11, 0)], (xs[i], Y - 0.2, 1.385), M["steel"], k=28)
    for i, (x, kind) in enumerate(((1.35, "plate"), (2.15, "mail"), (2.95, "plate"))):
        mail_stand(M, (x, 4.85, 0), kind, -8 - 6 * i)
    heater(M, (0.55, Y - 0.2, 0.75), 0.62, "chalk", "ink", lean(-10))
    anvil(M, (0.05, 3.85, 0), 8, 1.15)
    hammer(M, (-0.1, 3.8, 0.93), 150)
    # the bench with the steel bow in its clamp
    long_table(M, 0.95, 2.55, 2.75, 3.3, 0.8, "scrubbed", "frame")
    with placed((1.7, 3.0, 0.90), 12):
        block(M["frame"], (-0.045, -0.24, -0.045), (0.045, 0.3, 0.03), 0.01)
        rope([(-0.56, -0.02, 0.0), (-0.32, 0.16, 0.0), (0, 0.24, 0.0), (0.32, 0.16, 0.0), (0.56, -0.02, 0.0)], 0.019, M["steel"])
        block(M["iron"], (-0.08, 0.02, -0.09), (-0.05, 0.1, 0.07), 0.004)
        block(M["iron"], (0.05, 0.02, -0.09), (0.08, 0.1, 0.07), 0.004)
        block(M["iron"], (-0.08, 0.02, 0.05), (0.08, 0.1, 0.07), 0.004)
    tongs(M, 2.3, 2.95, 0.83, 0.01)
    for i in range(4):
        hammer(M, (2.12 + 0.09 * i, 2.9, 0.825), 80 + 5 * i, None, 0.7)
    for i in range(6):  # staves of yew dry over the forge
        rope([(-1.95, Y - 0.95 + 0.07 * i, 2.36), (-1.05, Y - 0.95 + 0.07 * i, 2.39 + 0.01 * (i % 2)), (-0.15, Y - 0.95 + 0.07 * i, 2.36)], 0.017, M["pale"])
    tub(M, (-1.85, 3.9, 0), 0.32, 0.46)
    xs = pegs(M, -2.02, -1.8, Y - 0.02, 1.95, 1, "frame")
    tongs(M, xs[0], Y - 0.15, 1.95)
    day(win, Y, 9000, 26)
    fill(120, (1.0, -1.3, 2.3), (1.2, 4.2, 1.0), (1.0, 0.88, 0.72))
    light("POINT", (1.9, 3.4, 2.35), 45, WARM, 0.3)
    haze(0.008)
    camera((-0.05, -0.55, 1.62), (0.10, 3.9, 1.16), 23.5)


def smithy_slavic():
    """Kuzma's forge: yellow logs sooted by the fire, a whitewashed forge in the middle, axes hung by their beards, a bear spear."""
    random.seed(43)
    M = Materials()
    X, Y, Z = 3.8, 6.0, 2.6
    floor(M, "earth")
    wins = [(-2.45, 1.6, 0.58, 0.58)]
    log_room(M, X, Y, Z, wins, "log_gold", "flax", 0.14, "board_gold", roof="board_gold", beams="board_gold", rise=2.7)
    carved_trim(M, wins[0], Y - 0.2)
    forge(M, 0.35, Y - 0.72, 1.5, 1.0, 0.84, "white", "white", 2.7, False, 120)
    flower_painted(M, (-0.18, Y - 1.225, 0.5), 0.1, stem=False)
    flower_painted(M, (0.88, Y - 1.225, 0.5), 0.1, stem=False)
    bellows(M, (-1.25, Y - 0.72, 0.88), 0, 1.0)
    # axes along the logs, by their beards
    for row, z in ((0, 2.12), (1, 1.42)):
        for i in range(4 - row):
            x = 1.5 + 0.5 * i + 0.2 * row
            beam((x - 0.11, Y - 0.12, z - 0.10), (x - 0.11, Y - 0.22, z - 0.08), 0.02, 0.02, M["beam"], bevel=0.004)
            axe(M, (x, Y - 0.2, z), 0.55, 0, None, 1.0, "pale")
    for i in range(3):
        beam((-1.55 + 0.42 * i, Y - 0.12, 2.0), (-1.55 + 0.42 * i, Y - 0.22, 2.02), 0.02, 0.02, M["beam"], bevel=0.004)
        axe(M, (-1.44 + 0.42 * i, Y - 0.2, 2.1), 0.5, 0, None, 0.9, "pale")
    spear(M, (3.2, 4.9, 0), (3.55, 5.6, 2.3), 0.022, "board", 0.42)  # the bear spear, its bar
    beam((3.37, 5.33, 1.62), (3.58, 5.18, 1.62), 0.03, 0.03, M["iron"])
    anvil(M, (0.75, 3.7, 0), 10, 1.15)
    beam((0.55, 3.68, 0.93), (1.1, 3.76, 0.93), 0.05, 0.022, M["hot"], bevel=0.004)
    hammer(M, (0.95, 3.62, 0.97), 35)
    tub(M, (-0.55, 3.45, 0), 0.33, 0.46, "water", "board_gold")
    long_table(M, 1.85, 3.3, 4.3, 4.85, 0.78, "board_gold", "board_gold")
    for i in range(5):  # horseshoes and heads on the bench
        a = [(0.055 * math.cos(t), 0.075 * math.sin(t)) for t in (math.pi * (-0.32 + 1.64 * k / 8) for k in range(9))]
        rope([(2.0 + 0.18 * i + u, 4.45 + v, 0.80) for u, v in a], 0.011, M["iron"])
    helm(M, (2.98, 4.6, 0.86), 0.125)
    long_shield(M, (2.6, 4.2, 0.58), 0.52, "red", lean(-14))
    basket(M, (-1.75, 3.9, 0), 0.3, 0.32)
    for i in range(26):
        a, q = i * 2.4, 0.05 * math.sqrt(i)
        stone((-1.75 + q * math.cos(a), 3.9 + q * math.sin(a), 0.32 + 0.004 * (26 - i)), (0.055, 0.045, 0.04), M["black"])
    for _ in range(260):  # scale on the floor
        x, y = random.gauss(0.75, 0.7), random.gauss(3.7, 0.6)
        ball((x, y, 0.004), (random.uniform(0.006, 0.02), random.uniform(0.006, 0.02), 0.004), M["black"], 7)
    day(wins[0], Y, 8000, 20)
    light("POINT", (0.8, 3.2, 1.7), 14, FIRE, 0.25)
    fill(95, (0.6, -1.3, 2.3), (0.8, 3.8, 0.7))
    haze(0.011)
    camera((-0.1, -0.55, 1.58), (0.10, 3.9, 1.16), 23.5)


# ---------------------------------------------------------------- the stores


def store_baltic():
    """The market house: a plank counter with a stone-weight balance, sacks, bottles, cloaks and belts on every shelf and peg."""
    random.seed(51)
    M = Materials()
    X, Y, Z = 3.7, 5.8, 2.45
    plank_floor(M, X, Y, "board", 0.3)
    win = (-2.25, 1.62, 0.7, 0.6)
    log_room(M, X, Y, Z, [win], beams_at=(1.75, 3.35, 4.95), rise=2.7)
    for z, kinds in ((0.75, ("pot", "crock", "basket", "bowls")), (1.22, ("bottle", "jug", "pot", "box")), (1.69, ("cloth", "box", "bottle", "candles")), (2.12, ("basket", "pot", "jug"))):
        bracket_shelf(M, -0.1, 3.3, Y - 0.12, z, 0.32)
        wares(M, 0.0, 3.2, Y - 0.28, z + 0.022, kinds, 0.25)
    xs = pegs(M, -1.65, -0.2, Y - 0.13, 2.02, 4)
    for x, c in zip(xs, ("cloth_red", "cloth_grey", "cloth_green", "cloth_ochre")):
        cloak(M, (x, Y - 0.2, 2.0), c, 0.40, 1.2)
    # the counter, its balance and wares
    counter(M, -0.55, 2.35, 3.75, 0.62, 0.92)
    scales(M, (0.25, 3.75, 0.92), 0.5, 0.25, "copper")
    for i, s in enumerate((0.055, 0.045, 0.035, 0.027)):
        stone((0.70 + 0.12 * i, 3.62, 0.92 + s * 0.7), (s, s, s * 0.8), M["stone"])
    for i in range(3):
        rope([(1.25 + 0.17 * i + 0.06 * math.cos(t), 3.7 + 0.06 * math.sin(t), 0.94 + 0.005 * t) for t in (0.7 * k for k in range(16))], 0.013, M[("leather", "cloth_red", "leather_dark")[i]])
    for i in range(9):  # amber
        ball((1.83 + 0.055 * (i % 3), 3.62 + 0.06 * (i // 3), 0.935), (0.022, 0.018, 0.015), M["amber"], 12)
    bowl((2.12, 3.75, 0.92), 0.11, 0.08, M["pale"], M["grain"])
    jug((-0.3, 3.8, 0.92), 0.09, 0.27, M["clay"], 3.7)
    for x, y, o in ((-1.15, 4.0, "grain"), (-1.7, 4.35, None), (-1.25, 4.6, None), (2.85, 3.5, "onion"), (3.05, 4.1, None)):
        sack(M, (x, y, 0), 0.27, 0.6, open_with=o)
    barrel(M, (-2.35, 4.9, 0), 0.32, 0.85)
    barrel(M, (-2.95, 4.5, 0), 0.32, 0.85)
    crate(M, (0.2, 3.1, 0), 0.5, 0.4, 0.34, 12)
    for i in range(3):
        sausage(M, 0.5 + 0.32 * i, 3.24, Z - 0.05, 0.1)
    for i, x in enumerate((1.62, 1.95, 2.28)):  # woven belts over the beam, both ends hanging
        m, n = (("cloth_red", "chalk"), ("cloth_green", "ochre"), ("cloth_white", "red"))[i]
        for dx, ln in ((-0.035, 0.62), (0.035, 0.50)):
            flat([(-0.03, 0), (0.03, 0), (0.03, ln), (-0.03, ln)], (x + dx, 3.215, Z - ln + 0.05), 1.0, M[m], 0.006)
            for k in range(int(ln / 0.07)):
                flat([(-0.018, 0.0), (0, -0.02), (0.018, 0.0), (0, 0.02)], (x + dx, 3.211, Z - ln + 0.10 + 0.07 * k), 1.0, M[n], 0.003)
            strands("fringe", [(V((x + dx + 0.006 * q, 3.215, Z - ln + 0.05)), V((x + dx + 0.007 * q, 3.21, Z - ln - 0.01))) for q in range(-4, 5)], M[m], 0.0018)
    bundle((-0.35, 3.24, Z - 0.05), 0.4, 0.11, M["herb_dry"], M["yarrow"], M["wool"])
    lantern(M, (0.75, 3.5, 1.82), Z, 40)
    day(win, Y, 9000, 26)
    fill(105, (0.6, -1.2, 2.3), (0.7, 4.0, 0.9))
    light("POINT", (1.6, 4.6, 1.6), 22, WARM, 0.3)
    haze(0.009)
    camera((-0.1, -0.55, 1.6), (0.10, 3.9, 1.15), 23.5)


def store_germanic():
    """The trading house: shelves to the rafters in straight rows, steel and cloth from the west, a brass balance, sacks in ranks."""
    random.seed(52)
    M = Materials()
    X, Y, Z = 3.8, 5.9, 2.75
    plank_floor(M, X, Y, "scrubbed", 0.26)
    win = (-2.75, 1.75, 0.85, 0.95)
    frame_room(M, X, Y, Z, [win], posts=[-3.71, -3.3, -2.15, 0.6, 3.71], bars=(3, 4))
    rows = (("box", "crock"), ("cloth",), ("bolt",), ("cloth",), ("bottle",), ("box",))
    for x0, x1 in ((-2.0, -0.1), (-0.1, 1.8), (1.8, 3.7)):
        zs = case(M, x0, x1, Y - 0.02, Z - 0.12, 6, 0.42, "frame")
        for k, z in enumerate(zs):
            if x0 > 1 and k in (2, 3):
                continue
            wares(M, x0 + 0.08, x1 - 0.08, Y - 0.24, z, rows[k], 0.29, 0.0)
            for i in range(6):  # a chalk mark under each
                u = x0 + 0.08 + (x1 - x0 - 0.16) * (i + 0.5) / 6
                block(M["chalk"], (u - 0.03, Y - 0.425, z - 0.026), (u + 0.03, Y - 0.415, z - 0.008), 0.001)
    for i in range(5):  # steel among the shelves: helms and blades
        helm(M, (2.03 + 0.36 * i, Y - 0.24, 0.12 + (Z - 0.24) / 6 * 3 + 0.02), 0.1, "kettle")
    for i in range(7):
        with placed((1.98 + 0.25 * i, Y - 0.38, 0.12 + (Z - 0.24) / 6 * 2 + 0.30), 0, lean(0)):
            sword(M, (0, 0, 0), 0.40, hilt="brass")
    counter(M, -1.45, 2.05, 3.8, 0.62, 0.95, "frame", "scrubbed")
    scales(M, (0.3, 3.8, 0.95), 0.56, 0.28, "brass")
    for i in range(6):  # its weights, in a row
        r = 0.034 - 0.004 * i
        lathe([(0.001, 0), (r, 0), (r, r * 1.6), (r * 0.4, r * 1.7), (r * 0.5, r * 2.2), (0.001, r * 2.3)], (0.74 + 0.085 * i, 3.65, 0.95), M["brass"], k=20)
    for i, c in enumerate(("cloth_red", "cloth_blue", "cloth_grey")):
        bolt(M, (1.6, 3.62 + 0.17 * i, 0.95), c, 0.62, 0.075)
    surface(lambda u, v: V((1.30 + 0.5 * u, 3.54 - 0.03 * v - 0.004, 0.97 - 0.4 * v + 0.0 * u)), 8, 8, M["cloth_red"], 0.005)
    open_book(M, (-0.85, 3.72, 0.95), 0.46, 0.32, -6)
    bottle((-0.45, 3.85, 0.95), 0.03, 0.08, M["ink"])
    for i in range(4):  # sacks in ranks
        sack(M, (2.5 + 0.02 * i, 4.55 - 0.52 * i + 0.3, 0.02), 0.25, 0.58, open_with="grain" if i == 2 else None)
        sack(M, (3.12, 4.55 - 0.52 * i + 0.3, 0.02), 0.25, 0.58)
    for i in range(3):
        chest(M, (-2.5, 4.9 - 0.0 * i, 0.02 + 0.42 * i), 0.8 - 0.08 * i, 0.5, 0.40, 0, "frame", "iron")
    beam((-2.05, 5.3, 0.0), (-1.9, 5.45, 2.5), 0.05, 0.03, M["pale"])  # a ladder to the top shelf
    beam((-1.65, 5.3, 0.0), (-1.55, 5.45, 2.5), 0.05, 0.03, M["pale"])
    for k in range(8):
        t = (k + 0.7) / 8.4
        beam((-2.05 + 0.15 * t, 5.3 + 0.15 * t, 2.5 * t), (-1.65 + 0.1 * t, 5.3 + 0.15 * t, 2.5 * t), 0.03, 0.03, M["pale"])
    chandelier(M, (0.35, 4.3, 1.98), 0.36, Z - 0.1, 6, "brass", 75)
    day(win, Y, 9000, 34)
    fill(150, (0.6, -1.2, 2.4), (0.6, 4.6, 1.2), (1.0, 0.88, 0.72))
    haze(0.006)
    camera((-0.05, -0.55, 1.62), (0.10, 3.9, 1.18), 23.5)


def store_slavic():
    """The fur trader's izba: pelts on poles under the beams, cakes of wax stacked like loaves, honey crocks, a red counter."""
    random.seed(53)
    M = Materials()
    X, Y, Z = 3.8, 5.9, 2.75
    plank_floor(M, X, Y, "board_gold", 0.3)
    wins = [(-2.55, 1.6, 0.6, 0.62)]
    izba_room(M, X, Y, Z, wins)
    # poles of pelts, one behind the other
    for y, x0, n, z in ((5.45, -1.55, 8, 2.42), (4.35, -0.35, 5, 2.46)):
        log((x0 - 0.25, y, z + 0.03), (x0 + 0.58 * n - 0.2, y, z + 0.03), 0.03, M["board_gold"])
        for i in range(n):
            m = ("fur_red", "fur_grey", "fur_brown", "fur_dark", "fur_red", "fur_white", "fur_grey", "fur_dark")[(i + (3 if y < 5 else 0)) % 8]
            s = {"fur_red": 0.72, "fur_grey": 0.92, "fur_brown": 0.78, "fur_dark": 0.62, "fur_white": 0.6}[m]
            if y < 5:
                s *= 0.72
            pelt(M, (x0 + 0.56 * i, y - 0.04, z), m, s, 2600, turn=random.uniform(-6, 6))
    # the counter, painted
    counter(M, -0.55, 2.35, 3.7, 0.62, 0.92, "red", "board_gold")
    for i in range(6):
        flower_painted(M, (-0.3 + 0.48 * i, 3.385, 0.52), 0.11, col="chalk" if i % 2 else "ochre", heart="blue", stem=False)
    for i, (x, n) in enumerate(((0.05, 4), (0.32, 5), (0.59, 3))):  # wax cakes
        for k in range(n):
            lathe([(0.001, 0), (0.11, 0), (0.125, 0.05), (0.11, 0.062), (0.001, 0.055)], (x + random.uniform(-0.01, 0.01), 3.72, 0.92 + 0.062 * k), M["wax"], wobble=0.03)
    scales(M, (1.15, 3.72, 0.92), 0.48, 0.23, "brass")
    for i in range(3):
        honey(M, (1.65 + 0.25 * i, 3.75 + 0.05 * (i % 2), 0.92), 0.105, 0.22)
    fur_throw(M, [(-0.5, 3.36, 0.94), (-0.15, 3.36, 0.94), (-0.15, 4.0, 0.94), (-0.5, 4.0, 0.94)], "fur_dark", 2600)
    bracket_shelf(M, 1.75, 3.5, Y - 0.12, 1.12, 0.34, "board_gold", "board_gold")
    bracket_shelf(M, 1.75, 3.5, Y - 0.12, 0.62, 0.34, "board_gold", "board_gold")
    for i in range(6):
        honey(M, (1.95 + 0.27 * i, Y - 0.29, 1.14), 0.115, 0.25)
        for k in range(4):
            lathe([(0.001, 0), (0.1, 0), (0.112, 0.05), (0.1, 0.06), (0.001, 0.055)], (1.95 + 0.27 * i, Y - 0.29, 0.64 + 0.06 * k), M["wax"], wobble=0.03)
    tub(M, (-1.1, 4.0, 0.03), 0.3, 0.5, "wax", "board_gold")
    chest(M, (-1.85, 4.55, 0.03), 0.9, 0.5, 0.52, 10, "red", "brass")
    barrel(M, (2.95, 3.9, 0.03), 0.32, 0.8)
    fur_throw(M, [(2.6, 3.6, 0.87), (3.3, 3.6, 0.87), (3.3, 4.2, 0.87), (2.6, 4.2, 0.87)], "fur_red", 3000, 0.1)
    lantern(M, (0.75, 3.3, 1.95), Z, 38)
    day(wins[0], Y, 8000, 26)
    fill(130, (0.6, -1.2, 2.3), (0.7, 4.6, 1.1))
    light("POINT", (0.6, 4.75, 1.4), 20, WARM, 0.3)
    haze(0.008)
    camera((-0.1, -0.55, 1.6), (0.10, 3.9, 1.18), 23.5)


# ---------------------------------------------------------------- the granary


def granary():
    """The barred granary: board bins of grain, sacks gnawed open and spilt, holes in the planks, the light through the gaps; rats."""
    random.seed(61)
    M = Materials()
    X, Y, Z = 3.3, 5.6, 2.3
    plank_floor(M, X, Y, "board", 0.3, "x")
    # upright boards with gaps between them, the day outside
    sky = flat([(-4, -0.2), (4, -0.2), (4, 5.4), (-4, 5.4)], (0, Y + 0.5, 0), 1.0, M["day"], 0.01)
    sky.visible_shadow = False
    x = -X
    while x < X:
        w = random.uniform(0.2, 0.3)
        gap = random.choice((0.004, 0.006, 0.012, 0.02))
        top = Z + 0.1 + 2.5 * (1 - abs(x + w / 2) / X) + 0.1
        ob = block(M["board"], (x, Y, 0.0), (x + w, Y + 0.04, top), 0.004)
        if any(x < h < x + w for h in (-0.62, 1.32, 2.2)):  # gnawed through at the foot
            cut(ob, ball((x + w * 0.5, Y, 0.05), (0.075, 0.2, 0.10), M["black"], 14))
        x += w + gap
    for z in (0.7, 1.75):
        block(M["beam"], (-X, Y - 0.1, z - 0.07), (X, Y, z + 0.07), 0.012)
    for s in (-1, 1):
        log_wall(M, (s * X, -1.5, 0.12), (s * X, Y + 0.2, 0.12), Z)
    open_roof(M, X, Y, Z, (1.75, 3.35, 4.95), 2.6, None)
    # bins along the walls
    for x0, x1, y0, y1, lv in ((1.15, X - 0.15, 3.3, 5.4, 0.72), (-X + 0.15, -1.45, 3.9, 5.4, 0.5)):
        for z in (0.12, 0.34, 0.56, 0.78):
            for a, b in (((x0, y0 - 0.03, z - 0.1), (x1, y0, z + 0.1)), ((x0, y0, z - 0.1), (x0 + 0.03, y1, z + 0.1)), ((x1 - 0.03, y0, z - 0.1), (x1, y1, z + 0.1))):
                block(M["board"], a, b, 0.006)
        for u in (x0, (x0 + x1) / 2, x1):
            block(M["beam"], (u - 0.05, y0 - 0.09, 0), (u + 0.05, y0 - 0.02, 0.96), 0.01)
        surface(lambda u, v, x0=x0, x1=x1, y0=y0, y1=y1, lv=lv: V((x0 + 0.03 + (x1 - x0 - 0.06) * u, y0 + (y1 - y0) * v, lv + 0.22 * math.sin(math.pi * u) * math.sin(math.pi * (0.2 + 0.8 * v)) + 0.02 * noise.noise(V((u * 5, v * 6, x0))))),
                30, 30, M["grain"])
    # sacks: whole ones stacked, one gnawed open, its grain on the floor
    for x, y, z, t in ((-0.95, 5.1, 0.03, None), (-0.4, 5.15, 0.03, None), (0.15, 5.1, 0.03, None), (0.68, 5.1, 0.03, None), (-0.68, 5.05, 0.56, None), (0.4, 5.05, 0.56, None)):
        sack(M, (x, y, z), 0.27, 0.62, tilt=t)
    sack(M, (0.35, 3.72, 0.25), 0.26, 0.66, tilt=lean(82, "Y") @ lean(0))
    lathe([(0.62, 0), (0.42, 0.035), (0.2, 0.10), (0.001, 0.15)], (-0.12, 3.55, 0.028), M["grain"], wobble=0.3)
    lathe([(0.34, 0), (0.2, 0.03), (0.001, 0.07)], (0.95, 3.15, 0.028), M["grain"], wobble=0.35)
    for _ in range(420):
        a, q = random.uniform(0, 6.3), abs(random.gauss(0, 0.75))
        ball((0.1 + q * math.cos(a) * 1.2, 3.4 + q * math.sin(a) * 0.7, 0.036), (0.009, 0.006, 0.005), M["grain"], 7)
    animal("rat", "rat", (-0.35, 3.32, 0.06), -60, 0.17, "idle", 12)
    animal("rat", "rat", (0.75, 3.42, 0.03), 35, 0.17, "idle", 40)
    animal("rat", "rat", (1.75, 3.33, 0.87), 80, 0.16, "idle", 25)
    # a shovel, a sieve, sheaves on the beam
    beam((-1.15, 4.35, 0.05), (-1.32, 5.35, 1.55), 0.035, 0.035, M["pale"])
    block(M["pale"], (-1.27, 4.25, 0.03), (-1.03, 4.31, 0.42), 0.012)
    ring((0.95, 5.35, 1.55), 0.26, 0.022, M["pale"], (0, 1, 0.1))
    flat(disc(0.25), (0.95, 5.36, 1.55), 1.0, M["sack"], 0.004)
    for i, x in enumerate((-1.9, -1.3, -0.7, 1.1, 1.7, 2.3)):
        bundle((x, 3.24, Z - 0.05), 0.55, 0.12, M["straw"], M["grain"], M["wool"], 150, 1)
    light("SPOT", (-1.2, Y + 3.0, 3.2), 26000, (1.0, 0.86, 0.62), 0.03, (0.0, Y, 1.0), 0.9)
    light("AREA", (0.0, Y - 0.3, 1.5), 16, (0.75, 0.85, 1.0), 2.5, (0, 0, 0.8))
    fill(170, (-1.0, -1.2, 2.2), (0.2, 3.8, 0.4))
    light("AREA", (0.2, 2.6, 2.3), 30, (1.0, 0.84, 0.58), 1.0, (0.2, 4.2, 0.3))
    haze(0.016)
    camera((-0.1, -0.35, 1.5), (0.05, 3.9, 0.98), 23.5)


SCENES = {f.__name__: f for f in (stable_baltic, stable_germanic, stable_slavic, tavern_baltic, tavern_germanic, tavern_slavic, smithy_baltic, smithy_germanic, smithy_slavic, store_baltic, store_germanic, store_slavic, granary)}
