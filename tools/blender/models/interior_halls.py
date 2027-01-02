"""The insides of the holy places, baths, guilds and halls (plan building-pictures), and the few of their own kind; a
scene a function, SCENES at the end; run by interiors.py."""

import math
import random

import bpy
from interior_parts import beam, bench, bundle, camera, candle, cauldron, draped, haze, hearth, lathe, light, log, mesh, rope, rough_stuff, straw_on, table
from interior_props import *  # noqa: F403
from mathutils import Vector as V

# ---------------------------------------------------------------- the churches


def pews(M, rows, x0, x1, mat, leg, aisle=0.55):
    """Benches with backs in rows, an aisle between."""
    for y in rows:
        for a, b in ((x0, -aisle), (aisle, x1)):
            block(M[mat], (a, y, 0.42), (b, y + 0.32, 0.46), 0.008)
            block(M[mat], (a, y - 0.05, 0.62), (b, y - 0.015, 0.86), 0.008)
            for x in (a + 0.03, b - 0.03):
                block(M[leg], (x - 0.025, y - 0.05, 0), (x + 0.025, y + 0.33, 0.45), 0.006)
                block(M[leg], (x - 0.025, y - 0.06, 0.4), (x + 0.025, y, 0.9), 0.006)


def altar_table(M, x, y, w=1.6, h=1.0, d=0.6, cloth_mat="cloth_white", band="cloth_red", base="stone"):
    solid(M[base], (x - w / 2 + 0.06, y - d / 2 + 0.05, 0), (x + w / 2 - 0.06, y + d / 2, h - 0.03))
    block(M[cloth_mat], (x - w / 2, y - d / 2, h - 0.03), (x + w / 2, y + d / 2, h + 0.01), 0.008)
    surface(lambda u, v: V((x - w / 2 + w * u, y - d / 2 - 0.006 - 0.008 * math.sin(u * 40) * v, h - 0.42 * v)), 80, 6, M[cloth_mat], 0.004)
    surface(lambda u, v: V((x - w / 2 + w * u, y - d / 2 - 0.012 - 0.008 * math.sin(u * 40) * (0.82 + 0.1 * v), h - 0.33 - 0.045 * v)), 80, 2, M[band], 0.003)


def church_planks():
    """The missionaries' church: dark tarred planks, high and cool; a plain cross over the altar, two candles before it."""
    random.seed(71)
    M = Materials()
    X, Y, Z = 3.4, 7.2, 3.1
    floor(M, "tiles")
    wins = [(-1.85, 2.35, 0.42, 1.0), (1.85, 2.35, 0.42, 1.0)]
    x = -X
    while x < X:  # upright planks, a batten on every joint
        top = Z + 3.0 * (1 - abs(x + 0.17) / X) + 0.3
        gap = [w for w in wins if abs(x + 0.17 - w[0]) < 0.17 + w[2] / 2]
        for z0, z1 in ((0, gap[0][1] - gap[0][3] / 2), (gap[0][1] + gap[0][3] / 2, top)) if gap else ((0, top),):
            block(M["tarred"], (x, Y, z0), (x + 0.335, Y + 0.05, z1), 0.004)
            block(M["tarred"], (x - 0.035, Y - 0.03, z0), (x + 0.035, Y + 0.02, z1), 0.006)
        x += 0.34
    for x, z, w, h in wins:  # the planks sawn beside the window
        for s in (-1, 1):
            block(M["tarred"], (x + s * (w / 2 + 0.02), Y - 0.004, z - h / 2 - 0.02), (x + s * (w / 2 + 0.36), Y + 0.045, z + h / 2 + 0.02), 0.004)
    for s in (-1, 1):
        y = -1.5
        while y < Y:
            block(M["tarred"], (s * X, y, 0), (s * (X + 0.05), y + 0.335, Z), 0.004)
            block(M["tarred"], (s * (X - 0.03), y - 0.035, 0), (s * X, y + 0.035, Z), 0.006)
            y += 0.34
        for y in (1.4, 3.3, 5.2, 7.0):
            block(M["frame"], (s * (X - 0.18), y - 0.09, 0), (s * X, y + 0.09, Z + 0.1), 0.012)
            beam((s * (X - 0.1), y, Z - 0.75), (s * (X - 0.85), y, Z + 0.02), 0.12, 0.13, M["frame"])
    open_roof(M, X, Y, Z, (1.4, 3.3, 5.2), 3.0, None, "tarred", "frame")
    for w in wins:
        window(M, w[:2], w[2], w[3], Y, "frame", (1, 3), 0.2)
    block(M["frame"], (-1.75, 5.3, 0), (1.75, Y, 0.16), 0.015)  # the step
    altar_table(M, 0, 6.35, 1.7, 1.12, 0.62, base="tarred")
    cross(M, (0, Y - 0.12, 1.35), 1.75, "pale", 0.11, 0.62)
    for s in (-1, 1):
        lathe([(0.001, 0), (0.07, 0), (0.075, 0.015), (0.018, 0.04), (0.03, 0.12), (0.016, 0.2), (0.045, 0.24), (0.001, 0.24)], (s * 0.55, 6.3, 1.13), M["brass"])
        taper(M, (s * 0.55, 6.3, 1.37), 0.28, 0.02, 14)
    open_book(M, (0, 6.2, 1.14), 0.42, 0.3, 0, 18)
    pews(M, (2.55, 3.4, 4.25), -2.45, 2.45, "tarred", "frame")
    stone((-1.45, 5.0, 0.35), (0.3, 0.3, 0.36), M["stone"], 0.1)  # the font
    lathe([(0.001, 0), (0.24, 0.02), (0.32, 0.14), (0.27, 0.15), (0.001, 0.10)], (-1.45, 5.0, 0.64), M["stone"], wobble=0.05)
    lathe([(0.27, 0), (0.001, 0.002)], (-1.45, 5.0, 0.765), M["water"])
    candle_stand(M, (1.45, 5.05, 0), 1.05, 7, "iron", 22)
    bell = [(0.001, 0.30), (0.05, 0.29), (0.09, 0.22), (0.11, 0.1), (0.17, 0.0), (0.155, 0.0), (0.09, 0.1), (0.001, 0.25)]
    lathe(bell, (0, 3.3, Z - 0.42), M["brass"])
    rope([(0, 3.3, Z - 0.12), (0, 3.3, Z)], 0.012, M["flax"])
    for w in wins:
        day(w, Y, 7000, 40, from_x=-0.5)
    fill(130, (-0.8, -1.4, 2.6), (0, 5.0, 1.0), (0.80, 0.88, 1.0))
    light("POINT", (0, 5.7, 2.2), 26, WARM, 0.3)
    haze(0.012, (-5, -2.2, -0.1), (5, 8.5, 7))
    camera((0.0, -0.7, 1.62), (0.0, 4.6, 1.52), 23.5)


def church_brick():
    """The Order's church: red brick to the vault, high round-headed windows, a painted cross, benches in straight rows."""
    random.seed(72)
    M = Materials()
    X, Y, Z = 3.6, 8.2, 2.7
    floor(M, "slabs")
    wins = [(-1.75, 2.45, 0.62, 1.7), (1.75, 2.45, 0.62, 1.7)]
    brick_room(M, X, Y, Z, "brick", wins, "lime", "brick_dark", 1.9, (1.4, 3.6, 5.8, 8.0))
    solid(M["slabs"], (-2.4, 6.0, 0), (2.4, Y, 0.17))
    altar_table(M, 0, 7.2, 2.0, 1.15, 0.7, base="brick_dark")
    # the painted cross over it: red on gold, a ring behind
    for m, r, k in (("ink", 0.62, 0), ("gold", 0.58, 1), ("ink", 0.47, 2), ("lime", 0.44, 3)):
        flat(disc(r, 48), (0, Y - 0.06 - 0.012 * k, 2.72), 1.0, M[m], 0.012)
    for m, g, k in (("ink", 0.03, 0), ("gold", 0.0, 1), ("red", -0.035, 2)):
        flat([(-0.09 - g, -1.05 - g), (0.09 + g, -1.05 - g), (0.09 + g, 0.20 - g), (0.52 + g, 0.20 - g), (0.52 + g, 0.38 + g), (0.09 + g, 0.38 + g), (0.09 + g, 0.92 + g), (-0.09 - g, 0.92 + g), (-0.09 - g, 0.38 + g),
              (-0.52 - g, 0.38 + g), (-0.52 - g, 0.20 - g), (-0.09 - g, 0.20 - g)], (0, Y - 0.12 - 0.02 * k, 2.55), 1.0, M[m], 0.02)
    for x in (-0.8, -0.52, 0.52, 0.8):
        lathe([(0.001, 0), (0.07, 0), (0.075, 0.015), (0.018, 0.04), (0.03, 0.12), (0.016, 0.2), (0.045, 0.24), (0.001, 0.24)], (x, 7.2, 1.16), M["brass"])
        taper(M, (x, 7.2, 1.40), 0.24 + 0.06 * (abs(x) > 0.6), 0.018, 9, "tallow")
    # the great book on its desk
    with placed((-1.25, 6.0, 0.17)):
        block(M["frame"], (-0.05, -0.05, 0), (0.05, 0.05, 1.1), 0.01)
        block(M["frame"], (-0.24, -0.2, 0), (0.24, 0.2, 0.06), 0.01)
        with placed((0, 0, 1.15), 0, lean(28)):
            block(M["frame"], (-0.34, -0.22, -0.03), (0.34, 0.24, 0.0), 0.008)
            open_book(M, (0, 0, 0.0), 0.56, 0.38)
    pews(M, (2.7, 3.55, 4.4, 5.25), -2.6, 2.6, "scrubbed", "frame", 0.6)
    for s in (-1, 1):
        banner(M, (s * 3.0, 5.95, 2.75), 0.55, 1.35, "cloth_white")
        order_mark(M, (s * 3.0, 5.87, 2.12), 0.2)
    candle_stand(M, (1.3, 6.05, 0.17), 1.15, 9, "iron", 26)
    for w in wins:
        day(w, Y, 12000, 60, from_x=-0.4)
    fill(190, (-0.6, -1.4, 2.8), (0, 5.4, 1.4), (0.90, 0.92, 1.0))
    light("POINT", (0, 4.4, 3.3), 60, WARM, 0.5)
    haze(0.008, (-5, -2.2, -0.1), (5, 9.5, 6))
    camera((0.0, -0.7, 1.66), (0.0, 4.6, 1.60), 23.5)


def church_domes():
    """The church of the domes: a gilded screen of painted saints in rows, its doors in the middle, lamps, a ring of candles."""
    random.seed(73)
    M = Materials()
    X, Y, Z = 3.8, 6.9, 4.4
    floor(M, "tiles")
    log_wall(M, (-X - 0.3, Y + 0.3, 0), (X + 0.3, Y + 0.3, 0), Z, (), 0.14, "log_honey", "flax")
    for s in (-1, 1):
        log_wall(M, (s * X, -1.5, 0.12), (s * X, Y + 0.3, 0.12), Z, (), 0.14, "log_honey", "flax")
    flat_ceiling(M, X, Y + 0.3, Z, "board_honey", "board_honey", 1.6)
    # the screen: rows of saints between gilded posts
    robes = ("red", "blue", "green", "chalk", "cloth_purple")
    y = Y - 0.35
    block(M["red"], (-X, y, 0.0), (X, y + 0.08, 4.1), 0.006)
    n = 9
    w = 2 * X / n
    for i in range(n):
        cx = -X + w * (i + 0.5)
        if i != n // 2:
            block(M["blue"], (cx - w * 0.38, y - 0.03, 0.2), (cx + w * 0.38, y, 0.82), 0.008)
            flower_painted(M, (cx, y - 0.032, 0.51), 0.17, col="ochre", heart="red", stem=False)
            saint(M, (cx, y, 1.0), w * 0.80, 1.18, robes[i % 5], robes[(i + 2) % 5], seed=i)
        saint(M, (cx, y, 2.42), w * 0.72, 0.62, robes[(i + 1) % 5], robes[(i + 3) % 5], seed=20 + i, bust=True)
        saint(M, (cx, y, 3.2), w * 0.72, 0.62, robes[(i + 3) % 5], robes[(i + 4) % 5], seed=40 + i, bust=True)
    for i in range(n + 1):
        cx = -X + w * i
        lathe([(0.045, 0.0), (0.045, 0.9), (0.055, 0.95), (0.035, 1.0), (0.035, 2.2), (0.055, 2.26), (0.035, 2.35), (0.032, 3.9), (0.05, 3.98), (0.001, 4.1)], (cx, y - 0.03, 0.0), M["gold"], k=16)
    for z in (0.90, 2.30, 3.12, 3.90):
        block(M["gold"], (-X, y - 0.075, z - 0.035), (X, y, z + 0.035), 0.012)
    # the royal doors: two gilded leaves under an arch
    flat(arched(w * 0.94, 1.95, 20), (0, y - 0.01, 0.05), 1.0, M["gold"], 0.02)
    flat(arched(w * 0.80, 1.82, 20), (0, y - 0.032, 0.08), 1.0, M["red"], 0.012)
    for s in (-1, 1):
        for k, z in enumerate((0.32, 0.72, 1.12)):
            flat(disc(0.13, 20), (s * w * 0.2, y - 0.045, z), 1.0, M["gold"], 0.01)
            flat(disc(0.085, 16), (s * w * 0.2, y - 0.056, z), 1.0, M[robes[(k + (s > 0)) % 5]], 0.006)
    block(M["gold"], (-0.012, y - 0.06, 0.08), (0.012, y - 0.03, 1.85), 0.004)
    cross(M, (0, y - 0.1, 3.82), 0.58, "gold", 0.045, 0.62, True)
    solid(M["scrubbed"], (-X, y - 1.0, 0), (X, y, 0.16))
    draped("carpet", [(-0.45, 2.0, 0.035), (0.45, 2.0, 0.035), (0.45, y - 1.02, 0.035), (-0.45, y - 1.02, 0.035)], M["cloth_red"], folds=0.004)
    for i in (1, 3, 5, 7):
        oil_lamp(M, (-X + w * (i + 0.5), y - 0.32, 2.12), 3.9, power=5)
    for s in (-1, 1):
        candle_stand(M, (s * 1.25, 4.75, 0.03), 1.05, 11, "brass", 34)
    chandelier(M, (0, 4.3, 2.62), 0.75, Z, 14, "brass", 120, 2)
    # a desk with an icon and a towel to kiss it by
    block(M["board_honey"], (-0.25, 3.72, 0.03), (0.25, 4.05, 0.95), 0.01)
    with placed((0, 3.85, 0.97), 0, lean(28)):
        block(M["cloth_red"], (-0.36, -0.24, -0.02), (0.36, 0.26, 0.01), 0.01)
        with placed((0, -0.18, 0.02), 0, lean(-90)):
            saint(M, (0, 0, 0), 0.32, 0.38, "blue", "red", seed=77, bust=True)
    fill(170, (-0.8, -1.3, 3.0), (0, 5.6, 1.8), (1.0, 0.86, 0.66))
    light("AREA", (-3.0, 2.8, 3.8), 90, (0.80, 0.88, 1.0), 0.9, (0.4, 6.4, 1.6))
    haze(0.009, (-5, -2.2, -0.1), (5, 8, 6))
    camera((0.0, -0.7, 1.62), (0.0, 4.6, 1.72), 23.5)


def pale_stone():
    return bpy.data.materials.get("stone_pale") or rough_stuff("stone_pale", (0.20, 0.185, 0.165), (0.38, 0.35, 0.31), 5, 0.02)


def field_wall(M, p0, p1, top, size=0.3, holes=()):
    """A wall of field stones in lime from p0 to p1 (plan positions), `top` metres high at a share of the way; holes: (share from, to, foot, top)."""
    p0, p1 = V((*p0, 0)), V((*p1, 0))
    along = (p1 - p0).normalized()
    turn = math.atan2(along.y, along.x)
    long = (p1 - p0).length
    kinds = [M["stone"]] * 3 + [M["stone_red"], M["stone_red"]] + [pale_stone()] * 3
    z = size * 0.4
    row = 0
    while z < max(top(k / 40) for k in range(41)):
        u = -size * 0.5 * (row % 2)
        while u < long:
            w = size * random.uniform(0.7, 1.7)
            t = min(1.0, max(0.0, (u + w / 2) / long))
            if z < top(t) and not any(a < t < b and lo < z < hi for a, b, lo, hi in holes):
                ob = stone((0, 0, 0), (0.5, 0.5, 0.5), random.choice(kinds), 0.42)
                at = p0 + along * (u + w / 2) + V((0, 0, z + random.uniform(-0.02, 0.02)))
                ob.matrix_world = Matrix.Translation(at) @ Matrix.Rotation(turn, 4, "Z") @ Matrix.Rotation(random.uniform(-0.16, 0.16), 4, "Y") @ Matrix.Diagonal((w * 0.56, 0.05, size * random.uniform(0.46, 0.56), 1))
            u += w * 0.98
        z += size * 0.86
        row += 1


def church_bare():
    """The church raised at Vilkakalnis (plan fort-church), as its builders left it: field stones in lime, an open roof of fresh
    boards, one round-headed window, a floor of earth. No altar, no sign, nothing on the walls: plan fort-temple dresses it."""
    random.seed(74)
    M = Materials()
    X, Y, Z, RISE = 3.2, 7.4, 2.9, 3.0
    floor(M, "earth")
    win = (0.0, 2.35, 0.8, 1.9)
    x, z, w, h = win
    # the lime the stones lie in
    back = solid(M["lime"], (-X - 0.3, Y + 0.04, 0), (X + 0.3, Y + 0.6, Z + RISE + 0.2))
    cut(back, flat(arched(w, h), (x, Y + 0.8, z - h / 2), 1.0, M["lime"], 1.0))
    sky = flat(arched(w * 1.1, h * 1.1), (x, Y + 0.5, z - h / 2 - 0.05), 1.0, M["sky"], 0.01)
    sky.visible_shadow = False
    block(M["board_gold"], (x - 0.02, Y + 0.34, z - h / 2), (x + 0.02, Y + 0.38, z + h / 2 - 0.02), 0.004)
    for k in (0.3, 0.6):
        block(M["board_gold"], (x - w / 2, Y + 0.34, z - h / 2 + k * h - 0.02), (x + w / 2, Y + 0.38, z - h / 2 + k * h + 0.02), 0.004)
    long = 2 * X
    field_wall(M, (-X, Y), (X, Y), lambda t: Z + RISE * (1 - abs(2 * t - 1)), 0.3, [((x - w / 2 - 0.3 + X) / long, (x + w / 2 + 0.3 + X) / long, z - h / 2 - 0.28, z + h / 2 + 0.24)])
    for s in (-1, 1):
        solid(M["lime"], (s * (X + 0.04), -2, 0), (s * (X + 0.4), Y + 0.3, Z + 0.1))
        field_wall(M, (s * X, -1.6), (s * X, Y), lambda t: Z, 0.3)
    # dressed stones round the window: its sides, its arch, the sill
    for s in (-1, 1):
        for k in range(5):
            v = z - h / 2 + 0.30 * k
            block(M["slabs"], (x + s * w / 2, Y - 0.09, v + 0.006), (x + s * (w / 2 + (0.3 if k % 2 else 0.22)), Y + 0.2, v + 0.294), 0.015)
    top = z + h / 2 - w / 2
    n = 9
    for i in range(n):
        a0, a1 = math.pi * i / n, math.pi * (i + 0.94) / n
        a = (a0 + a1) / 2
        d = V((math.cos(a), 0, math.sin(a)))
        c = V((x, Y - 0.09, top)) + d * (w / 2 + 0.13)
        beam(c, c + V((0, 0.29, 0)), (w / 2 + 0.13) * (a1 - a0), 0.26, M["slabs"], up=d, wear=0.0, bevel=0.015)
    block(M["slabs"], (x - w / 2 - 0.3, Y - 0.14, z - h / 2 - 0.2), (x + w / 2 + 0.3, Y + 0.3, z - h / 2), 0.02)
    open_roof(M, X, Y, Z, (1.2, 3.3, 5.4), RISE, None, "board_gold", "log_gold")
    straw_on(M["pale"], -2.6, 2.6, 2.0, 6.8, 420, 0.02)  # shavings of the door and the roof
    for k in range(4):  # what was left of the boards
        block(M["board_gold"], (2.0 + 0.03 * (k % 2), 4.2, 0.02 + 0.045 * k), (2.75 + 0.03 * (k % 2), 7.0, 0.06 + 0.045 * k), 0.006)
    beam((-2.5, 6.5, 0.02), (-2.95, 7.2, 2.5), 0.24, 0.035, M["board_gold"])
    day(win, Y, 14000, 90, from_x=-0.7)
    fill(260, (-0.8, -1.4, 2.8), (0, 5.4, 1.4), (0.92, 0.94, 1.0))
    light("POINT", (0, 3.6, 3.2), 40, (0.95, 0.95, 1.0), 0.5)
    haze(0.008, (-5, -2.2, -0.1), (5, 8.6, 6.4))
    camera((0.0, -0.7, 1.62), (0.0, 4.6, 1.72), 23.5)


# ---------------------------------------------------------------- the temple and the baths


def temple_baltic():
    """The old faith's hall: black oak logs, the eternal fire on a ring of stones under the smoke hole, carved ancestors."""
    random.seed(81)
    M = Materials()
    X, Y, Z = 4.2, 7.2, 2.9
    floor(M, "earth")
    log_room(M, X, Y, Z, (), "log_black", r=0.17, roof="tarred", beams="tarred", beams_at=(5.6,), rise=3.0)
    hx, hy = 1.5, 4.3  # right of the middle: the text's box covers the left
    hearth(M, (hx, hy), 0.72)
    for i in range(10):
        a = 0.3 + 0.63 * i
        flame((hx + 0.22 * math.cos(a), hy + 0.2 * math.sin(a), 0.22), random.uniform(0.45, 0.85), random.uniform(0.07, 0.11), M["flame"])
    for i in range(14):  # an outer ring of smaller stones
        a = 2 * math.pi * i / 14
        s = random.uniform(0.09, 0.13)
        stone((hx + 1.32 * math.cos(a), hy + 1.2 * math.sin(a), 0.05), (s * 1.3, s, s * 0.8), M["stone"])
    for i, (x, y) in enumerate(((-2.35, 5.0), (2.95, 5.3), (-1.55, 6.55), (1.55, 6.55))):
        carved_post(M, x, y, 3.2, 0.19, "beam", i, 1.72)
    # the flat stone with bread, honey, wax; an oak's bough and rye over it
    stone((0, 6.5, 0.42), (0.8, 0.36, 0.42), M["stone"], 0.12)
    stone((0, 6.45, 0.88), (0.98, 0.42, 0.10), M["stone"], 0.08)
    loaf(M, (-0.38, 6.35, 0.97), 0.17)
    honey(M, (0.05, 6.4, 0.97), 0.12, 0.25)
    for i in range(3):
        taper(M, (0.38 + 0.13 * i, 6.35, 0.97), 0.22 - 0.05 * i, 0.02, 4, "wax")
    # the oak on the wall over the stone
    o = (0, Y - 0.2, 1.42)
    flat([(-0.10, 0), (0.10, 0), (0.06, 0.4), (0.05, 1.2), (-0.05, 1.2), (-0.06, 0.4)], o, 1.0, M["pale"], 0.05)
    for s in (-1, 1):
        for z, reach, up in ((0.42, 0.72, 0.36), (0.66, 0.6, 0.36), (0.88, 0.36, 0.32)):
            flat(stroke([(0, z), (s * reach * 0.45, z + up * 0.3), (s * reach * 0.8, z + up * 0.62), (s * reach, z + up)], 0.05), o, 1.0, M["pale"], 0.05)
            for f, g in ((1.0, 1.0), (0.58, 0.95)):
                flat(disc(0.085, 12, s * reach * f, z + up * g + 0.03), o, 1.0, M["ochre"], 0.06)
        flat(stroke([(0, 0.05), (s * 0.2, -0.03), (s * 0.42, -0.10)], 0.06), o, 1.0, M["pale"], 0.05)
    flat(disc(0.12, 14, 0, 1.28), o, 1.0, M["ochre"], 0.06)
    for i, x in enumerate((-1.75, -1.15, 1.15, 1.75)):
        bundle((x, 5.48, Z - 0.05), 0.55, 0.12, M["straw"] if i % 2 else M["herb_dry"], M["grain"] if i % 2 else M["herb"], M["wool"], 110, 1)
    bench(M, 4.3, 6.2, -3.55, 0.36, 0.45, "board", "y")
    bench(M, 4.9, 6.6, 3.7, 0.36, 0.45, "board", "y")
    for i in range(12):  # split oak for the fire
        x, zz = -2.75 + 0.15 * (i % 4) + 0.07 * (i // 4), 0.07 + 0.12 * (i // 4)
        log((x, 3.35, zz), (x + 0.02, 3.95, zz), 0.062, M["log"])
    fire_light((hx, hy - 0.05, 0.85), 170, 0.18)
    fire_light((hx, hy - 0.8, 0.9), 70, 0.25)
    light("SPOT", (hx + 0.5, 4.9, 6.6), 9000, (0.80, 0.88, 1.0), 0.25, (hx, hy, 0.2), 0.42)  # through the smoke hole
    fill(100, (-1.6, -1.3, 2.6), (0, 5, 1.0), (0.90, 0.93, 1.0))
    haze(0.013, (-6, -2.4, -0.1), (6, 8.5, 6.4))
    camera((0.0, -0.7, 1.6), (0.0, 4.4, 1.38), 23.5)


def pirtis():
    """The smoke bath: low black logs, a heap of stones glowing on the stove, benches strewn with fern, whisks on the wall."""
    random.seed(82)
    M = Materials()
    X, Y, Z = 3.1, 5.2, 2.2
    floor(M, "earth")
    win = (-0.75, 1.62, 0.34, 0.26)
    log_room(M, X, Y, Z, [win], "log_black", r=0.15, roof="tarred", beams="tarred", beams_at=(3.0, 4.6), rise=1.7)
    # the stove: field stones, an arch with the fire, a heap of hot stones on it
    sx, sy = 1.35, 4.25
    for z in range(4):
        for i in range(16):
            a = 2 * math.pi * (i + 0.5 * (z % 2)) / 16
            if z < 2 and abs(math.degrees(a) - 255) < 22:
                continue
            k = random.uniform(0.9, 1.15)
            stone((sx + 0.72 * math.cos(a), sy + 0.58 * math.sin(a), 0.12 + 0.21 * z), (0.17 * k, 0.15 * k, 0.13 * k), M[random.choice(("stone", "stone_red", "clay_dark"))])
    lathe([(0.62, 0), (0.6, 0.62), (0.001, 0.72)], (sx, sy, 0.1), M["clay_dark"], k=20)
    for i in range(70):
        q, a = 0.55 * math.sqrt(random.random()), random.uniform(0, 6.3)
        s = random.uniform(0.07, 0.115)
        hot = q < 0.33 and random.random() < 0.62
        stone((sx + q * math.cos(a), sy + q * 0.85 * math.sin(a), 0.92 + 0.30 * (1 - (q / 0.55) ** 2) * random.uniform(0.4, 1.0)), (s, s * 0.9, s * 0.75), M["light_fire" if hot else "stone"])
    coals(M, sx - 0.17, sy - 0.58, 0.05, 0.17, 60, 5, 0.22)
    cauldron(M, (0.28, 4.35, 0.62), 0.24, Z)
    # benches in two steps, fern on them
    for y0, y1, z in ((4.35, Y - 0.12, 0.95), (3.75, 4.35, 0.5)):
        for k in range(3):
            a = y0 + (y1 - y0) * k / 3
            block(M["board"], (-X + 0.12, a + 0.005, z - 0.05), (-0.3, a + (y1 - y0) / 3 - 0.005, z), 0.01)
        for x in (-X + 0.3, -1.7, -0.42):
            block(M["beam"], (x - 0.05, y0 + 0.03, 0), (x + 0.05, y0 + 0.12, z - 0.05), 0.01)
    fern_on(M, -X + 0.3, -0.45, 4.42, 5.0, 0.95, 170)
    fern_on(M, -X + 0.3, -0.45, 3.8, 4.32, 0.5, 130)
    fern_on(M, -1.8, 1.6, 2.4, 3.6, 0.0, 120)
    # whisks along the logs, oats and flax between
    block(M["beam"], (-2.75, Y - 0.2, 1.96), (2.6, Y - 0.14, 2.02), 0.008)
    for i, x in enumerate((-2.45, -1.95, -1.45, -0.28, 0.2, 1.75, 2.25)):
        if i in (1, 4):
            bundle((x, Y - 0.26, 1.93), 0.55, 0.09, M["straw"], M["grain"], M["wool"], 120, 1)
        else:
            whisk(M, (x, Y - 0.26, 1.98), 0.68, 0.15, "leaf" if i % 2 else "fern")
    tub(M, (-0.12, 3.15, 0), 0.36, 0.5)
    taper(M, (0.16, 2.98, 0.5), 0.13, 0.02, 5)
    bucket(M, (0.72, 3.0, 0), 0.17, 0.28)
    with placed((0.72, 2.95, 0.30), -30, lean(-18, "Y")):
        bowl((0, 0, -0.03), 0.075, 0.06, M["pale"])
        rope([(0.06, 0, 0.02), (0.22, 0, 0.06), (0.38, 0, 0.12)], 0.012, M["pale"])
    stool(M, (2.15, 3.15), 0.42)
    fire_light((sx - 0.17, sy - 0.75, 0.35), 40, 0.12)
    light("POINT", (sx, sy - 0.1, 1.55), 45, (1.0, 0.30, 0.08), 0.25)
    light("POINT", (0.2, 3.0, 0.95), 12, WARM, 0.05)
    day(win, Y, 5000, 8)
    fill(130, (-1.2, -1.2, 2.0), (-0.6, 4.2, 0.8), (1.0, 0.80, 0.60))
    haze(0.022)
    camera((-0.1, -0.45, 1.45), (0.05, 3.9, 1.06), 23.5)


def banya():
    """The Slavic bath: clean yellow logs, scrubbed benches in three steps, a whitewashed stove with a little door, steam."""
    random.seed(83)
    M = Materials()
    X, Y, Z = 3.3, 5.3, 2.45
    floor(M)
    win = (-0.35, 1.72, 0.55, 0.5)
    izba_room(M, X, Y, Z, [win], trim=("blue", "red"))
    for i in range(3):  # the three steps
        y0, z = 3.45 + 0.58 * i, 0.42 * (i + 1)
        for k in range(3):
            block(M["scrubbed"], (-X + 0.12, y0 + 0.195 * k, z - 0.045), (-0.85, y0 + 0.195 * k + 0.185, z), 0.008)
        block(M["scrubbed"], (-X + 0.12, y0 + 0.03, 0.03), (-0.88, y0 + 0.06, z - 0.045), 0.004)
    folded(M, (-1.25, 4.35, 0.84), "cloth_white", 0.42, 0.3, 0.1)
    folded(M, (-1.75, 4.9, 1.26), "towel", 0.42, 0.3, 0.1)
    fern_on(M, -2.9, -2.0, 4.65, 5.1, 1.26, 40)
    # the stove, its door ajar on glowing stones, a tank of hot stones on top
    pech(M, 0.75, 2.75, 3.95, Y - 0.1, 1.55, 2.45, False, False, False, 1.75, power=60)
    for _ in range(64):
        s = random.uniform(0.045, 0.075)
        stone((1.75 + random.uniform(-0.26, 0.26), 3.95 + random.uniform(0.02, 0.5), 0.95 + 0.17 * random.random() ** 2), (s, s, s * 0.8), M["light_fire" if random.random() < 0.55 else "stone"])
    fire_light((1.75, 3.72, 1.15), 45, 0.12)
    with placed((1.41, 3.92, 0.92), -118):
        block(M["iron"], (0, -0.012, 0), (0.62, 0.012, 0.54), 0.004)
    # whisks, dippers, pails
    xs = pegs(M, -2.7, -0.9, Y - 0.14, 2.08, 5, "board_gold")
    for i, x in enumerate(xs):
        whisk(M, (x, Y - 0.27, 2.06), 0.62, 0.15, "leaf" if i % 2 else "fern", 460)
    for i, x in enumerate((0.2, 0.55, 0.9)):
        bucket(M, (x, 3.15 + 0.12 * (i % 2), 0.03), 0.165, 0.3, "water", "board_gold")
    tub(M, (-0.35, 3.45, 0.03), 0.36, 0.5, "water", "board_gold")
    with placed((-0.35, 3.3, 0.51), 15, lean(-14, "Y")):
        bowl((0, 0, -0.03), 0.085, 0.07, M["red"])
        rope([(0.07, 0, 0.02), (0.24, 0, 0.07), (0.42, 0, 0.13)], 0.013, M["red"])
    for k, x in enumerate((0.35, 0.52, 0.69)):
        beam((x - 0.08, Y - 0.2, 1.9 - 0.02 * k), (x - 0.08, Y - 0.24, 1.4), 0.024, 0.018, M["pale"], bevel=0.005)
        bowl((x - 0.08, Y - 0.27, 1.33), 0.062, 0.06, M["pale"])
    day(win, Y, 9000, 34)
    fill(140, (-0.8, -1.2, 2.2), (-0.2, 4.2, 0.9), (1.0, 0.88, 0.72))
    haze(0.034)
    camera((-0.15, -0.45, 1.52), (0.05, 3.9, 1.10), 23.5)


# ---------------------------------------------------------------- the guilds


def round_wall(M, cx, cy, r, height, size=0.27, mats=("stone", "stone", "stone_red"), a0=-20, a1=200, holes=()):
    """A wall of field stones round (cx, cy); holes: (angle from, to, foot, top)."""
    rows = round(height / (size * 0.8))
    for k in range(rows):
        z = size * 0.42 + k * size * 0.8
        n = round(math.radians(a1 - a0) * r / (size * 1.32))
        for i in range(n):
            a = a0 + (a1 - a0) * (i + 0.5 * (k % 2)) / n
            if any(p < a < q and lo < z < hi for p, q, lo, hi in holes):
                continue
            s = size * random.uniform(0.88, 1.1)
            t = math.radians(a)
            ob = stone((cx + r * math.cos(t), cy + r * math.sin(t), z), (0.5 * s, 0.72 * s, 0.46 * s), M[random.choice(mats)], 0.18)
            ob.matrix_world = Matrix.Translation(ob.matrix_world.translation) @ Matrix.Rotation(t, 4, "Z") @ Matrix.Diagonal((0.55 * s, 0.76 * s, 0.48 * s, 1))
    pts = [(cx + (r + 0.12) * math.cos(math.radians(a0 + (a1 - a0) * i / 60)), cy + (r + 0.12) * math.sin(math.radians(a0 + (a1 - a0) * i / 60))) for i in range(61)]
    surface(lambda u, v: V((*pts[min(60, round(u * 60))], height * v)), 60, 1, M["earth"])


def cone_roof(M, cx, cy, r, z, rise, n=20, mat="beam", boards="tarred"):
    """Rafters to a point, boards on them; a hole for the smoke at the top."""
    for i in range(n):
        a = 2 * math.pi * i / n
        d = V((math.cos(a), math.sin(a), 0))
        beam(V((cx, cy, z)) + d * (r + 0.15), V((cx, cy, z + rise)) + d * 0.35, 0.13, 0.15, M[mat])
    surface(lambda u, v: V((cx + (r + 0.2 + (0.35 - r - 0.2) * v) * math.cos(2 * math.pi * u), cy + (r + 0.2 + (0.35 - r - 0.2) * v) * math.sin(2 * math.pi * u), z + 0.1 + rise * v)), 48, 8, M[boards])


def rune_shelf(M, x0, x1, y, z, school, n=5, size=0.13, mat="board", hold="beam", deep=0.3, mats="stone"):
    bracket_shelf(M, x0, x1, y, z, deep, mat, hold)
    for i in range(n):
        rune_stone(M, (x0 + (x1 - x0) * (i + 0.5) / n, y - deep * 0.55, z + 0.021), school, size, random.uniform(-6, 6), mat=mats)


def guild_fire():
    """A round house of stone and oak round a pit of fire; the flame's sign over a shelf of glowing rune stones, a bellows."""
    random.seed(91)
    M = Materials()
    cx, cy, R = 0.0, 3.0, 3.6
    floor(M, "slabs")
    round_wall(M, cx, cy, R, 2.6, 0.34)
    for i in range(9):
        a = math.radians(-10 + 25 * i)
        p = V((cx + (R - 0.3) * math.cos(a), cy + (R - 0.3) * math.sin(a), 0))
        if abs(p.x) > 0.4 or p.y < 4:
            log(p, p + UP * 2.7, 0.13, M["beam"])
    cone_roof(M, cx, cy, R, 2.6, 2.6)
    # the pit
    hearth(M, (0, 3.75), 0.95)
    for i in range(22):
        a, q = random.uniform(0, 6.3), 0.55 * math.sqrt(random.random())
        flame((q * math.cos(a), 3.75 + q * math.sin(a), 0.22), random.uniform(0.45, 1.0) * (1.25 - q), random.uniform(0.07, 0.12), M["flame"])
    coals(M, 0, 3.75, 0.22, 0.7, 160, 0)
    banner(M, (0, 6.32, 2.78), 1.05, 1.25, "cloth_red", "fire", "ochre", 0.72)
    rune_shelf(M, -2.35, -0.72, 5.98, 1.35, "fire", 5, 0.145)
    rune_shelf(M, 0.72, 2.35, 5.98, 1.35, "fire", 4, 0.145)
    books(M, 2.55, 2.98, 5.2, 0.02, ("leather_dark", "red", "leather"))
    bellows(M, (-2.05, 3.55, 0.6), 0, 0.95)
    for i in range(4):  # torches' bowls on stands
        x, y = ((-2.55, 5.05), (2.55, 5.05), (-1.65, 5.35), (1.65, 5.35))[i]
        if i > 1:
            continue
        lathe([(0.001, 0), (0.17, 0), (0.04, 0.08), (0.03, 0.85), (0.2, 1.0), (0.24, 1.12), (0.2, 1.12), (0.001, 1.0)], (x, y, 0), M["iron"])
        for _ in range(6):
            flame((x + random.uniform(-0.09, 0.09), y + random.uniform(-0.09, 0.09), 1.06), random.uniform(0.2, 0.42), 0.055, M["flame"])
        fire_light((x, y - 0.1, 1.4), 40, 0.1)
    basket(M, (1.95, 3.3, 0), 0.3, 0.32)
    for i in range(26):
        a, q = i * 2.4, 0.05 * math.sqrt(i)
        stone((1.95 + q * math.cos(a), 3.3 + q * math.sin(a), 0.32 + 0.004 * (26 - i)), (0.055, 0.045, 0.04), M["black"])
    for s in (-1, 1):
        spear(M, (s * 1.55, 3.0, 0.05), (s * 0.85, 3.5, 0.62), 0.014, "iron", 0.1)  # pokers
    fire_light((0, 3.7, 0.85), 190, 0.25)
    fire_light((0, 2.6, 0.9), 80, 0.3)
    fill(45, (-1.6, -1.3, 2.4), (0, 4.6, 1.0))
    haze(0.012)
    camera((0.0, -0.65, 1.6), (0.0, 3.9, 1.32), 23.5)


def chime(M, x, y, top, n=7, r=0.13):
    """Tubes of copper and bone round a wooden ring."""
    rope([(x, y, top), (x, y, top - 0.15), (x, y, top - 0.3)], 0.004, M["flax"])
    z = top - 0.3
    lathe([(0.001, 0), (r, 0), (r, 0.02), (0.001, 0.02)], (x, y, z), M["pale"])
    for i in range(n):
        a = 2 * math.pi * i / n
        ln = 0.24 + 0.05 * (i % 4)
        px, py = x + r * 0.85 * math.cos(a), y + r * 0.85 * math.sin(a)
        strands("cord", [(V((px, py, z)), V((px, py, z - 0.1)))], M["flax"], 0.0018)
        log((px, py, z - 0.1), (px, py, z - 0.1 - ln), 0.013, M["bone" if i % 3 == 0 else "copper"])
    strands("cord", [(V((x, y, z)), V((x, y, z - 0.52)))], M["flax"], 0.002)
    flat([(0, 0.1), (0.045, 0), (0, -0.16), (-0.045, 0)], (x, y, z - 0.55), 1.0, M["copper"], 0.004)


def feather(M, at, size=0.3, turn=0, mat="bone"):
    with placed(at, turn):
        flat([(0, 0), (0.045, -0.12), (0.06, -0.4), (0.04, -0.75), (0, -1), (-0.05, -0.7), (-0.055, -0.35), (-0.03, -0.1)], (0, 0, 0), size, M[mat], 0.002)
        rope([(0, -0.003, 0.05), (0.004, -0.004, -0.5 * size), (0, -0.003, -0.98 * size)], 0.003, M["pale"])


def guild_air():
    """A tall house open to the wind: high shutters flung wide on the sky, a hatch in the roof, chimes, rune stones on cords."""
    random.seed(92)
    M = Materials()
    X, Y, Z = 3.6, 5.8, 3.3
    plank_floor(M, X, Y, "scrubbed", 0.28)
    wins = [(-2.0, 1.85, 0.95, 1.9), (0.0, 1.85, 1.15, 1.9), (2.0, 1.85, 0.95, 1.9)]
    log_room(M, X, Y, Z, wins, "board", "flax", 0.13, "scrubbed", (0, 0), roof="board", beams="scrubbed", beams_at=(2.6, 4.7), rise=2.4)
    for x, z, w, h in wins:  # shutters swung in
        for s in (-1, 1):
            with placed((x + s * (w / 2 + 0.05), Y - 0.22, z - h / 2), s * 152 if s > 0 else 28 - 0):
                d = 1 if s < 0 else -1
                for k in range(2):
                    a, b = sorted((-d * w / 4 * k * 0.98, -d * w / 4 * (k + 1) * 0.98))
                    block(M["cloth_sky" if False else "blue"], (a + 0.003, -0.015, 0), (b - 0.003, 0.015, h), 0.005)
                a, b = sorted((0, -d * w / 2 * 0.98))
                for zz in (0.25, h - 0.3):
                    block(M["scrubbed"], (a, -0.04, zz - 0.05), (b, -0.015, zz + 0.05), 0.005)
    # chimes and runes on cords from the beams
    for x, y in ((-1.55, 4.65), (-0.62, 2.95), (1.35, 4.65), (2.05, 3.1)):
        chime(M, x, y, Z - 0.05)
    for i in range(7):
        x, ln = -1.05 + 0.35 * i, 0.98 + 0.12 * (i % 3)
        y = 4.55
        strands("cord", [(V((x, y, Z)), V((x, y, Z - ln)))], M["flax"], 0.003)
        rune_stone(M, (x, y, Z - ln - 0.25), "air", 0.12, random.uniform(-14, 14), 0)
    for i in range(6):
        x, y = (-2.3, -1.9, 1.75, 2.6, 0.55, -0.2)[i], (4.6, 3.0, 4.6, 4.6, 2.55, 2.55)[i]
        strands("cord", [(V((x, y, Z)), V((x, y, Z - 0.75)))], M["flax"], 0.002)
        feather(M, (x, y, Z - 0.75), 0.34, random.uniform(-50, 50))
    # a table with books held shut by stones, a wind vane
    long_table(M, -0.95, 0.95, 3.45, 4.05, 0.8, "scrubbed", "scrubbed")
    for i, (x, m) in enumerate(((-0.65, "blue"), (-0.2, "cloth_sky"), (0.25, "leather"))):
        with placed((x, 3.75, 0.8), 8 - 9 * i):
            block(M[m], (-0.15, -0.2, 0), (0.15, 0.2, 0.065), 0.01)
            block(M["paper"], (-0.14, -0.205, 0.01), (0.14, 0.19, 0.055), 0.002)
        stone((x, 3.75, 0.90), (0.075, 0.06, 0.045), M["stone"])
    lathe([(0.001, 0), (0.1, 0), (0.1, 0.02), (0.015, 0.03), (0.012, 0.42), (0.001, 0.44)], (0.7, 3.75, 0.8), M["copper"])
    flat([(-0.2, 0), (0.05, 0.05), (0.05, 0.1), (0.22, 0), (0.05, -0.1), (0.05, -0.05)], (0.7, 3.75, 1.23), 1.0, M["copper"], 0.006)
    for s in (-1, 1):
        def blown(u, v, s=s):
            return V((s * (3.05 - 0.55 * v * v + 0.03 * math.sin(9 * v)) + (u - 0.5) * 0.62, 4.75 - 0.75 * v * v + 0.05 * math.sin(u * 14 + 5 * v), 2.95 - 1.75 * v + 0.55 * v ** 3))
        surface(blown, 40, 30, M["cloth_sky"], 0.004)
        log((s * 2.68, 4.77, 2.955), (s * X, 4.77, 2.955), 0.022, M["scrubbed"])  # its rod
    school_sign(M, "air", (0, Y - 0.17, 3.18), 0.5, "light_air", 0.03)
    for w in wins:
        day(w, Y, 8000, 95)
    light("SPOT", (0.7, 4.4, 6.0), 5500, (0.95, 0.97, 1.0), 0.05, (0.1, 3.6, 0.6), 0.5)
    fill(200, (-0.8, -1.3, 2.8), (0, 4.4, 1.4), (0.80, 0.90, 1.0))
    haze(0.007)
    camera((0.0, -0.6, 1.62), (0.0, 3.9, 1.46), 23.5)


def guild_water():
    """A long cool house, blue cloth on every wall; water runs from a stone spout into a wide bowl, rune stones on its bottom."""
    random.seed(93)
    M = Materials()
    X, Y, Z = 3.6, 6.0, 2.9
    floor(M, "slabs")
    wins = [(-2.35, 2.12, 0.42, 0.75), (2.35, 2.12, 0.42, 0.75)]
    log_room(M, X, Y, Z, wins, "log_black", roof="tarred", beams="beam", beams_at=(2.4, 4.6), rise=2.4)
    for x0, x1 in ((-1.95, -0.85), (0.85, 1.95)):
        cx = (x0 + x1) / 2
        banner(M, (cx, Y - 0.14, 2.75), x1 - x0, 2.3, "cloth_blue")
    banner(M, (0, Y - 0.14, 2.85), 1.35, 1.35, "cloth_sky", "water", "cloth_white", 0.72)
    for s in (-1, 1):
        for y in (3.2, 4.5):
            surface(lambda u, v, s=s, y=y: V((s * (X - 0.17 - 0.015 * math.sin(u * 22)), y + 1.0 * (u - 0.5), 2.6 - 2.1 * v)), 40, 6, M["cloth_blue" if y < 4 else "cloth_sky"], 0.005)
    # the spout: a standing stone with a lip, the bowl before it
    stone((0, 5.3, 0.75), (0.46, 0.34, 0.95), M["stone"], 0.12)
    stone((0, 5.0, 1.22), (0.13, 0.26, 0.075), M["stone"], 0.05)
    bx, by, br = 0.0, 4.15, 1.02
    lathe([(0.001, 0), (0.62, 0), (0.72, 0.1), (1.0 * br, 0.48), (1.03 * br, 0.60), (0.92 * br, 0.62), (0.86 * br, 0.5), (0.6, 0.24), (0.001, 0.2)], (bx, by, 0), M["stone"], k=60, wobble=0.03)
    lathe([(0.90 * br, 0.55), (0.5, 0.551), (0.001, 0.551)], (bx, by, 0), M["water"], k=60)
    for q in (0.16, 0.3, 0.46):  # rings where it falls
        ring((bx, by + 0.42, 0.553), q, 0.006, M["water"])
    for k in range(5):
        x = random.uniform(-0.02, 0.02)
        rope([(x, 4.78, 1.27), (x, 4.64, 1.18), (x + random.uniform(-0.01, 0.01), 4.585, 0.9), (x, 4.57, 0.55)], 0.013, M["glass_blue"])
    for i in range(7):  # rune stones round the bowl's rim and in it, wet
        a = math.radians(200 + 23.5 * i)
        rune_stone(M, (bx + 0.60 * math.cos(a), by + 0.48 * math.sin(a), 0.55), "water", 0.14, math.degrees(a) + 90 + 180 * 0, -38, "glass_blue" if False else "stone")
    light("POINT", (0, 4.0, 0.85), 26, (0.20, 0.50, 1.0), 0.3)
    # a bucket from the well, jars, a net of glass floats
    bucket(M, (1.55, 3.35, 0), 0.19, 0.34)
    for x, y, r, h in ((-1.65, 5.35, 0.2, 0.5), (-2.15, 5.2, 0.17, 0.4), (1.7, 5.35, 0.2, 0.46), (2.15, 5.15, 0.16, 0.36)):
        pot((x, y, 0), r, h, M["glaze_blue"])
    for s in (-1, 1):
        candle_stand(M, (s * 1.45, 4.55, 0), 1.0, 1, "pewter", 10)
    for w in wins:
        day(w, Y, 9000, 45)
    light("SPOT", (0.5, 3.8, 5.0), 3800, (0.72, 0.88, 1.0), 0.3, (0, 4.4, 0.6), 0.6)
    fill(120, (-0.8, -1.3, 2.6), (0, 4.6, 1.0), (0.62, 0.80, 1.0))
    haze(0.010)
    camera((0.0, -0.6, 1.66), (0.0, 3.9, 1.28), 23.5)


def guild_earth():
    """Under the turf: walls of packed earth and great stones, steps coming down, roots, rune stones in hollows of the wall."""
    random.seed(94)
    M = Materials()
    X, Y, Z = 3.4, 5.4, 2.5
    floor(M, "earth")

    def rough(x, y, z, k=0.16):
        return k * noise.noise(V((x * 0.9, y * 0.9, z * 1.1))) + 0.06 * noise.noise(V((x * 3, y * 3, z * 3)))

    # hollows with a rune stone each, in its own soil
    cut_at = [(-2.35, 1.3), (-1.6, 1.62), (-0.85, 1.3), (-0.1, 1.62), (0.6, 1.3), (-1.6, 0.92), (-0.1, 0.92)]

    def back(x, z):
        q = min(math.hypot((x - a) / 0.25, (z - b) / 0.24) for a, b in cut_at)
        return V((x, Y + rough(x, 0, z) * min(1, max(0.2, q - 0.8)) + 0.42 * math.sqrt(max(0, 1 - q * q)) - 0.35 * max(0, z / Z - 0.8), z))

    for x0, x1, z0, z1, n, k in ((-X - 0.2, 1.08, 0, 2.8, 320, 200), (2.32, X + 0.2, 0, 2.8, 50, 80), (1.08, 2.32, 2.06, 2.8, 50, 30)):  # round the way in
        surface(lambda u, v, x0=x0, x1=x1, z0=z0, z1=z1: back(x0 + (x1 - x0) * u, z0 + (z1 - z0) * v), n, k, M["earth"])
    for s in (-1, 1):
        surface(lambda u, v, s=s: V((s * (X + rough(3 * s, 7 * u, 3 * v) - 0.4 * max(0, v - 0.7)), -1.6 + (Y + 1.9) * u, Z * 1.12 * v)), 80, 36, M["earth"])
    surface(lambda u, v: V((-X - 0.2 + (2 * X + 0.4) * u, -1.6 + (Y + 1.9) * v, Z + 0.05 + rough(6 * u, 7 * v, 9, 0.22))), 60, 60, M["earth"])
    for y in (1.6, 3.3, 5.0):  # props and logs that hold the roof
        log((-X, y, Z - 0.1), (X, y, Z - 0.1), 0.13, M["beam"])
        for s in (-1, 1):
            log((s * (X - 0.28), y, 0), (s * (X - 0.28), y, Z - 0.1), 0.12, M["beam"])
    for i in range(24):  # great stones in the walls' foot
        x = -X + 2 * X * (i + 0.5) / 24
        if 0.95 < x < 2.45:
            continue
        s = random.uniform(0.2, 0.36)
        stone((x, Y + random.uniform(-0.08, 0.05), random.choice((0.15, 0.2, 0.52))), (s, s * 0.8, s * 0.8), M[random.choice(("stone", "stone", "stone_red"))])
    for x, z in cut_at:
        lathe([(0.17, 0), (0.1, 0.03), (0.001, 0.045)], (x, Y - 0.0, z - 0.20), M["earth"], wobble=0.2)
        rune_stone(M, (x, Y + 0.02, z - 0.17), "earth", 0.135, random.uniform(-5, 5), -8)
        light("POINT", (x, Y - 0.12, z + 0.06), 1.6, (1.0, 0.62, 0.25), 0.03)
    # the steps down from the day, right
    for i in range(7):
        solid(M["stone"], (1.05, Y - 0.35 + 0.0 * i + 0.0, 0), (2.35, Y - 0.35, 0.0001))
        stone((1.7, Y - 0.35 + 0.3 * i, 0.1 + 0.24 * i), (0.74, 0.27, 0.15), M["stone"], 0.06)
    for s, x in ((-1, 1.05), (1, 2.35)):
        surface(lambda u, v, x=x: V((x, Y - 0.1 + 2.6 * u, 2.6 * v)), 4, 4, M["earth"])
        log((x, Y - 0.16, 0), (x, Y - 0.16, 2.12), 0.11, M["beam"])
    log((0.85, Y - 0.16, 2.14), (2.55, Y - 0.16, 2.14), 0.12, M["beam"])
    sky = flat([(-0.9, 0), (0.9, 0), (0.9, 2.6), (-0.9, 2.6)], (1.7, Y + 2.3, 1.2), 1.0, M["day"], 0.01)
    sky.visible_shadow = False
    light("SPOT", (1.4, Y + 3.2, 4.2), 9000, (1.0, 0.9, 0.7), 0.05, (1.6, Y - 0.6, 0.3), 0.6)
    light("AREA", (1.7, Y + 0.6, 1.6), 40, (0.75, 0.86, 1.0), 0.9, (1.0, 2.0, 0.4))
    roots(M, -2.6, 2.2, 2.9, 4.9, Z + 0.05, 30, 0.75)
    # a flat stone with cut sticks, the mountain's sign, mushrooms
    stone((-0.75, 3.85, 0.27), (0.72, 0.42, 0.30), M["stone"], 0.1)
    stone((-0.75, 3.85, 0.58), (0.86, 0.50, 0.09), M["stone"], 0.07)
    school_sign(M, "earth", (-0.75, 3.27, 0.34), 0.42, "light_earth", 0.03)
    for i in range(7):
        log((-1.25 + 0.05 * i, 3.72, 0.685 + 0.02 * (i % 2)), (-1.2 + 0.05 * i, 4.05, 0.685 + 0.02 * (i % 2)), 0.018, M["pale"])
    bowl((-0.45, 3.8, 0.665), 0.14, 0.09, M["clay"], M["earth"])
    candle(M, (-0.15, 3.85, 0.66), 0.14)
    for _ in range(16):
        x, y = random.choice(((-2.4, 4.7), (-2.0, 4.95), (0.65, 4.85))), random.random()
        px, py, h = x[0] + random.gauss(0, 0.13), x[1] + random.gauss(0, 0.1), random.uniform(0.07, 0.15)
        lathe([(0.012, 0), (0.01, h)], (px, py, 0.0), M["bone"], k=10)
        lathe([(0.001, h - 0.005), (0.045, h - 0.012), (0.04, h + 0.015), (0.001, h + 0.04)], (px, py, 0.0), M["ochre"], k=16)
    pot((-1.95, 3.7, 0), 0.2, 0.36, M["clay"])
    lantern(M, (0.55, 3.25, 1.75), Z - 0.1, 42)
    fill(190, (-1.4, -1.2, 2.1), (-0.6, 4.6, 1.2), (1.0, 0.82, 0.60))
    haze(0.013)
    camera((-0.1, -0.5, 1.55), (0.05, 3.9, 1.14), 23.5)


def guild_body():
    """The healers' house: whitewashed and scrubbed, herbs tied with red wool, a long table with a mortar and bandages, broth."""
    random.seed(95)
    M = Materials()
    X, Y, Z = 3.5, 5.6, 2.5
    floor(M, "slabs")
    win = (0.0, 1.72, 0.8, 0.66)
    log_room(M, X, Y, Z, [win], "white", "lime", 0.14, "beam", (1, 1), roof="board", beams="board", beams_at=(3.25, 4.9), rise=2.4)
    banner(M, (-1.75, Y - 0.15, 2.35), 0.95, 1.2, "cloth_white", "body", "cloth_red", 0.72)
    # the long scrubbed table, front and middle
    long_table(M, -1.35, 1.0, 3.05, 3.8, 0.82, "scrubbed", "beam")
    lathe([(0.001, 0), (0.12, 0), (0.13, 0.03), (0.17, 0.16), (0.19, 0.22), (0.155, 0.22), (0.12, 0.1), (0.001, 0.07)], (-0.2, 3.4, 0.82), M["stone"], wobble=0.02)
    lathe([(0.022, 0), (0.016, 0.16), (0.026, 0.27), (0.001, 0.29)], (-0.2, 3.4, 0.92), M["stone"], tilt=lean(24, "Y"))
    for i in range(3):  # rolls of linen, a pile of it
        log((-1.15 + 0.13 * i, 3.25, 0.87), (-1.15 + 0.13 * i, 3.42, 0.87), 0.052, M["cloth_white"])
    log((-1.085, 3.25, 0.955), (-1.085, 3.42, 0.955), 0.052, M["cloth_white"])
    folded(M, (-0.95, 3.63, 0.82), "cloth_white", 0.34, 0.22, 0.09)
    surface(lambda u, v: V((-0.62 + 0.13 * u, 3.03 - 0.012, 0.83 - 0.42 * v)), 4, 8, M["cloth_white"], 0.004)
    bowl((0.32, 3.4, 0.82), 0.24, 0.12, M["pale"], M["yarrow"])
    for i in range(4):
        a = 0.4 + 1.55 * i
        rune_stone(M, (0.32 + 0.12 * math.cos(a), 3.38 + 0.09 * math.sin(a), 0.905), "body", 0.105, random.uniform(-10, 10), -24)
    for i, m in enumerate(("glass_green", "glass_brown", "glass_blue")):
        bottle((0.70 + 0.10 * i, 3.55, 0.82), 0.038, 0.2 + 0.03 * (i % 2), M[m], M["pale"])
    beam((0.64, 3.2, 0.832), (0.88, 3.24, 0.832), 0.018, 0.004, M["steel"], bevel=0.001)
    # shelves of jars, the hearth with the broth
    for z in (1.2, 1.6, 2.0):
        bracket_shelf(M, 0.85, 3.2, Y - 0.14, z, 0.26, "scrubbed")
        for i in range(8):
            r = 0.09
            x = 1.02 + 0.285 * i
            lathe([(0.001, 0), (r * 0.9, 0), (r, 0.03), (r, 0.16), (r * 0.8, 0.19), (r * 0.85, 0.2), (0.001, 0.2)], (x, Y - 0.28, z + 0.02), M["glaze_white"], k=24)
            ring((x, Y - 0.28, z + 0.13), r * 1.0, 0.006, M["red"])
    hearth(M, (1.95, 4.35), 0.45)
    cauldron(M, (1.95, 4.35, 0.66), 0.22, Z)
    # a clean bed at the left, its red blanket
    block(M["scrubbed"], (-3.1, 4.35, 0.28), (-1.25, 5.15, 0.36), 0.012)
    for x in (-3.05, -1.3):
        for y in (4.4, 5.1):
            block(M["beam"], (x - 0.045, y - 0.045, 0), (x + 0.045, y + 0.045, 0.62 if x < -2 else 0.42), 0.01)
    block(M["cloth_white"], (-3.05, 4.38, 0.36), (-1.3, 5.12, 0.50), 0.05)
    block(M["cloth_white"], (-3.0, 4.5, 0.5), (-2.6, 5.0, 0.62), 0.055)
    draped("blanket", [(-2.4, 4.32, 0.515), (-1.28, 4.32, 0.515), (-1.28, 5.15, 0.515), (-2.4, 5.15, 0.515)], M["cloth_red"], folds=0.025)
    draped("blanket", [(-2.4, 4.30, 0.20), (-1.28, 4.30, 0.20), (-1.28, 4.335, 0.515), (-2.4, 4.335, 0.515)], M["cloth_red"], folds=0.02)
    for i in range(12):
        x = -2.55 + 0.45 * i
        bundle((x, 3.14, Z - 0.05), random.uniform(0.3, 0.42), 0.10, M["herb_dry"], M[("herb", "yarrow", "leaf", "herb_dry")[i % 4]], M["cloth_red"], 60)
    fire_light((1.95, 4.3, 0.6), 70)
    day(win, Y, 9000, 36)
    fill(135, (-0.8, -1.2, 2.3), (-0.1, 4.0, 0.9), (1.0, 0.92, 0.80))
    haze(0.007)
    camera((-0.1, -0.55, 1.62), (0.05, 3.9, 1.18), 23.5)


def guild_spirit():
    """A hall whose roof climbs into the dark: ancestors carved in posts, a wax candle before each, a ring of light on the floor."""
    random.seed(96)
    M = Materials()
    X, Y, Z = 4.0, 7.0, 4.2
    plank_floor(M, X, Y, "tarred", 0.3)
    log_room(M, X, Y, Z, (), "log_black", r=0.16, roof="tarred", beams="tarred", beams_at=(), rise=3.6)
    spots = [(-2.55, 4.05), (-1.75, 5.35), (-0.72, 6.1), (0.72, 6.1), (1.75, 5.35), (2.55, 4.05)]
    for i, (x, y) in enumerate(spots):
        with placed((x, y, 0), (-28, -16, -5, 5, 16, 28)[i] * -1):
            carved_post(M, 0, 0, 2.7 + 0.5 * (i in (2, 3)), 0.20, "board", 10 + i, 1.55)
        d = V((-x, 4.0 - y - 1.2, 0)).normalized() * 0.52
        lathe([(0.001, 0), (0.12, 0), (0.13, 0.3), (0.001, 0.32)], (x + d.x, y + d.y, 0), M["log"])
        for k in range(3):
            taper(M, (x + d.x + 0.055 * (k - 1), y + d.y + 0.03 * (k % 2), 0.31), 0.24 - 0.05 * abs(k - 1), 0.022, 7 if k == 1 else 0, "wax")
    # the ring of candles, the rune stones in its light, the sun's sign on the floor cloth
    cx, cy = 0.0, 3.85
    lathe([(1.18, 0.0), (1.18, 0.025), (0.001, 0.03)], (cx, cy, 0.02), M["cloth_white"], k=60)
    flat([(u - 0.5, 0.5 - v) for u, v in SIGNS["spirit"][0]], (cx, cy, 0.055), 1.35, M["gold"], 0.006, (1, 0, 0), (0, 1, 0))
    for pts in SIGNS["spirit"][1:]:
        flat([(u - 0.5, 0.5 - v) for u, v in pts], (cx, cy, 0.055), 1.35, M["gold"], 0.006, (1, 0, 0), (0, 1, 0))
    for i in range(18):
        a = 2 * math.pi * i / 18
        taper(M, (cx + 1.05 * math.cos(a), cy + 1.0 * math.sin(a), 0.04), random.uniform(0.12, 0.26), 0.022, 2.2 if i % 3 == 0 else 0, "wax")
    for i in range(6):
        a = 2 * math.pi * i / 6 + 0.3
        rune_stone(M, (cx + 0.62 * math.cos(a), cy + 0.58 * math.sin(a), 0.055), "spirit", 0.14, 0, -30)
    school_sign(M, "spirit", (0, Y - 0.22, 3.15), 1.15, "gold", 0.05)
    light("POINT", (cx, cy, 0.75), 42, WARM, 0.35)
    light("POINT", (0, 5.3, 2.5), 22, WARM, 0.4)
    light("SPOT", (0, 5.2, 7.2), 2600, (0.75, 0.85, 1.0), 0.3, (0, 4.0, 0), 0.32)
    fill(45, (-1.4, -1.4, 2.6), (0, 5, 1.4), (0.85, 0.88, 1.0))
    haze(0.022, (-6, -2.4, -0.1), (6, 8.5, 8))
    camera((0.0, -0.75, 1.62), (0.0, 4.4, 1.52), 23.5)


def guild_mind():
    """A low quiet room, near empty: shutters half closed, their stripes of light, a mat, a bowl of still water, stones in a row."""
    random.seed(97)
    M = Materials()
    X, Y, Z = 3.3, 5.4, 2.4
    plank_floor(M, X, Y, "scrubbed", 0.32, "x")
    solid(M["white"], (-X - 0.3, Y, 0), (X + 0.3, Y + 0.3, Z + 0.1)).name = "back"
    wall = bpy.data.objects["back"]
    wins = [(-1.75, 1.45, 0.75, 1.05), (1.75, 1.45, 0.75, 1.05)]
    for s in (-1, 1):
        solid(M["white"], (s * X, -1.6, 0), (s * (X + 0.3), Y + 0.3, Z + 0.1))
    flat_ceiling(M, X, Y, Z, "scrubbed", "beam", 1.15)
    for x, z, w, h in wins:
        cut(wall, solid(M["white"], (x - w / 2, Y - 0.3, z - h / 2), (x + w / 2, Y + 0.6, z + h / 2)))
        sky = flat([(-w, -h), (w, -h), (w, h), (-w, h)], (x, Y + 0.45, z), 1.0, M["sky"], 0.01)
        sky.visible_shadow = False
        for k in range(8):  # slats
            zz = z - h / 2 + h * (k + 0.5) / 8
            beam((x - w / 2, Y + 0.10, zz), (x + w / 2, Y + 0.10, zz), 0.115, 0.014, M["beam"], up=V((0, 0.62, 0.78)), wear=0.001, bevel=0.003)
        for a, b in (((x - w / 2 - 0.07, Y - 0.04, z - h / 2 - 0.07), (x - w / 2, Y + 0.05, z + h / 2 + 0.07)), ((x + w / 2, Y - 0.04, z - h / 2 - 0.07), (x + w / 2 + 0.07, Y + 0.05, z + h / 2 + 0.07)),
                     ((x - w / 2, Y - 0.04, z + h / 2), (x + w / 2, Y + 0.05, z + h / 2 + 0.07)), ((x - w / 2, Y - 0.05, z - h / 2 - 0.07), (x + w / 2, Y + 0.05, z - h / 2))):
            block(M["beam"], a, b, 0.006)
        light("SPOT", (x + 0.75, Y + 2.6, z + 2.1), 9000, (1.0, 0.9, 0.72), 0.012, (x, Y, z), 0.5)
        light("AREA", (x, Y - 0.12, z), 22, (0.75, 0.85, 1.0), 0.7, (x * 0.4, 0, 0.6))
    banner(M, (0, Y - 0.01, 2.12), 0.98, 1.22, "cloth_purple", "mind", "cloth_white", 0.72)
    # the long low shelf, seven stones evenly on it
    block(M["scrubbed"], (-1.45, Y - 0.42, 0.52), (1.45, Y - 0.08, 0.58), 0.01)
    for x in (-1.2, 1.2):
        block(M["scrubbed"], (x - 0.04, Y - 0.40, 0), (x + 0.04, Y - 0.1, 0.52), 0.008)
    for i in range(7):
        rune_stone(M, (-1.2 + 0.4 * i, Y - 0.24, 0.585), "mind", 0.125, 0, -8)
    # the mat, the bowl of still water
    draped("mat", [(-0.95, 2.95, 0.04), (0.95, 2.95, 0.04), (0.95, 4.05, 0.04), (-0.95, 4.05, 0.04)], M["straw"], folds=0.004)
    for k in range(20):
        block(M["straw"], (-0.95, 2.97 + 0.055 * k, 0.045), (0.95, 3.0 + 0.055 * k, 0.055), 0.004)
    lathe([(0.001, 0), (0.18, 0), (0.2, 0.03), (0.36, 0.17), (0.38, 0.22), (0.35, 0.22), (0.3, 0.14), (0.001, 0.08)], (0, 3.6, 0.055), M["clay_dark"], k=60)
    lathe([(0.345, 0.19), (0.001, 0.191)], (0, 3.6, 0.055), M["water"], k=60)
    form(M, 1.55, 2.75, 3.95, 4.28, 0.42, "scrubbed", "scrubbed")
    form(M, -2.75, -1.55, 3.95, 4.28, 0.42, "scrubbed", "scrubbed")
    taper(M, (2.35, 4.1, 0.42), 0.2, 0.022, 8)
    open_book(M, (-2.1, 4.1, 0.42), 0.36, 0.25, 8)
    light("POINT", (0, 3.4, 1.5), 7, (0.68, 0.42, 1.0), 0.3)
    fill(95, (-0.8, -1.2, 2.1), (0, 4.0, 0.8), (0.92, 0.90, 1.0))
    haze(0.011)
    camera((0.0, -0.5, 1.5), (0.0, 3.9, 1.05), 23.5)


# ---------------------------------------------------------------- the halls


def high_seat(M, x, y, z=0.0, mat="board", back=1.75, wide=0.95, posts=True):
    """A carved seat with a high back, horse heads on its posts."""
    block(M[mat], (x - wide / 2, y - 0.3, z + 0.42), (x + wide / 2, y + 0.3, z + 0.5), 0.015)
    block(M[mat], (x - wide / 2, y - 0.28, z), (x + wide / 2, y - 0.22, z + 0.42), 0.01)
    for k in range(4):
        a = x - wide / 2 + wide * k / 4
        block(M[mat], (a + 0.004, y + 0.26, z + 0.4), (a + wide / 4 - 0.004, y + 0.31, z + back - 0.12 + 0.12 * (k in (1, 2))), 0.008)
    for s in (-1, 1):
        px = x + s * (wide / 2 + 0.03)
        block(M["beam"], (px - 0.055, y + 0.22, z), (px + 0.055, y + 0.33, z + back), 0.012)
        block(M["beam"], (px - 0.05, y - 0.32, z), (px + 0.05, y - 0.22, z + 0.82), 0.012)
        block(M[mat], (px - 0.055, y - 0.36, z + 0.80), (px + 0.055, y + 0.25, z + 0.87), 0.012)
        if posts:
            flat([(0, 0), (0.12, 0), (0.12, 0.12), (0.2, 0.24), (0.32, 0.22), (0.34, 0.30), (0.2, 0.42), (0.12, 0.5), (0.1, 0.42), (0.0, 0.34)] if s > 0 else
                 [(0, 0), (-0.12, 0), (-0.12, 0.12), (-0.2, 0.24), (-0.32, 0.22), (-0.34, 0.30), (-0.2, 0.42), (-0.12, 0.5), (-0.1, 0.42), (0.0, 0.34)], (px - s * 0.06, y + 0.25, z + back), 0.95, M[mat], 0.05)
    flat(disc(0.17, 24), (x, y + 0.255, z + back - 0.35), 1.0, M["ochre"], 0.012)
    for k in range(8):
        a = math.pi / 4 * k
        flat([(0.19 * math.cos(a - 0.22), 0.19 * math.sin(a - 0.22)), (0.30 * math.cos(a), 0.30 * math.sin(a)), (0.19 * math.cos(a + 0.22), 0.19 * math.sin(a + 0.22))], (x, y + 0.255, z + back - 0.35), 1.0, M["ochre"], 0.012)


def long_hearth(M, x, y0, y1, w=0.45):
    """A fire down the hall's middle, field stones along it."""
    n = round((y1 - y0) / 0.27)
    for i in range(n + 1):
        for s in (-1, 1):
            k = random.uniform(0.9, 1.15)
            stone((x + s * w, y0 + (y1 - y0) * i / n, 0.1), (0.15 * k, 0.16 * k, 0.13 * k), M[random.choice(("stone", "stone", "stone_red"))])
    for y in (y0 - 0.12, y1 + 0.12):
        for k in range(3):
            stone((x + (k - 1) * 0.3, y, 0.1), (0.16, 0.14, 0.13), M["stone"])
    m = round((y1 - y0) / 0.6)
    for i in range(m):
        y = y0 + (y1 - y0) * (i + 0.5) / m
        coals(M, x, y, 0.03, 0.3, 60, 0)
        for a in (0.4, 2.2, 3.9):
            d = V((math.cos(a), math.sin(a), 0))
            log(V((x, y, 0.27)) + d * 0.03, V((x, y, 0.06)) + d * 0.32, 0.04, M["beam"])
        for _ in range(6):
            flame((x + random.uniform(-0.15, 0.15), y + random.uniform(-0.2, 0.2), 0.08), random.uniform(0.28, 0.55), random.uniform(0.05, 0.085), M["flame"])
        fire_light((x, y, 0.55), 55, 0.13)


def duke_sign(M, at, r, mat="gold", thick=0.02):
    """The duke's sign (tools/textures/duke_sign.py, the gate): a gate under the sky's angle, the sun wheel in it, r its half height."""
    x, y, z = at
    bars = [((-0.86, -0.86), (0.86, -0.86), 0.18), ((-0.9, 0.4), (0, 0.86), 0.18), ((0.9, 0.4), (0, 0.86), 0.18), ((-0.2, -0.12), (0.2, -0.12), 0.09), ((0, -0.32), (0, 0.08), 0.09)]
    for s in (-1, 1):
        bars += [((s * 0.6, -0.8), (s * 0.6, 0.26), 0.2), ((s * 0.42, 0.3), (s * 0.78, 0.3), 0.14)]
    for k, (p, q, w) in enumerate(bars):
        flat(stroke([p, q], w), (x, y - 0.0005 * k, z), r, M[mat], thick)
    ring((x, y - thick / 2, z - 0.12 * r), 0.24 * r, 0.065 * r, M[mat], facing=(0, 1, 0))


def arcade(M, y, x, spring, rise, n=17):
    """A round arch of brick and white stones across the hall at y, from pillar to pillar at +-x."""
    pts = [(-x * math.cos(math.pi * i / n), spring + rise * math.sin(math.pi * i / n)) for i in range(n + 1)]
    for i, ((x0, z0), (x1, z1)) in enumerate(zip(pts, pts[1:])):
        up = V((-(z1 - z0), 0, x1 - x0)).normalized()
        beam((x0, y, z0), (x1, y, z1), 0.4, 0.36, M["lime" if i % 2 else "brick_dark"], up=up, wear=0.002, bevel=0.012)


def hall_duke():
    """The duke's hall (plan duke-stone-castle): field stones and brick, white pillars under round arches, a painted beam
    ceiling, the duke's sign in gold over the carved seat and on the hangings, the fire down its middle and the hounds."""
    random.seed(101)
    M = Materials()
    X, Y, Z = 4.4, 8.4, 4.35
    floor(M, "slabs")
    straw_on(M["straw"], -3.6, 3.6, 0.8, 7, 500)
    wins = [(s * 3.3, 2.45, 0.85, 1.9) for s in (-1, 1)]
    wall = solid(M["brick"], (-X - 0.3, Y, 0), (X + 0.3, Y + 0.5, Z + 0.3))
    cutters = []
    for x, z, w, h in wins:
        cutters.append(flat(arched(w, h), (x, Y + 0.7, z - h / 2), 1.0, M["brick"], 0.9))
        sky = flat(arched(w * 1.1, h * 1.1), (x, Y + 0.42, z - h / 2 - 0.03), 1.0, M["sky"], 0.01)
        sky.visible_shadow = False
        for k in (1, 2):
            u = x - w / 2 + w * k / 3
            block(M["iron"], (u - 0.01, Y + 0.3, z - h / 2), (u + 0.01, Y + 0.316, z + h / 2 - 0.03), 0.002)
        for k in range(1, 7):
            v = z - h / 2 + 0.27 * k
            block(M["iron"], (x - w / 2, Y + 0.3, v - 0.008), (x + w / 2, Y + 0.312, v + 0.008), 0.002)
    cut(wall, *cutters)
    solid(M["lime"], (-X, Y - 0.03, 3.72), (X, Y, 3.98))  # a white band under the ceiling
    for s in (-1, 1):
        solid(M["brick"], (s * X, -2, 0), (s * (X + 0.3), Y + 0.3, Z + 0.1))
        field_wall(M, (s * X, -0.5), (s * X, Y), lambda t: 1.35, 0.3)
    field_wall(M, (-X, Y), (X, Y), lambda t: 1.35, 0.3)
    flat_ceiling(M, X, Y, Z, "board", "beam", 0.95)
    y = 0.85
    while y < Y - 0.2:  # the joists' fronts painted: red and gold diamonds
        for k in range(-13, 14):
            flat([(-0.5, 0), (0, -0.5), (0.5, 0), (0, 0.5)], (k * 0.33, y - 0.087, Z - 0.09), 0.14, M["ochre" if k % 2 else "red"], 0.004)
        y += 0.95
    for y in (3.0, 4.9, 6.8):
        arcade(M, y, 2.35, 2.72, 1.3)
        for s in (-1, 1):
            x = s * 2.35
            lathe([(0.3, 0.0), (0.3, 0.16), (0.25, 0.22), (0.2, 0.3), (0.19, 2.3), (0.2, 2.36), (0.27, 2.5), (0.3, 2.56), (0.3, 2.66), (0.001, 2.66)], (x, y, 0), pale_stone(), 32)
            block(M["lime"], (x - 0.3, y - 0.27, 2.64), (x + 0.3, y + 0.27, 2.76), 0.015)
            for z in (0.33, 2.28):
                ring((x, y, z), 0.2, 0.022, M["gold"])
            i = int(y)
            round_shield(M, (x, y - 0.24, 1.72), 0.33, ("red", "ochre", "blue")[i % 3], ("rays", "half", "rays")[i % 3], sign_mat=("chalk", "red", "chalk")[i % 3])
            for d in (-1, 1):
                spear(M, (x + d * 0.36, y - 0.22, 0.85), (x - d * 0.36, y - 0.24, 2.6), 0.015)
    block(M["slabs"], (-1.95, 6.95, 0), (1.95, Y, 0.2), 0.02)  # the dais
    block(M["slabs"], (-1.4, 6.6, 0), (1.4, 6.95, 0.1), 0.02)
    high_seat(M, 0, 7.65, 0.2, "board", 1.7, 1.05)
    draped("seat", [(-0.5, 7.33, 0.72), (0.5, 7.33, 0.72), (0.5, 7.9, 0.72), (-0.5, 7.9, 0.72)], M["cloth_red"], folds=0.012)
    for s in (-1, 1):
        banner(M, (s * 1.5, Y - 0.1, 3.5), 0.95, 2.3, "cloth_red", rod="board")
        duke_sign(M, (s * 1.5, Y - 0.18, 2.5), 0.34, "gold", 0.01)
    flat(disc(0.66, 48), (0, Y - 0.1, 2.85), 1.0, M["red"], 0.05)
    ring((0, Y - 0.16, 2.85), 0.66, 0.035, M["gold"], facing=(0, 1, 0))
    duke_sign(M, (0, Y - 0.16, 2.85), 0.5)
    long_hearth(M, 0, 3.3, 5.5)
    animal("dog_laika", "dog_laika", (-1.35, 3.75, 0), 60, 0.62, "idle", 20)
    animal("dog_laika", "dog_laika", (1.45, 4.35, 0), -70, 0.60, "idle", 70)
    for s in (-1, 1):  # tables along the walls
        long_table(M, *sorted((s * 2.85, s * 3.5)), 3.4, 6.6, 0.78)
        form(M, *sorted((s * 3.65, s * 3.95)), 3.4, 6.6, 0.45)
        for y in (3.9, 4.6, 5.4, 6.1):
            mug(M, (s * 3.05, y, 0.78), 0.055, 0.14, "brass", 3.0)
    draped("carpet", [(-0.62, 5.85, 0.02), (0.62, 5.85, 0.02), (0.62, 6.62, 0.02), (-0.62, 6.62, 0.02)], M["cloth_red"], folds=0.004)
    for s in (-1, 1):
        candle_stand(M, (s * 1.12, 7.05, 0.2), 1.0, 5, "brass", 24)
    chandelier(M, (0, 5.6, 3.3), 0.62, Z, 12, "brass", 80)
    fire_light((0, 2.7, 0.8), 60, 0.25)
    light("POINT", (0, 7.1, 2.1), 45, WARM, 0.25)
    for w in wins:
        day(w, Y, 5000, 40, from_x=-0.4)
    fill(120, (-1.4, -1.4, 2.8), (0, 5.4, 1.5))
    haze(0.010, (-6, -2.4, -0.1), (6, 9.5, 6.6))
    camera((0.0, -0.75, 1.72), (0.0, 4.9, 1.58), 23.5)


def hall_chief():
    """The bajoras' hall: long, low and smoky under thatch; a carved high seat with a bear's
    hide on a dais, red hangings, painted shields, spears in the corners, furs, a table with brass and silver."""
    random.seed(102)
    M = Materials()
    X, Y, Z = 3.9, 6.6, 2.35
    plank_floor(M, X, Y, "board", 0.34)
    straw_on(M["straw"], -X, X, 0.6, Y, 700, 0.035)
    log_room(M, X, Y, Z, (), "log", r=0.15, roof="straw", beams="beam", beams_at=(1.9, 3.6, 5.3), rise=2.6)
    for s in (-1, 1):  # poles that hold the thatch
        for k in range(6):
            t = (k + 0.7) / 6
            log((s * (X + 0.05) * (1 - t), -1.4, Z + 0.17 + 2.55 * t), (s * (X + 0.05) * (1 - t), Y, Z + 0.17 + 2.55 * t), 0.045, M["beam"])
    block(M["board"], (-0.65, 4.95, 0.03), (1.75, Y - 0.1, 0.16), 0.02)  # the dais
    high_seat(M, 0.55, 5.75, 0.0, "board", 1.72, 1.15)
    for x in (-0.62, 1.72):
        banner(M, (x, Y - 0.17, 2.28), 0.62, 1.55, "wool")
    fur_throw(M, [(-0.05, 5.42, 0.52), (1.15, 5.42, 0.52), (1.15, 5.95, 0.52), (-0.05, 5.95, 0.52)], "fur_dark", 8000, 0.0, 0.07)
    fur_throw(M, [(-0.02, 5.90, 1.62), (1.12, 5.90, 1.62), (1.12, 5.96, 0.52), (-0.02, 5.96, 0.52)], "fur_dark", 9000, 0.0, 0.07)
    fur_throw(M, [(0.0, 5.0, 0.03), (1.1, 5.0, 0.03), (1.1, 5.43, 0.50), (0.0, 5.43, 0.50)], "fur_dark", 7000, 0.0, 0.07)
    # the bear's head over the back
    for c, r in (((0.55, 5.78, 1.78), (0.19, 0.17, 0.16)), ((0.55, 5.62, 1.72), (0.095, 0.13, 0.08)), ((0.41, 5.82, 1.93), (0.06, 0.04, 0.06)), ((0.69, 5.82, 1.93), (0.06, 0.04, 0.06))):
        ball(c, r, M["fur_dark"])
        lines = []
        for _ in range(1500):
            n = V((random.gauss(0, 1), random.gauss(0, 1), random.gauss(0, 1))).normalized()
            p = V(c) + V((n.x * r[0], n.y * r[1], n.z * r[2]))
            lines.append((p, p + n * 0.02 + V((0, 0.018, 0.006))))
        strands("hair", lines, M["fur_dark"], 0.002)
    ball((0.55, 5.49, 1.75), (0.035, 0.022, 0.026), M["black"], 14)
    for s in (-1, 1):
        ball((0.55 + s * 0.075, 5.635, 1.80), (0.014, 0.012, 0.014), M["glass_brown"], 10)
    hearth(M, (-0.85, 3.7), 0.6)
    cauldron(M, (-0.85, 3.7, 0.78), 0.24, Z)
    # spears in the corners, used; plain shields on the floor against the wall
    for i in range(6):
        spear(M, (-2.35 - 0.12 * i, 5.35 + 0.1 * (i % 3), 0), (-2.65 - 0.10 * i, 6.35, 2.35 + 0.1 * (i % 3)), 0.017, "board", 0.32)
    for i in range(5):
        spear(M, (2.5 + 0.12 * i, 5.35 + 0.1 * (i % 3), 0), (2.75 + 0.10 * i, 6.35, 2.3 + 0.1 * (i % 3)), 0.017, "board", 0.32)
    round_shield(M, (-1.65, 6.1, 0.42), 0.42, "red", "half", 0, lean(-14), "chalk")
    round_shield(M, (2.05, 6.05, 0.42), 0.42, "blue", "rays", 0, lean(-14), "ochre")
    round_shield(M, (-2.35, 5.55, 0.40), 0.40, "ochre", "half", 12, lean(-14), "red")
    bench(M, 3.0, 5.0, -2.35, 0.5, 0.45, "board", "y")
    fur_throw(M, [(-2.62, 3.1, 0.49), (-2.08, 3.1, 0.49), (-2.08, 4.6, 0.49), (-2.62, 4.6, 0.49)], "fur_grey", 8000, 0.05, 0.06)
    long_table(M, 1.75, 2.45, 3.0, 4.55, 0.78)
    fur_throw(M, [(1.72, 3.55, 0.785), (2.48, 3.55, 0.785), (2.48, 4.1, 0.785), (1.72, 4.1, 0.785)], "fur_brown", 5000, 0.02, 0.04)
    jug((2.05, 3.25, 0.78), 0.1, 0.3, M["brass"], 3.4)
    for x, y in ((1.9, 3.5), (2.28, 3.42), (2.0, 4.3), (2.3, 4.25)):
        lathe([(0.001, 0), (0.04, 0), (0.045, 0.01), (0.014, 0.03), (0.016, 0.07), (0.05, 0.10), (0.056, 0.17), (0.05, 0.17), (0.001, 0.1)], (x, y, 0.80), M["pewter"], k=24)
    plate(M, (2.12, 3.82, 0.81), 0.17, "brass")
    loaf(M, (2.12, 3.82, 0.83), 0.13)
    form(M, 2.6, 2.95, 3.0, 4.55, 0.45)
    for x in (-2.0, -1.65, 1.95, 2.3):
        ham(M, x, 3.6, Z - 0.17, 0.85)
    fish_string(M, 1.6, 3.55, Z - 0.05, 6, 0.26, 0.085)
    horn = [(-0.35, 0), (-0.2, -0.13), (0.05, -0.18), (0.28, -0.08), (0.4, 0.12)]
    rope([(-1.62 + u, Y - 0.24, 1.85 + v) for u, v in horn], 0.032, M["bone"])  # the war horn
    ring((-1.27, Y - 0.24, 1.92), 0.045, 0.012, M["brass"], (0.5, 0, 0.5))
    block(M["beam"], (1.45, 4.75, 0), (1.52, 4.82, 1.2), 0.008)  # a torch by the seat
    lathe([(0.03, 0), (0.05, 0.14), (0.001, 0.15)], (1.485, 4.785, 1.18), M["iron"])
    for _ in range(4):
        flame((1.485 + random.uniform(-0.02, 0.02), 4.785, 1.32), random.uniform(0.18, 0.3), 0.045, M["flame"])
    fire_light((1.485, 4.7, 1.55), 45, 0.08)
    fire_light((-0.85, 3.65, 0.7), 80, 0.15)
    fire_light((-0.8, 3.1, 0.8), 35, 0.22)
    light("SPOT", (0.4, 4.1, 5.0), 2200, (0.75, 0.85, 1.0), 0.3, (-0.85, 3.7, 0.4), 0.5)
    light("SPOT", (0.4, 2.6, 2.2), 170, (1.0, 0.86, 0.66), 0.3, (0.6, 5.7, 1.2), 0.75)  # the seat stands out
    fill(130, (-1.4, -1.3, 2.2), (0, 4.6, 0.9), (0.92, 0.93, 1.0))
    haze(0.013, (-5, -2.2, -0.1), (5, 8, 5.6))
    camera((-0.05, -0.65, 1.56), (0.08, 4.0, 1.16), 23.5)


def terem():
    """The boyar's upper room: honey logs, bright carved windows, a tiled stove in the corner, red cloths, a brass scale, a perch."""
    random.seed(103)
    M = Materials()
    X, Y, Z = 3.8, 5.9, 2.85
    plank_floor(M, X, Y, "scrubbed", 0.28)
    wins = [(-1.75, 1.72, 0.72, 0.95), (-0.35, 1.72, 0.72, 0.95), (1.05, 1.72, 0.72, 0.95)]
    izba_room(M, X, Y, Z, wins, wood="log_honey", boards="board_honey")
    for x in (-1.05, 0.35):  # painted flowers between the windows
        flower_painted(M, (x, Y - 0.17, 2.0), 0.14, col="red", heart="ochre")
    tile_stove(M, 1.85, 3.35, 4.55, Y - 0.1, 2.35, 0.215, "glaze_blue", "glaze_white")
    # the long bench under the windows, its red cloths
    form(M, -3.3, 1.55, Y - 0.72, Y - 0.17, 0.46, "board_honey", "board_honey")
    for x0, x1 in ((-3.2, -1.3), (-0.95, 1.5)):
        draped("cloth", [(x0, Y - 0.75, 0.48), (x1, Y - 0.75, 0.48), (x1, Y - 0.2, 0.48), (x0, Y - 0.2, 0.48)], M["cloth_red"], folds=0.01)
        draped("cloth", [(x0, Y - 0.77, 0.14), (x1, Y - 0.77, 0.14), (x1, Y - 0.755, 0.475), (x0, Y - 0.755, 0.475)], M["cloth_red"], folds=0.02)
        block(M["gold"], (x0, Y - 0.79, 0.14), (x1, Y - 0.775, 0.18), 0.003)
    # the table: a cloth, the scale among cups, a dish of apples, a charter
    long_table(M, -1.55, 0.95, 3.35, 4.15, 0.78, "board_honey", "board_honey")
    draped("cloth", [(-1.6, 3.3, 0.79), (1.0, 3.3, 0.79), (1.0, 4.2, 0.79), (-1.6, 4.2, 0.79)], M["cloth_white"], folds=0.006)
    draped("cloth", [(-1.6, 3.28, 0.45), (1.0, 3.28, 0.45), (1.0, 3.30, 0.79), (-1.6, 3.30, 0.79)], M["cloth_white"], folds=0.03)
    surface(lambda u, v: V((-1.6 + 2.6 * u, 3.238 - 0.004 * math.sin(u * 60), 0.50 + 0.07 * v)), 90, 2, M["cloth_red"], 0.003)
    scales(M, (-0.35, 3.75, 0.795), 0.52, 0.26, "brass")
    for x, y in ((-1.3, 3.6), (-0.95, 3.95), (0.2, 3.95), (0.72, 3.62)):
        lathe([(0.001, 0), (0.045, 0), (0.05, 0.01), (0.012, 0.03), (0.014, 0.08), (0.05, 0.12), (0.058, 0.18), (0.052, 0.18), (0.001, 0.11)], (x, y, 0.795), M["gold"], k=24)
    bowl((0.38, 3.65, 0.795), 0.15, 0.10, M["gold"])
    for i in range(9):
        a, q = 2.4 * i, 0.035 * math.sqrt(i)
        ball((0.38 + q * math.cos(a), 3.65 + q * math.sin(a), 0.89 + 0.007 * (9 - i)), 0.037, M["red" if i % 3 else "ochre"], 14)
    with placed((-0.98, 3.55, 0.797), 8):
        block(M["paper"], (-0.17, -0.11, 0), (0.17, 0.11, 0.004), 0.001)
        for k in range(6):
            block(M["ink"], (-0.14, 0.075 - 0.028 * k, 0.004), (0.14 - 0.05 * (k % 3), 0.081 - 0.028 * k, 0.005), 0.0005)
        ball((0.12, -0.09, 0.008), (0.022, 0.022, 0.008), M["red"], 12)
    # the falcon's perch, empty; a carved chair, a painted chest
    px, py = 1.38, 4.55
    lathe([(0.001, 0), (0.17, 0), (0.18, 0.03), (0.04, 0.07), (0.025, 0.12), (0.022, 1.0), (0.04, 1.03), (0.022, 1.06), (0.022, 1.18), (0.001, 1.2)], (px, py, 0.03), M["red"])
    log((px - 0.24, py, 1.24), (px + 0.24, py, 1.24), 0.035, M["leather"])
    rope([(px + 0.16, py - 0.03, 1.24), (px + 0.19, py - 0.05, 1.05), (px + 0.15, py - 0.05, 0.86)], 0.008, M["leather_dark"])
    ball((px + 0.15, py - 0.05, 0.84), 0.018, M["gold"], 12)
    chest(M, (-2.55, 4.35, 0.03), 0.85, 0.5, 0.52, 18, "red", "gold")
    draped("carpet", [(-1.9, 2.3, 0.035), (1.5, 2.3, 0.035), (1.5, 4.6, 0.035), (-1.9, 4.6, 0.035)], M["wool"], folds=0.004)
    chandelier(M, (-0.3, 4.2, 2.12), 0.42, Z - 0.1, 8, "gold", 70)
    for w in wins:
        day(w, Y, 9000, 34)
    fill(165, (-0.6, -1.2, 2.4), (0.0, 4.4, 1.2), (1.0, 0.90, 0.75))
    haze(0.005)
    camera((-0.05, -0.55, 1.62), (0.08, 3.9, 1.24), 23.5)


def hall_commander():
    """The commander's hall: whitewashed brick vaults, cold and clean; the high table under the black cross in its ring, white cloaks."""
    random.seed(104)
    M = Materials()
    X, Y, Z = 3.8, 7.2, 2.5
    floor(M, "slabs")
    wins = [(-2.35, 2.25, 0.6, 1.35), (2.35, 2.25, 0.6, 1.35)]
    brick_room(M, X, Y, Z, "brick_white", wins, "white", "brick_white", 1.6, (1.2, 3.2, 5.2, 7.1))
    order_mark(M, (0, Y - 0.01, 2.55), 0.92, "ink", 0.015)
    solid(M["slabs"], (-2.9, 5.0, 0), (2.9, Y, 0.17))
    # the high table, bare and straight
    long_table(M, -1.75, 1.75, 5.55, 6.25, 0.97, "frame", "frame")
    draped("cloth", [(-0.55, 5.53, 0.98), (0.55, 5.53, 0.98), (0.55, 6.27, 0.98), (-0.55, 6.27, 0.98)], M["cloth_white"], folds=0.004)
    draped("cloth", [(-0.55, 5.51, 0.42), (0.55, 5.51, 0.42), (0.55, 5.53, 0.98), (-0.55, 5.53, 0.98)], M["cloth_white"], folds=0.008)
    order_mark(M, (0, 5.485, 0.72), 0.17)
    for s in (-1, 1):
        candle(M, (s * 0.42, 5.9, 0.99), 0.24)
    open_book(M, (1.25, 5.85, 0.975), 0.46, 0.32, -4)
    bottle((0.88, 5.95, 0.97), 0.035, 0.08, M["ink"])
    feather(M, (0.88, 5.95, 1.27), 0.26, 20)
    for i in range(3):
        scroll(M, (-1.2 + 0.03 * i, 5.75 + 0.09 * i, 0.975), 0.34, 0.024, 4)
    for x in (-1.0, 0.0, 1.0):  # chairs behind it, one higher
        h = 1.95 if x == 0 else 1.55
        block(M["frame"], (x - 0.28, 6.72, 0.17), (x + 0.28, 6.78, h), 0.012)
        for s in (-1, 1):
            block(M["frame"], (x + s * 0.28 - 0.03, 6.70, 0.17), (x + s * 0.28 + 0.03, 6.8, h + 0.1), 0.01)
    # white cloaks on marked pegs, left and right; the sword rack
    for s in (-1, 1):
        for i, y in enumerate((4.6, 5.75, 6.45)):
            with placed((s * (X - 0.01), y, 0), -90 if s > 0 else 90):
                block(M["frame"], (-0.25, -0.03, 1.88), (0.25, 0.0, 1.98), 0.005)
                beam((0, 0, 1.92), (0, -0.13, 1.96), 0.025, 0.025, M["frame"])
                cloak(M, (0, -0.05, 1.9), "cloth_white", 0.5, 1.35)
                order_mark(M, (0.02, -0.165, 1.35), 0.10, thick=0.006)
                for k in range(i + 1):
                    block(M["ink"], (-0.012 + (k - i / 2) * 0.05, -0.008, 2.04), (0.004 + (k - i / 2) * 0.05, 0.0, 2.14), 0.001)
    rx, ry = 1.75, 4.2
    for z in (0.35, 0.85):
        block(M["frame"], (rx - 0.55, ry - 0.05, z), (rx + 0.55, ry + 0.05, z + 0.07), 0.01)
    for s in (-1, 1):
        block(M["frame"], (rx + s * 0.55 - 0.04, ry - 0.2, 0), (rx + s * 0.55 + 0.04, ry + 0.2, 0.07), 0.01)
        block(M["frame"], (rx + s * 0.55 - 0.035, ry - 0.045, 0), (rx + s * 0.55 + 0.035, ry + 0.045, 1.0), 0.01)
    for i in range(6):
        sword(M, (rx - 0.42 + 0.168 * i, ry - 0.09, 0.98), 1.12, hilt="brass")
    heater(M, (-1.75, 4.35, 0.46), 0.72, "chalk", "ink", lean(-16), 10)
    beam((-1.75, 4.45, 0.72), (-1.75, 4.95, 0.17), 0.05, 0.05, M["frame"])  # its prop
    helm(M, (-1.2, 4.35, 0.0), 0.15, "pot")
    for w in wins:
        day(w, Y, 11000, 60, from_x=-0.4)
    fill(190, (-0.6, -1.4, 2.8), (0, 5.0, 1.3), (0.86, 0.92, 1.0))
    haze(0.007, (-5, -2.2, -0.1), (5, 8.5, 5.5))
    camera((0.0, -0.7, 1.66), (0.0, 4.6, 1.42), 23.5)


# ---------------------------------------------------------------- the others


def herb_house():
    """The herb woman's house: roots, bark and dried heads so low you stoop, pots of every size at the hearth, each with its spoon."""
    random.seed(111)
    M = Materials()
    X, Y, Z = 3.3, 5.3, 2.2
    floor(M)
    straw_on(M["straw"], -X, X, 0.6, Y, 500)
    win = (-1.35, 1.45, 0.62, 0.56)
    log_room(M, X, Y, Z, [win], beams_at=(1.75, 3.1, 4.3), rise=2.4)
    kinds = ("herb", "herb_dry", "yarrow", "leaf", "herb", "fern")
    for row, (y, n) in enumerate(((3.0, 13), (4.2, 12), (4.95, 11))):
        for i in range(n):
            x = -2.7 + 5.4 * (i + 0.5 * (row % 2)) / n
            if row == 0 and abs(x - 0.9) < 0.25:
                continue
            bundle((x, y, Z - 0.03 + 0.05 * (row == 2)), random.uniform(0.32, 0.58), random.uniform(0.09, 0.13), M["herb_dry"], M[kinds[(i * 5 + row) % 6]], M["wool"], 44, 2)
    for x in (-2.3, -0.65, 1.75):  # strings of roots
        for k in range(6):
            z = Z - 0.15 - 0.085 * k
            rope([(x - 0.05, 2.9, z), (x, 2.88, z - 0.04), (x + 0.05 + 0.02 * (k % 2), 2.9, z - 0.13)], 0.017, M["pale"])
        rope([(x, 2.92, Z), (x + 0.005, 2.92, Z - 0.3), (x, 2.92, Z - 0.68)], 0.005, M["flax"])
    # the hearth, pots all round it with spoons in them
    hx, hy = 0.95, 3.95
    hearth(M, (hx, hy), 0.48)
    cauldron(M, (hx, hy, 0.70), 0.23, Z)
    for a, r, h in ((195, 0.13, 0.24), (225, 0.17, 0.32), (258, 0.12, 0.2), (290, 0.15, 0.28), (322, 0.11, 0.18), (345, 0.18, 0.36)):
        t = math.radians(a)
        px, py = hx + 0.88 * math.cos(t), hy + 0.80 * math.sin(t)
        pot((px, py, 0), r, h, M[random.choice(("clay", "clay_dark", "clay"))])
        lathe([(0.55 * r, 0.8 * h), (0.001, 0.82 * h)], (px, py, 0), M[random.choice(("leaf", "herb", "yarrow"))])
        rope([(px, py, 0.7 * h), (px + 0.03, py - 0.01, h + 0.12), (px + 0.075, py - 0.01, h + 0.22)], 0.011, M["pale"])
    # her table: a knife, a mortar, leaves, mushrooms; shelves of jars
    long_table(M, -1.75, -0.35, 3.45, 4.05, 0.76)
    lathe([(0.001, 0), (0.09, 0), (0.1, 0.03), (0.13, 0.14), (0.14, 0.18), (0.11, 0.18), (0.08, 0.08), (0.001, 0.05)], (-0.65, 3.75, 0.76), M["stone"])
    lathe([(0.018, 0), (0.014, 0.13), (0.022, 0.22), (0.001, 0.24)], (-0.65, 3.75, 0.84), M["stone"], tilt=lean(28, "Y"))
    fern_on(M, -1.6, -1.0, 3.55, 3.95, 0.76, 26, "leaf")
    for i in range(6):
        x, y, h = -1.5 + 0.09 * i, 3.52 + 0.05 * (i % 2), 0.06 + 0.015 * (i % 3)
        lathe([(0.012, 0), (0.010, h)], (x, y, 0.765), M["bone"], k=10)
        lathe([(0.001, h - 0.004), (0.036, h - 0.01), (0.032, h + 0.014), (0.001, h + 0.034)], (x, y, 0.765), M["red" if i < 4 else "ochre"], k=16)
    candle(M, (-1.05, 3.92, 0.76))
    for z in (1.0, 1.42):
        bracket_shelf(M, -0.55, 2.9, Y - 0.12, z, 0.28)
        wares(M, -0.45, 2.8, Y - 0.26, z + 0.022, ("pot", "bottle", "jug", "bowls", "pot", "basket"), 0.24, 0.05)
    for i, x in enumerate((-2.6, -2.15)):
        basket(M, (x, 4.6, 0), 0.22, 0.28, ("leaf", "herb_dry")[i])
    for i in range(7):  # curls of bark on the wall
        surface(lambda u, v, i=i: V((-2.75 + 0.11 * i + 0.045 * math.cos(4.6 * u), Y - 0.2 + 0.045 * math.sin(4.6 * u), 1.75 - 0.42 * v)), 14, 3, M["birch"], 0.004)
    fire_light((hx, hy - 0.05, 0.6), 95)
    fire_light((hx - 0.05, hy - 0.5, 0.75), 40, 0.2)
    day(win, Y, 9000, 20)
    fill(80, (-1.4, -1.2, 2.0), (-0.1, 3.8, 1.0))
    light("POINT", (-0.6, 2.2, 1.4), 16, WARM, 0.3)
    haze(0.013)
    camera((-0.1, -0.5, 1.48), (0.05, 3.9, 1.12), 23.5)


def charm_house():
    """The charm house: scrolls in a honeycomb of clay pipes, cut sticks from the beams, rings and amulets under a sleeping cat."""
    random.seed(112)
    M = Materials()
    X, Y, Z = 3.4, 5.4, 2.45
    plank_floor(M, X, Y, "board", 0.28)
    win = (-2.15, 1.62, 0.6, 0.56)
    log_room(M, X, Y, Z, [win], beams_at=(1.75, 3.15, 4.6), rise=2.5)
    # the honeycomb, a scroll in most of its pipes
    r, x0, z0 = 0.105, -0.95, 0.98
    block(M["beam"], (x0 - 0.18, Y - 0.62, z0 - 0.16), (x0 + 2.42, Y - 0.12, z0 - 0.09), 0.012)
    for x in (x0 - 0.1, x0 + 2.34):
        block(M["beam"], (x - 0.05, Y - 0.6, 0), (x + 0.05, Y - 0.14, z0 - 0.16), 0.012)
    schools = ("fire", "water", "earth", "body", "air", "spirit", "mind")
    for k in range(7):
        for i in range(11 - k % 2):
            x, z = x0 + (2 * i + k % 2) * r * 1.02 + 0.02, z0 + k * r * 1.77 + 0.02
            v = [(rr * math.cos(2 * math.pi * j / 24), y, rr * math.sin(2 * math.pi * j / 24)) for rr, y in ((r * 0.99, 0.4), (r * 0.99, 0.0), (r * 0.84, 0.0), (r * 0.84, 0.4)) for j in range(24)]
            mesh("pipe", v, [[a * 24 + j, a * 24 + (j + 1) % 24, a * 24 + 24 + (j + 1) % 24, a * 24 + 24 + j] for a in range(3) for j in range(24)], M["clay"], matrix=Matrix.Translation(V((x, Y - 0.6, z))))
            flat(disc(r * 0.86, 16), (x, Y - 0.24, z), 1.0, M["black"], 0.004)
            if random.random() < 0.8:
                y = Y - 0.66 - random.uniform(0, 0.07)
                log((x, y, z - 0.02), (x, y + 0.3, z - 0.02), 0.052, M["paper"])
                ring((x, y + 0.02, z - 0.02), 0.053, 0.005, M[random.choice(("red", "blue", "gold", "green"))], (0, 1, 0))
                flat(disc(0.02, 12), (x, y - 0.002, z - 0.02), 1.0, M["ink"], 0.002)
    # bundles of cut sticks from the beams
    for i, x in enumerate((-1.85, -1.3, -0.75, 0.3, 0.85, 1.75, 2.25)):
        y = 3.02
        for _ in range(13):
            a, q = random.uniform(0, 6.3), 0.05 * math.sqrt(random.random())
            ln = random.uniform(0.32, 0.42)
            p = V((x + q * math.cos(a), y + q * math.sin(a), Z - 0.16))
            log(p, p - UP * ln, 0.0125, M[random.choice(("pale", "birch", "board"))])
        for dz in (0.24, 0.42):
            ring((x, y, Z - dz), 0.062, 0.008, M[("cloth_red", "cloth_blue", "cloth_green", "cloth_ochre")[i % 4]])
        rope([(x, y, Z), (x + 0.01, y, Z - 0.1), (x, y, Z - 0.24)], 0.006, M["flax"])
    # the counter: a cloth, trays of rings and amulets, the cat among them
    counter(M, -1.05, 1.75, 3.45, 0.68, 0.92, "beam", "board")
    draped("cloth", [(-0.75, 3.16, 0.925), (1.35, 3.16, 0.925), (1.35, 3.72, 0.925), (-0.75, 3.72, 0.925)], M["cloth_purple"], folds=0.006)
    cat(M, (0.28, 3.46, 0.932), 24, "fur_grey", 1.15)
    for i in range(14):
        x, y = (-0.62 + 0.085 * (i % 7), 3.28 + 0.10 * (i // 7))
        ring((x, y, 0.945), 0.022, 0.005, M["gold" if i % 3 else "steel"], (0.2, -0.5, 1))
        if i % 2:
            ball((x, y - 0.022, 0.952), 0.009, M[("glass_blue", "amber", "glaze_green")[i % 3]], 10)
    for i in range(5):  # amulets on their cords, laid out
        x = 0.78 + 0.13 * i
        rope([(x - 0.035, 3.62, 0.94), (x - 0.04, 3.45, 0.94), (x, 3.33, 0.94), (x + 0.04, 3.45, 0.94), (x + 0.035, 3.62, 0.94)], 0.0035, M["leather_dark"])
        lathe([(0.001, 0), (0.032, 0.002), (0.034, 0.008), (0.001, 0.014)], (x, 3.31, 0.935), M["gold" if i % 2 else "amber"], k=20)
        ball((x, 3.31, 0.95), 0.012, M[("glass_blue", "red", "glaze_green", "amber", "light_mind")[i]], 10)
    lathe([(0.001, 0), (0.09, 0), (0.1, 0.02), (0.03, 0.05), (0.04, 0.08), (0.001, 0.08)], (1.58, 3.45, 0.92), M["brass"])
    ball((1.58, 3.45, 1.11), 0.115, M["glass_blue"], 32)
    # shelves at the sides: potions, runes
    for z in (0.75, 1.15, 1.55, 1.95):
        bracket_shelf(M, 1.72, 3.2, Y - 0.12, z, 0.28)
    for i in range(4):
        rune_stone(M, (1.92 + 0.36 * i, Y - 0.27, 1.172), schools[i], 0.125, 0, -8)
    for i in range(3):
        rune_stone(M, (1.98 + 0.42 * i, Y - 0.27, 1.572), schools[4 + i], 0.125, 0, -8)
    wares(M, 1.8, 3.1, Y - 0.26, 1.972, ("bottle",), 0.22, 0)
    wares(M, 1.8, 3.1, Y - 0.26, 0.772, ("bottle", "box", "pot"), 0.24, 0)
    lantern(M, (-0.35, 3.2, 1.72), Z, 38)
    lantern(M, (1.35, 3.2, 1.80), Z, 34)
    day(win, Y, 8000, 22)
    fill(90, (-0.8, -1.2, 2.2), (0.2, 3.8, 1.0))
    haze(0.009)
    camera((-0.05, -0.45, 1.6), (0.10, 3.9, 1.14), 23.5)


def scriptorium():
    """Ambrosius' writing room: sloped desks under a row of small windows, ink horns, skins on their frames, chained books."""
    random.seed(113)
    M = Materials()
    X, Y, Z = 3.6, 5.6, 2.6
    plank_floor(M, X, Y, "scrubbed", 0.26)
    wins = [(-2.1 + 1.05 * i, 1.78, 0.55, 0.72) for i in range(4)]
    frame_room(M, X, Y, Z, wins, posts=[-3.51, -2.62, -1.575, -0.525, 0.525, 1.575, 3.51], brace=False, bars=(2, 3))
    for i, x in enumerate((-1.35, 0.35)):  # the desks
        y = 4.15
        for s in (-1, 1):
            flat([(-0.33, 0), (0.33, 0), (0.33, 1.12), (-0.33, 0.86)], (x + s * 0.55, y, 0.012), 1.0, M["frame"], 0.05, (0, 1, 0))
        with placed((x, y, 1.0), 0, lean(21.5)):
            block(M["scrubbed"], (-0.65, -0.40, 0), (0.65, 0.40, 0.035), 0.008)
            block(M["scrubbed"], (-0.65, -0.42, 0.0), (0.65, -0.38, 0.07), 0.006)
            if i == 0:
                open_book(M, (0.08, 0.02, 0.035), 0.62, 0.44, 2)
            else:
                block(M["paper"], (-0.36, -0.28, 0.035), (0.20, 0.28, 0.040), 0.001)
                for k in range(9):
                    block(M["ink"], (-0.31 + (0.13 if k < 3 else 0), 0.20 - 0.047 * k, 0.040), (0.15 - 0.06 * (k % 3), 0.208 - 0.047 * k, 0.041), 0.0004)
                block(M["red"], (-0.315, 0.10, 0.040), (-0.20, 0.22, 0.042), 0.001)
                block(M["gold"], (-0.285, 0.125, 0.042), (-0.23, 0.195, 0.044), 0.001)
        for k in range(2):  # horns of ink in the desk's edge, a quill
            hx = x + 0.46 + 0.10 * k
            lathe([(0.001, -0.11), (0.012, -0.09), (0.028, 0.02), (0.022, 0.02), (0.001, 0.0)], (hx, y + 0.29, 1.17), M["bone" if k else "ink"], k=16)
        feather(M, (x + 0.52, y + 0.27, 1.44), 0.30, 25)
        stool(M, (x - 0.05, 3.35), 0.52, 0.18, "scrubbed")
        candle(M, (x - 0.52, y + 0.38, 1.17), 0.17)
    # the skin on its frame, right
    with placed((2.05, 4.35, 0), -16):
        for s in (-1, 1):
            log((s * 0.52, 0, 0), (s * 0.52, 0.16, 1.85), 0.032, M["pale"])
            log((-0.6, 0.02 + 0.075 * (s + 1), 0.98 + s * 0.78), (0.6, 0.02 + 0.075 * (s + 1), 0.98 + s * 0.78), 0.032, M["pale"])
        skin = [(0.0, 0.62), (0.2, 0.52), (0.40, 0.60), (0.33, 0.3), (0.36, 0.0), (0.33, -0.3), (0.41, -0.6), (0.2, -0.52), (0.0, -0.6), (-0.2, -0.52), (-0.41, -0.6), (-0.33, -0.3), (-0.36, 0.0), (-0.33, 0.3), (-0.40, 0.60), (-0.2, 0.52)]
        flat(skin, (0, 0.08, 0.99), 1.0, M["paper"], 0.006, (1, 0, 0), (0, 0.085, 1))
        cords = []
        for u, v in skin:
            k = max(abs(u) / 0.5, abs(v) / 0.76)
            cords.append((V((u, 0.08 + 0.085 * v, 0.99 + v)), V((u / k, 0.08 + 0.085 * v / k, 0.99 + v / k))))
        strands("cord", cords, M["flax"], 0.005)
    # the shelf of chained books
    y = Y - 0.04
    for z in (1.18, 1.72):
        bracket_shelf(M, 1.72, 3.45, y, z, 0.3, "frame", "frame")
        books(M, 1.8, 3.4, y - 0.16, z + 0.022, gaps=0.05)
        rope([(1.72, y - 0.33, z - 0.06), (2.6, y - 0.33, z - 0.065), (3.45, y - 0.33, z - 0.06)], 0.009, M["iron"])
        for k in range(8):
            u = 1.9 + 0.2 * k
            rope([(u, y - 0.27, z + 0.10), (u + 0.02, y - 0.36, z + 0.04), (u + 0.03, y - 0.34, z - 0.05)], 0.0045, M["iron"])
            block(M["paper"], (u - 0.045, y - 0.275, z + 0.05), (u - 0.01, y - 0.27, z + 0.10), 0.001)
    long_table(M, 0.95, 2.6, 3.0, 3.5, 0.78, "scrubbed", "frame")
    for i in range(5):
        scroll(M, (1.25 + 0.02 * i, 3.1 + 0.055 * (i % 3), 0.782 + 0.04 * (i // 3)), 0.38, 0.024, 3 * i - 5, ("red", "blue", "red", "green", "blue")[i])
    for i, m in enumerate(("red", "glaze_blue", "ochre", "green")):  # colours in shells
        bowl((1.65 + 0.13 * i, 3.15, 0.782), 0.05, 0.035, M["bone"], M[m])
    for k in range(4):
        with placed((2.3, 3.28, 0.78 + 0.065 * k), 6 * k - 8):
            block(M[("leather", "red", "leather_dark", "green")[k]], (-0.15, -0.2, 0), (0.15, 0.2, 0.06), 0.008)
            block(M["paper"], (-0.14, -0.205, 0.01), (0.145, 0.19, 0.05), 0.002)
    for i in range(3):  # sheets hung to dry
        x = -0.55 + 0.5 * i
        surface(lambda u, v, x=x: V((x + 0.32 * (u - 0.5), 3.0 + 0.02 * math.sin(5 * v), 2.33 - 0.42 * v)), 4, 8, M["paper"], 0.002)
        for k in range(6):
            block(M["ink"], (x - 0.12, 2.985, 2.25 - 0.05 * k), (x + 0.12 - 0.05 * (k % 2), 2.99, 2.257 - 0.05 * k), 0.0005)
    rope([(-1.2, 3.0, 2.36), (0.0, 3.0, 2.33), (1.1, 3.0, 2.36)], 0.004, M["flax"])
    for w in wins:
        day(w, Y, 5500, 20)
    fill(125, (-0.6, -1.2, 2.3), (0.2, 4.0, 1.0), (1.0, 0.92, 0.80))
    haze(0.008)
    camera((-0.05, -0.5, 1.64), (0.08, 3.9, 1.20), 23.5)


def drill_hall():
    """The drill hall: one bare room, a floor of beaten sand, straw men on poles, wooden swords in a rack, tallies in every beam."""
    random.seed(114)
    M = Materials()
    X, Y, Z = 4.1, 6.8, 2.8
    floor(M, "sand")
    straw_on(M["straw"], -2.2, 2.2, 3.3, 5.3, 260, 0.01)
    wins = [(-1.35, 2.18, 0.8, 0.42), (1.35, 2.18, 0.8, 0.42)]
    log_room(M, X, Y, Z, wins, bars=(3, 0), beams_at=(2.6, 4.7), rise=2.6)
    for i, (x, y, t) in enumerate(((-1.35, 4.5, 14), (0.15, 5.1, 0), (1.55, 4.4, -14))):
        straw_man(M, (x, y, 0), t, 1.85)
    # tallies on the beam: fives, cut through
    for g in range(13):
        x = -2.45 + 0.39 * g
        for k in range(4):
            block(M["black"], (x + 0.045 * k, 2.495, Z - 0.02), (x + 0.045 * k + 0.012, 2.505, Z + 0.11), 0.001)
        beam((x - 0.02, 2.494, Z + 0.0), (x + 0.17, 2.494, Z + 0.09), 0.008, 0.013, M["black"], bevel=0.001)
    # the rack of wooden swords, shields over it
    for x0, x1 in ((-2.6, -0.55), (0.75, 2.8)):
        for z in (0.62, 1.12):
            block(M["beam"], (x0, Y - 0.26, z), (x1, Y - 0.17, z + 0.06), 0.008)
        for i in range(7):
            sword(M, (x0 + 0.15 + (x1 - x0 - 0.3) * i / 6, Y - 0.31, 1.22), 1.0, wooden=True)
    for i, x in enumerate((-2.65, 0.0, 2.65)):
        round_shield(M, (x, Y - 0.23, 1.95), 0.33, ("board", "pale", "board")[i], ("half", "rays", "half")[i], sign_mat=("red", "ink", "red")[i])
    # staves in a barrel, a bench with a jug, a ring drawn in the sand
    barrel(M, (2.75, 3.65, 0), 0.3, 0.75, lid=False)
    for i in range(8):
        a = 0.8 * i
        log((2.75 + 0.1 * math.cos(a), 3.65 + 0.1 * math.sin(a), 0.1), (2.75 + 0.24 * math.cos(a), 3.65 + 0.24 * math.sin(a), 1.55 + 0.1 * (i % 3)), 0.017, M["pale"])
    form(M, -3.3, -2.0, 3.35, 3.7, 0.45)
    helm(M, (-2.25, 3.52, 0.53), 0.13)
    bucket(M, (-1.75, 3.55, 0), 0.16, 0.28)
    ring((0.1, 3.3, 0.0), 1.05, 0.013, M["clay_dark"])
    sword(M, (0.62, 3.2, 0.03), 1.0, 0, lean(90) @ lean(55, "Y"), wooden=True)
    for w in wins:
        day(w, Y, 12000, 34)
    fill(150, (-0.8, -1.4, 2.5), (0, 4.6, 0.8), (1.0, 0.88, 0.70))
    light("POINT", (0.0, 3.0, 2.3), 40, WARM, 0.4)
    haze(0.012, (-6, -2.4, -0.1), (6, 8.5, 6))
    camera((0.0, -0.7, 1.62), (0.05, 4.4, 1.18), 23.5)



def steward_tent():
    """The steward's tent on the hill of Vilkakalnis (plan fort-steward): waxed linen over a ridge pole, the day warm through it, a camp
    bed made as if at home, a table with his page book, ink and the tally sticks, a locked chest, his good cloak on a peg."""
    random.seed(77)
    M = Materials()
    X, Y, Z = 2.35, 4.7, 2.75  # half the width, the back, the ridge
    floor(M, "earth")
    straw_on(M["straw"], -X, X, 0.5, Y, 900)
    for s in (-1, 1):
        draped("side", [(0, -1.8, Z), (0, Y, Z), (s * X, Y, 0.0), (s * X, -1.8, 0.0)], M["cloth_white"], folds=0.05, hang=0.0, k=70)
        for y in (0.4, 2.1, 3.8):  # the seams
            beam((s * 0.03, y, Z - 0.035), (s * (X - 0.03), y, 0.02), 0.03, 0.008, M["sack"], bevel=0.001)
        log((s * X * 1.02, Y - 0.1, 0), (-s * 0.12, Y - 0.1, Z + 0.12), 0.04, M["pale"])
    mesh("back", [(-X, Y, 0), (X, Y, 0), (0, Y, Z)], [[0, 1, 2]], M["cloth_white"], smooth=False)
    log((0, -1.8, Z + 0.03), (0, Y + 0.2, Z + 0.03), 0.045, M["pale"])
    draped("band", [(-X * 0.86, Y - 0.03, 0.42), (X * 0.86, Y - 0.03, 0.42), (X * 0.93, Y - 0.03, 0.24), (-X * 0.93, Y - 0.03, 0.24)], M["cloth_red"], folds=0.006)
    # a rug, so that the boots stop there
    draped("rug", [(-0.75, 1.75, 0.03), (0.75, 1.75, 0.03), (0.75, 3.0, 0.03), (-0.75, 3.0, 0.03)], M["wool"], folds=0.012)
    # the camp bed on the left, its linen folded square
    for y in (2.35, 4.25):
        beam((-1.75, y, 0.0), (-1.75, y, 0.42), 0.06, 0.06, M["beam"])
        beam((-0.98, y, 0.0), (-0.98, y, 0.42), 0.06, 0.06, M["beam"])
        beam((-1.8, y, 0.36), (-0.93, y, 0.36), 0.05, 0.07, M["board"])
    block(M["sack"], (-1.76, 2.3, 0.38), (-0.97, 4.3, 0.52), 0.05)
    draped("blanket", [(-1.8, 2.28, 0.55), (-0.93, 2.28, 0.55), (-0.93, 3.6, 0.55), (-1.8, 3.6, 0.55)], M["cloth_blue"], folds=0.012)
    draped("blanket_side", [(-0.925, 2.28, 0.55), (-0.925, 3.6, 0.55), (-0.90, 3.6, 0.26), (-0.90, 2.28, 0.26)], M["cloth_blue"], folds=0.02)
    block(M["cloth_white"], (-1.68, 3.78, 0.52), (-1.05, 4.22, 0.65), 0.06)
    # the table by the back: the page book, ink and quill, scrolls, a candle, the tally sticks
    tx, ty, th = 0.42, 3.75, 0.76
    table(M, (tx, ty), 1.35, 0.7, th)
    open_book(M, (tx - 0.12, ty - 0.08, th + 0.01), 0.5, 0.34, 6)
    lathe([(0.001, 0), (0.035, 0.0), (0.04, 0.03), (0.02, 0.055), (0.022, 0.065), (0.001, 0.06)], (tx + 0.27, ty + 0.06, th + 0.01), M["clay_dark"])
    beam((tx + 0.27, ty + 0.06, th + 0.05), (tx + 0.36, ty + 0.12, th + 0.30), 0.02, 0.004, M["chalk"], bevel=0.001)
    for k, (x, y, turn) in enumerate(((0.44, -0.16, 12), (0.47, -0.09, 20), (-0.5, 0.18, -8))):
        scroll(M, (tx + x, ty + y, th + 0.01), 0.26, 0.02, turn)
    for k in range(6):
        block(M["pale"], (tx - 0.58 + 0.035 * k, ty - 0.2, th + 0.01), (tx - 0.56 + 0.035 * k, ty + 0.04, th + 0.025), 0.002)
    candle(M, (tx + 0.02, ty + 0.24, th + 0.01), 0.18)
    stool(M, (0.3, 3.05), 0.45)
    # the right: the chest with the land's money, his boots side by side, folded cloth, the good cloak
    chest(M, (1.42, 3.0, 0), 0.72, 0.42, 0.42, 90)
    folded(M, (1.42, 3.0, 0.5), "cloth_white")
    for x in (1.0, 1.14):
        lathe([(0.001, 0), (0.05, 0.0), (0.055, 0.05), (0.045, 0.2), (0.055, 0.30), (0.05, 0.30), (0.001, 0.1)], (x, 2.35, 0.02), M["leather_dark"])
        ball((x, 2.27, 0.06), (0.045, 0.09, 0.045), M["leather_dark"])
    log((1.05, Y - 0.35, 0), (1.05, Y - 0.35, 1.5), 0.03, M["pale"])
    beam((0.85, Y - 0.35, 1.45), (1.25, Y - 0.35, 1.45), 0.03, 0.03, M["pale"])
    cloak(M, (1.05, Y - 0.42, 1.44), "cloth_purple", 0.42, 1.0)
    lantern(M, (-0.35, 2.9, 1.72), Z - 0.45, 26)
    # the day through the linen, from the open front too
    light("POINT", (0.0, 2.3, 1.75), 45, (1.0, 0.86, 0.62), 0.35)
    fill(130, (0.0, -1.5, 1.7), (0.0, 3.6, 0.8), (1.0, 0.92, 0.78), 1.8)
    haze(0.010)
    camera((0.0, -0.75, 1.5), (0.02, 3.9, 0.98), 23.5)


def thin_linen():
    """Undyed linen the day shines through: half of what falls on the outside comes out inside."""
    mat = rough_stuff("thin_linen", (0.40, 0.325, 0.215), (0.66, 0.565, 0.41), 2.6, 0.003, 0.95, 150)
    nt = mat.node_tree
    bsdf = next(n for n in nt.nodes if n.type == "BSDF_PRINCIPLED")
    through, mix = nt.nodes.new("ShaderNodeBsdfTranslucent"), nt.nodes.new("ShaderNodeMixShader")
    nt.links.new(bsdf.inputs["Base Color"].links[0].from_socket, through.inputs["Color"])
    mix.inputs[0].default_value = 0.5
    nt.links.new(bsdf.outputs[0], mix.inputs[1])
    nt.links.new(through.outputs[0], mix.inputs[2])
    nt.links.new(mix.outputs[0], next(n for n in nt.nodes if n.type == "OUTPUT_MATERIAL").inputs["Surface"])
    return mat


def training_tent():
    """Gedgaudas' tent in the hill fort (plan training-tent): low linen walls with the sun on them outside, trodden earth, a
    straw man, a rack of wooden swords and round shields, a bench, spears in the corner, his bed of furs."""
    random.seed(127)
    M = Materials()
    M["thin"] = thin_linen()
    X, Y, Z, R = 3.0, 5.3, 1.45, 3.2  # half the width, the back, the walls, the ridge
    floor(M, "earth")
    straw_on(M["straw"], -X, X, 0.8, Y, 420)

    def slack(u, v, amount):  # hung cloth: creases down from where it is tied, a belly between
        return amount * (math.sin(math.pi * v) + 0.22 * math.sin(u * 23) * (1 - 0.5 * v) + 0.12 * math.sin(u * 61 + 3 * v))
    for s in (-1, 1):
        surface(lambda u, v, s=s: V((s * X * (1 - v), -2.2 + (Y + 2.2) * u, Z + (R - Z) * v - slack(u, v, 0.055))), 150, 24, M["thin"])
        surface(lambda u, v, s=s: V((s * (X + 0.07 * (1 - v) + slack(u, v, 0.02)), -2.2 + (Y + 2.2) * u, Z * v)), 150, 12, M["thin"])
        beam((s * (X - 0.015), -2.2, Z - 0.07), (s * (X - 0.015), Y, Z - 0.07), 0.012, 0.13, M["cloth_red"], bevel=0.002)
        for k in range(14):  # diamonds woven in the band
            y = -0.1 + 0.4 * k
            flat([(-0.09, 0), (0, -0.04), (0.09, 0), (0, 0.04)], (s * (X - 0.026), y, Z - 0.07), 1.0, M["cloth_white"], 0.004, (0, 1, 0))
        for y in (1.35, 2.15, 3.7, 4.5):  # the seams between the linen's widths
            beam((s * (X - 0.012), y, 0), (s * (X - 0.012), y, Z), 0.022, 0.006, M["flax"], bevel=0.001)
            rope([(s * X * (1 - v), y, Z + (R - Z) * v - slack((y + 2.2) / (Y + 2.2), v, 0.055) - 0.012) for v in (k / 12 for k in range(13))], 0.011, M["flax"])
        for y in (0.6, 2.9, Y - 0.12):  # posts and rafters
            log((s * (X - 0.08), y, 0), (s * (X - 0.08), y, Z + 0.02), 0.04, M["pale"])
            log((s * (X - 0.06), y, Z - 0.02), (-s * 0.1, y, R - 0.04), 0.035, M["pale"])
    log((0, -2.2, R - 0.07), (0, Y, R - 0.07), 0.05, M["pale"])

    def back(u, v):
        x = 1.04 * X * (2 * u - 1)  # a little past the side walls: no gap in the corners
        top = Z + (R - Z) * (1 - abs(2 * u - 1))
        return V((x, Y + 0.05 * math.sin(u * 40) * (1 - v) * 0.5 + slack(u, v, 0.03), top * v))
    surface(back, 120, 30, M["thin"])
    for x in (-2.0, -1.0, 0.0, 1.0, 2.0):
        log((x, Y - 0.012, 0), (x, Y - 0.012, Z + (R - Z) * (1 - abs(x) / X)), 0.011, M["flax"])
    beam((-X, Y - 0.02, 0.34), (X, Y - 0.02, 0.34), 0.012, 0.13, M["cloth_red"], bevel=0.002)
    for k in range(15):
        flat([(-0.09, 0), (0, -0.04), (0.09, 0), (0, 0.04)], (-2.8 + 0.4 * k, Y - 0.031, 0.34), 1.0, M["cloth_white"], 0.004)
    # the rack before the back wall: wooden swords hung by their guards, shields over and under
    x0, x1, y = -1.35, 0.75, Y - 0.5
    for x in (x0, x1):
        beam((x, y, 0), (x, y, 1.78), 0.07, 0.07, M["beam"])
        beam((x, y - 0.32, 0.03), (x, y + 0.3, 0.03), 0.07, 0.06, M["beam"])
    for z in (1.02, 1.68):
        block(M["beam"], (x0 - 0.12, y - 0.05, z), (x1 + 0.12, y + 0.03, z + 0.06), 0.008)
    for i in range(6):
        sword(M, (x0 + 0.25 + 0.32 * i, y - 0.1, 1.1), 1.0 if i != 4 else 0.8, wooden=True)
    for i, (x, col, sign, ink) in enumerate(((-0.98, "red", "rays", "chalk"), (-0.3, "board", "half", "red"), (0.38, "chalk", "spears", "red"))):
        round_shield(M, (x, y - 0.09, 1.72), 0.29, col, sign, sign_mat=ink)
    # the straw man, a ring trodden round him
    straw_man(M, (1.42, 3.75, 0), -16, 1.8)
    # the bed on the left: a low frame, straw, furs on it
    for yy in (2.35, 4.35):
        beam((-2.75, yy, 0.14), (-1.65, yy, 0.14), 0.1, 0.12, M["board"])
    for x in (-2.75, -1.65):
        beam((x, 2.3, 0.2), (x, 4.4, 0.2), 0.09, 0.12, M["board"])
    block(M["sack"], (-2.7, 2.38, 0.14), (-1.7, 4.32, 0.32), 0.06)
    fur_throw(M, [(-2.74, 2.34, 0.35), (-1.62, 2.34, 0.35), (-1.62, 3.75, 0.35), (-2.74, 3.75, 0.35)], "fur_brown", 9000)
    fur_throw(M, [(-1.60, 2.34, 0.35), (-1.60, 3.75, 0.35), (-1.56, 3.75, 0.12), (-1.56, 2.34, 0.12)], "fur_brown", 2600)
    fur_throw(M, [(-2.7, 3.72, 0.36), (-1.68, 3.72, 0.36), (-1.68, 4.35, 0.42), (-2.7, 4.35, 0.42)], "fur_grey", 4000)
    # the bench on the right, a jug and mug, a strip of linen for knuckles; spears in the corner; a bucket
    form(M, 1.35, 2.7, 2.55, 2.9, 0.45)
    jug((1.62, 2.74, 0.46), 0.085, 0.25, M["clay"], 2.6)
    mug(M, (1.86, 2.68, 0.46), 0.045, 0.11, "pale")
    bolt(M, (2.15, 2.72, 0.5), "cloth_white", 0.22, 0.05)
    for x, lean_x in ((2.32, 0.10), (2.5, 0.02), (2.66, -0.05)):
        spear(M, (x, Y - 0.75, 0), (x + lean_x - 0.15, Y - 0.32, 1.95), 0.016)
    bucket(M, (-1.05, 3.0, 0), 0.16, 0.28)
    sword(M, (0.35, 2.95, 0.03), 1.0, 0, lean(90) @ lean(-62, "Y"), wooden=True)
    ring((0.05, 3.15, 0.0), 0.95, 0.012, M["clay_dark"])
    # the sun on the tent's right side, the sky all round, the open flap behind the camera
    light("SUN", (6, 2, 8), 10, (1.0, 0.80, 0.52), 0.02, (0.6, 2.9, 0))
    for at, power in (((-6, 2.5, 4.0), 330), ((0, Y + 3.5, 2.5), 230)):
        light("AREA", at, power, (0.74, 0.86, 1.0), 4.0, (0, 2.5, 1.2))
    fill(95, (-0.5, -1.4, 2.1), (0.1, 3.6, 0.7), (1.0, 0.92, 0.78), 1.6)
    haze(0.008)
    camera((0.0, -0.75, 1.6), (0.02, 3.9, 1.13), 23.5)


def cave_cell():
    """The cell in the bandits' lair (plan bandit-lair): a hollow in the rock behind a grate of poles, straw and a blanket, a bowl, days counted
    on the wall, light from a torch outside."""
    random.seed(121)
    M = Materials()
    X, Y, Z = 2.5, 4.6, 2.35
    floor(M, "earth")

    def rough(x, y, z, k=0.2):
        return k * noise.noise(V((x * 0.8, y * 0.8, z))) + 0.07 * noise.noise(V((x * 2.7, y * 2.7, z * 2.7)))

    def arch(v):  # the walls lean in towards the roof
        return 0.75 * max(0.0, v - 0.55) ** 1.5

    surface(lambda u, v: V((-X - 0.3 + (2 * X + 0.6) * u, Y + rough(6 * u, 0, 3 * v) - arch(v), Z * 1.12 * v)), 160, 90, M["stone"])
    for s in (-1, 1):
        surface(lambda u, v, s=s: V((s * (X + rough(3 * s, 7 * u, 3 * v) - arch(v)), -1.6 + (Y + 1.9) * u, Z * 1.12 * v)), 130, 70, M["stone"])
    surface(lambda u, v: V((-X - 0.2 + (2 * X + 0.4) * u, -1.6 + (Y + 1.9) * v, Z + rough(6 * u, 7 * v, 9, 0.24))), 90, 90, M["stone"])
    for i in range(26):  # rubble along the walls' foot
        side = random.choice((-1, 0, 1))
        s = random.uniform(0.08, 0.26)
        at = (side * (X - random.uniform(0.0, 0.15)), random.uniform(1.8, Y), s * 0.3) if side else (random.uniform(-X, X), Y - random.uniform(0.0, 0.2), s * 0.3)
        stone(at, (s, s * 0.8, s * 0.7), M["stone"])
    # days counted on the back wall, scratched in fives
    for i in range(31):
        x = 0.35 + 0.05 * i + 0.09 * (i // 5)
        y = Y + rough(6 * (x + X + 0.3) / (2 * X + 0.6), 0, 3 * 0.52) - 0.02
        log((x, y, 1.3), (x + 0.01, y, 1.46), 0.007, M["pale"])
    # straw and a blanket where she sleeps, a bowl and a jug, a bench
    straw_on(M["straw"], -2.2, -0.4, 2.6, 4.2, 2600)
    draped("blanket", ((-2.0, 2.9, 0.16), (-0.6, 2.8, 0.14), (-0.6, 3.9, 0.16), (-2.0, 4.0, 0.2)), M["wool"], folds=0.05)
    bench(M, 0.6, 1.9, 3.7, 0.34, 0.44)
    bowl((0.95, 3.85, 0.45), 0.11, 0.07, M["clay"], M["earth"])
    pot((1.55, 3.88, 0.45), 0.09, 0.22, M["clay"])
    # the grate, standing open to the left: poles bound with rope
    for i in range(6):
        x = 1.0 + 0.2 * i
        log((x, 1.62, 0), (x + 0.01, 1.62, Z), 0.04, M["beam"])
    for z in (0.5, 1.75):
        log((0.9, 1.56, z), (2.6, 1.56, z), 0.045, M["beam"])
    log((-X, 1.65, Z - 0.12), (X, 1.65, Z - 0.12), 0.11, M["beam"])
    log((0.86, 1.65, 0), (0.86, 1.65, Z - 0.1), 0.1, M["beam"])
    light("POINT", (-1.6, 0.4, 1.9), 95, (1.0, 0.58, 0.24), 0.08)
    lantern(M, (0.1, 3.2, 1.75), Z - 0.1, 30)
    fill(120, (-0.8, -1.2, 2.0), (0.0, 4.4, 1.0), (0.80, 0.80, 0.88))
    haze(0.012)
    camera((-0.25, -0.75, 1.5), (0.05, 3.9, 1.0), 24)


SCENES = {f.__name__: f for f in (training_tent, steward_tent, church_planks, church_brick, church_domes, church_bare, temple_baltic, pirtis, banya, guild_fire, guild_air, guild_water, guild_earth, guild_body, guild_spirit, guild_mind,
                                  hall_duke, hall_chief, terem, hall_commander, herb_house, charm_house, scriptorium, drill_hall, cave_cell)}
