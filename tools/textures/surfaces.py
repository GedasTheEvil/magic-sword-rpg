"""Generate the indoor surface textures in media/textures/indoor/ (RGB, 512 x 512 each), the ones INDOOR names: the
walls, floors and ceilings of indoor maps (plan map-indoor). Each is a row of content/tables/textures.tsv.

    python3 tools/textures/surfaces.py [out_dir] [--preview preview.png] [--only name,name]

Forked from dungeon-crawl's tools/textures/surfaces.py (plan engine-bootstrap there): the generators unchanged, only
the list of textures written is this game's. Image top = up on a wall; a texture covers 2 x 2 m in the game (the
indoor mesh maps it in world metres, src/world/indoor_mesh.cpp).

Seams: the variants of one kind share their base (block layout, noise fields), and every variant's own detail fades
out near the edges, so any two variants tile side by side and above each other. All noise is periodic (FFT
synthesis), so a texture also tiles with itself. Relief is left to the game's point lights: finish() keeps only a
cavity darkening in the colour and main() writes <name>_n.png beside each texture, a tangent-space normal map of the
same height field.
"""

import math
import os
import random
import sys
from functools import lru_cache

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

N = 512
EDGE = 56  # px from an edge where a variant's own detail has faded out

Y = np.arange(N, dtype=np.float32)[:, None]
X = np.arange(N, dtype=np.float32)[None, :]

LIME = np.array([0.76, 0.67, 0.51])
LIME_LIGHT = np.array([0.86, 0.78, 0.61])
MORTAR = np.array([0.48, 0.40, 0.29])
SAND = np.array([0.85, 0.74, 0.54])
SAND_DARK = np.array([0.72, 0.60, 0.42])
PLASTER = np.array([0.88, 0.80, 0.63])
SANDSTONE = np.array([0.62, 0.47, 0.32])
SANDSTONE_LIGHT = np.array([0.78, 0.62, 0.43])
SLAB = np.array([0.72, 0.65, 0.53])

INK = np.array([0.13, 0.10, 0.08])
RED = np.array([0.62, 0.26, 0.15])
BLUE = np.array([0.20, 0.36, 0.58])
GREEN = np.array([0.23, 0.47, 0.36])
YELLOW = np.array([0.82, 0.63, 0.25])
CREAM = np.array([0.90, 0.85, 0.72])
DADO = np.array([0.42, 0.18, 0.12])
NIGHT = np.array([0.15, 0.21, 0.40])


# ---------------------------------------------------------------- helpers


@lru_cache(maxsize=None)
def noise(seed, p=1.0, sx=1.0, sy=1.0, lo=1.0, hi=N / 2):
    """Periodic noise, mean 0, std 1. Amplitude ~ f^-p: 0.5 grainy, 1 cloudy, 1.6 smooth.
    sx / sy > 1 squash the x / y frequencies: features stretched along that axis."""
    rng = np.random.default_rng(seed)
    f = np.fft.fft2(rng.standard_normal((N, N)))
    fy = np.fft.fftfreq(N)[:, None] * N
    fx = np.fft.fftfreq(N)[None, :] * N
    r = np.sqrt((fx * sx) ** 2 + (fy * sy) ** 2)
    r[0, 0] = 1
    amp = np.where((r < lo) | (r > hi), 0.0, r ** -p)
    out = np.real(np.fft.ifft2(f * amp))
    out -= out.mean()
    return (out / out.std()).astype(np.float32)


def smoothstep(e0, e1, v):
    t = np.clip((v - e0) / (e1 - e0), 0, 1)
    return t * t * (3 - 2 * t)


def lerp(a, b, t):
    t = np.asarray(t)
    if t.ndim == 2:
        t = t[..., None]
    return a + (b - a) * t


def edge_fade(u=True, v=True):
    """1 inside, 0 at the edges a variant has to match its neighbours on."""
    f = np.ones((N, N), np.float32)
    if u:
        f = f * smoothstep(0, EDGE, X) * smoothstep(0, EDGE, N - 1 - X)
    if v:
        f = f * smoothstep(0, EDGE, Y) * smoothstep(0, EDGE, N - 1 - Y)
    return f


def soften(a, sigma):
    """Periodic Gaussian blur."""
    fy = np.fft.fftfreq(N)[:, None]
    fx = np.fft.fftfreq(N)[None, :]
    k = np.exp(-2 * (np.pi * sigma) ** 2 * (fx * fx + fy * fy))
    return np.real(np.fft.ifft2(np.fft.fft2(a) * k)).astype(np.float32)


def blur(a, radius):
    img = Image.fromarray(np.clip(a * 255, 0, 255).astype(np.uint8))
    return np.asarray(img.filter(ImageFilter.GaussianBlur(radius)), np.float32) / 255


def speckle(seed, density):
    """Sparse dark / light grains, -1..1."""
    rng = np.random.default_rng(seed)
    s = rng.random((N, N))
    return np.where(s < density, -1.0, np.where(s > 1 - density, 1.0, 0.0)).astype(np.float32)


def walk(rng, start, ang, length, width, step=6, wander=0.4, branch=0.1, depth=0, out=None):
    """Random-walk polylines for cracks and veins. Returns [(points, w0, w1)]."""
    out = [] if out is None else out
    pts = [start]
    x, y = start
    steps = max(2, int(length / step))
    for i in range(steps):
        ang += rng.uniform(-wander, wander)
        x += math.cos(ang) * step
        y += math.sin(ang) * step
        pts.append((x, y))
        if depth < 2 and i > 2 and rng.random() < branch:
            walk(rng, (x, y), ang + rng.choice((-1, 1)) * rng.uniform(0.5, 1.0), length * (1 - i / steps) * 0.5,
                 width * 0.6, step, wander, branch * 0.7, depth + 1, out)
    out.append((pts, width, max(0.6, width * 0.3)))
    return out


def lines(paths):
    """Draw tapering polylines at 2x, return a 0..1 coverage mask."""
    img = Image.new("L", (N * 2, N * 2), 0)
    d = ImageDraw.Draw(img)
    for pts, w0, w1 in paths:
        n = len(pts) - 1
        for i in range(n):
            w = 2 * (w0 + (w1 - w0) * i / max(n, 1))
            a, b = (pts[i][0] * 2, pts[i][1] * 2), (pts[i + 1][0] * 2, pts[i + 1][1] * 2)
            d.line([a, b], fill=255, width=max(1, int(round(w))))
            d.ellipse([b[0] - w / 2, b[1] - w / 2, b[0] + w / 2, b[1] + w / 2], fill=255)
    return np.asarray(img.resize((N, N), Image.LANCZOS), np.float32) / 255


def cracks(seed, count, length, width):
    rng = random.Random(seed)
    paths = []
    for _ in range(count):
        start = (rng.uniform(EDGE * 2, N - EDGE * 2), rng.uniform(EDGE * 2, N - EDGE * 2))
        walk(rng, start, rng.uniform(0, 2 * math.pi), length, width, out=paths)
        walk(rng, start, rng.uniform(0, 2 * math.pi), length * 0.6, width * 0.8, out=paths)
    return lines(paths)


def baked(col, h, strength):
    """The relief baked in as light from the upper left, no normal map: the rock face, seen from afar, lit by far
    lights nearly head-on, where a normal map shows little."""
    h = soften(h, 1.2)
    gx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * 0.5 * strength
    gy = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * 0.5 * strength
    light = np.array([-0.42, -0.58, 0.70])
    light /= np.linalg.norm(light)
    d = (-gx * light[0] - gy * light[1] + light[2]) / np.sqrt(gx * gx + gy * gy + 1)
    return np.clip(col * np.clip(d / light[2], 0.35, 1.35)[..., None], 0, 1)


# The normal map of the texture being made: finish() leaves it here, main() writes it (plan surface-normal-maps).
normals = {"map": None}


def finish(col, h, strength, hollows=1.0):
    """The colour with the relief left to the lights; strength is the old baked relief's, the normal map's slopes
    and the cavity's depth scale with it. hollows scales the cavity: low for rough rock, whose fine grain it would
    darken into speckles."""
    normals["map"] = normal_map(h, strength * NORMAL_SCALE)
    return np.clip(col * (NORMAL_LIFT * cavity(h, strength * CAVITY_SCALE * hollows))[..., None], 0, 1)


def normal_map(h, strength):
    """Tangent-space normal map of height field h (periodic, so it tiles), RGB = n * 0.5 + 0.5. u runs right, v up
    (image top = top of the wall). Blurred first, and more than the colour's grain: shaded by the point lights, fine
    grain turns into noise."""
    h = soften(h, NORMAL_SOFTEN)
    gx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * 0.5 * strength
    gy = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * 0.5 * strength  # down the image: v falls
    n = np.stack([-gx, gy, np.ones_like(h)], -1)
    n /= np.linalg.norm(n, axis=-1, keepdims=True)
    return n * 0.5 + 0.5


def cavity(h, depth):
    """1 on the surface, darker where h lies below its neighbourhood (joints, crack and chip bottoms): the light no
    lamp gives, kept in the colour of a normal-mapped texture."""
    below = soften(h, CAVITY_REACH) - soften(h, 1.2)
    return np.clip(1 - depth * np.maximum(below, 0), 0.55, 1)


# The normal maps' slopes per unit of the old baked strength (plan wall-normal-maps: 16 for 5): the point lights'
# wrapped Lambert (0.7 of the diffuse) from nearly in front shows less, so the slopes are steeper.
NORMAL_SCALE = 3.2  # the world shader (render/lighting.cpp) undoes it for the ambient relief: keep both
NORMAL_SOFTEN = 2.2
CAVITY_SCALE = 0.52  # the cavity's depth per unit of strength (2.6 for 5)
ROUGH_HOLLOWS = 0.2  # finish()'s hollows for the rough rock (cave walls, rough ceiling)
CAVITY_REACH = 3.5  # px: the hollows it darkens are narrower (joints, cracks, chips), not the rock's lumps
NORMAL_LIFT = 1.06  # the colour's, against the light the tilted normals lose on average


# ---------------------------------------------------------------- block layouts


def layout(rows, seed):
    """rows: [(y0, y1, [joint x...])] covering 0..N. Joints wrap around x (period N).
    Returns (distance to the nearest joint, distance to the nearest horizontal joint, block tint)."""
    rng = np.random.default_rng(seed)
    dist = np.zeros((N, N), np.float32)
    dist_h = np.zeros((N, N), np.float32)
    tint = np.zeros((N, N, 3), np.float32)
    for y0, y1, joints in rows:
        js = np.array(sorted(joints), np.float32)
        yy = np.arange(y0, y1, dtype=np.float32)[:, None]
        dy = np.minimum(yy - y0, y1 - yy)
        d = np.abs(X[..., None] - js)
        dx = np.minimum(d, N - d).min(-1)
        k = np.searchsorted(js, X[0], side="right") % len(js)
        dist[y0:y1] = np.minimum(dy, dx)
        dist_h[y0:y1] = np.broadcast_to(dy, (y1 - y0, N))
        tints = 1 + rng.uniform(-0.07, 0.06, (len(js), 1)) + rng.uniform(-0.01, 0.01, (len(js), 3)) * [1.0, 0.6, -0.4]
        tint[y0:y1] = tints[k][None, :, :]
    return dist, dist_h, tint


# Courses of the wall blocks (image rows from the top) and the vertical joints in each.
WALL_ROWS = [(0, 96, [0, 250]), (96, 232, [120, 390]), (232, 372, [56, 300]), (372, 512, [190, 440])]
FLOOR_ROWS = [(0, 160, [70, 330]), (160, 340, [200, 455]), (340, 512, [24, 270])]
CEILING_ROWS = [(0, 512, [0, 170, 342])]


# ---------------------------------------------------------------- walls


def sand_line():
    """Height of the sand along the foot of a stone or rock wall, shared by every variant (px from the bottom)."""
    return 20 + 7 * noise(101, 1.4)[0][None, :]


# The desert chapter's sandstone (plan desert-chapter): warm, banded blocks, worn round at the edges.
DESERT_STONE = np.array([0.72, 0.52, 0.33])
DESERT_STONE_LIGHT = np.array([0.86, 0.66, 0.43])
DESERT_MORTAR = np.array([0.50, 0.36, 0.22])


def stone(extra_sand=None, chips=0, crack_count=0, joint_sand=0.0, desert=False):
    dist, dist_h, tint = layout(WALL_ROWS, 102)
    mott = noise(103, 1.3)
    grain = noise(104, 0.4)
    fine = speckle(105, 0.02)
    d = dist + 1.5 * noise(106, 1.0)
    face = smoothstep(0.5, 7, d) ** 0.7
    if desert:  # bands of the bedding through every block, the edges worn round by the wind
        bands = noise(115, 1.2, sx=10)
        face = smoothstep(0.5, 14, d + 3 * noise(116, 1.1)) ** 0.5
        col = lerp(DESERT_STONE, DESERT_STONE_LIGHT, np.clip(0.5 + 0.2 * mott + 0.22 * bands, 0, 1)) * tint
        col *= (1 + 0.04 * grain + 0.05 * fine)[..., None]
        col = lerp(DESERT_MORTAR, col, face)
        h = face + 0.07 * mott + 0.06 * bands
    else:
        col = lerp(LIME, LIME_LIGHT, np.clip(0.5 + 0.25 * mott, 0, 1)) * tint
        col *= (1 + 0.035 * grain + 0.05 * fine)[..., None]
        col = lerp(MORTAR, col, face)
        h = face + 0.07 * mott
    fade = edge_fade()

    if chips:
        rng = random.Random(107)
        for _ in range(chips):  # spalls at block corners, the fresh stone lighter
            y0, y1, js = rng.choice(WALL_ROWS[1:])
            cx = rng.choice(js) + rng.uniform(-12, 12)
            cy = rng.choice((y0, y1)) + rng.uniform(-10, 10)
            cx = min(max(cx, EDGE * 2), N - EDGE * 2)
            r = rng.uniform(16, 34)
            m = smoothstep(0, 2, r - np.hypot(X - cx, Y - cy) + 4 * noise(108, 1.1)) * fade
            h -= 0.45 * m
            col = lerp(col, col * 0.86, m)
    if crack_count:
        c = cracks(109, crack_count, 150, 4.5) * fade
        h -= 0.5 * c
        col *= (1 - 0.45 * c)[..., None]

    # Sand in the foot of the wall and, blown in, on the horizontal joints.
    line = sand_line() + (0 if extra_sand is None else extra_sand)
    sand = smoothstep(-2, 2, Y - (N - line) + 4 * noise(110, 0.8))
    if joint_sand:
        sand = np.maximum(sand, joint_sand * smoothstep(5, 2, dist_h + 2 * noise(111, 0.7)) * smoothstep(-0.2, 0.6, noise(112, 1.2)) * fade)
    sand_col = lerp(SAND_DARK, SAND, np.clip(0.55 + 0.25 * noise(113, 0.6), 0, 1))
    col = lerp(col, sand_col, sand)
    h = lerp(h[..., None], (0.9 + 0.1 * noise(114, 1.2))[..., None], sand)[..., 0]
    return col, h


def frieze():
    """Paint of the plastered walls: (colour, coverage)."""
    col = np.zeros((N, N, 3), np.float32)
    a = np.zeros((N, N), np.float32)

    def band(y0, y1, c):
        col[y0:y1] = c
        a[y0:y1] = 1

    band(14, 18, INK)
    band(18, 28, RED)
    band(28, 31, INK)
    # Block border: coloured panels between cream / black / cream stripes, 32 px each.
    y0, y1 = 31, 70
    colours = [BLUE, RED, GREEN, YELLOW]
    for k in range(N // 32):
        x0 = k * 32
        col[y0:y1, x0:x0 + 32] = colours[k % 4]
        col[y0:y1, x0:x0 + 3] = CREAM
        col[y0:y1, x0 + 3:x0 + 5] = INK
        col[y0:y1, x0 + 5:x0 + 7] = CREAM
    a[y0:y1] = 1
    band(70, 73, INK)
    band(73, 80, YELLOW)
    band(80, 82, INK)
    # Dado at the foot of the wall.
    band(444, 447, INK)
    band(447, 453, YELLOW)
    band(453, 455, INK)
    band(455, N, DADO)
    col[455:] *= (1 + 0.08 * noise(201, 1.2)[455:])[..., None]
    return col, a


def plaster(worn=False):
    mott = noise(202, 1.5)
    grain = noise(203, 0.5)
    col = PLASTER * (1 + 0.035 * mott + 0.02 * grain)[..., None]
    h = 1.35 + 0.035 * noise(204, 1.8)
    paint, cover = frieze()
    loss = noise(205, 1.1)
    fade = edge_fade()
    cover = cover * (1 - smoothstep(1.2, 1.5, loss))
    if worn:
        cover *= 1 - smoothstep(0.3, 0.9, noise(206, 1.2)) * fade * 0.8
    col = lerp(col, lerp(paint, PLASTER, 0.12), cover * 0.94)
    holes = np.zeros((N, N), np.float32)
    if worn:  # water stains running down from the top, flaked patches, cracks
        streak = smoothstep(0.2, 1.6, noise(207, 1.1, sy=6)) * smoothstep(420, 60, Y) * fade
        col *= (1 - 0.22 * streak)[..., None]
        col = lerp(col, col * np.array([0.92, 0.9, 0.96]), smoothstep(0.8, 1.8, noise(208, 1.4)) * fade)
        holes = smoothstep(1.55, 1.75, noise(209, 1.25)) * fade
        c = cracks(210, 2, 170, 2.6) * fade
        h -= 0.3 * c
        col *= (1 - 0.5 * c)[..., None]
    return col, h, holes


def plastered(mask):
    """Plaster over the stone where mask is 1, AO on the stone round its edge."""
    s_col, s_h = stone()
    p_col, p_h, holes = plaster(worn=mask is not None)
    m = np.ones((N, N), np.float32) if mask is None else mask
    m = m * (1 - holes)
    ao = np.clip(blur(m, 5) - m, 0, 1)
    s_col = s_col * (1 - 0.9 * ao)[..., None]
    # Shaded apart, each is periodic; the broken edge is not, so its lip gets gradients that do not wrap.
    gy, gx = np.gradient(blur(m, 1.2) * 6)
    stone_col = finish(s_col, s_h, 5.0)
    stone_n = normals["map"]
    plaster_col = finish(p_col, p_h, 5.0)
    # The maps blended by the mask, the lip's slope from its gradient (image rows go down, v up).
    n = lerp(stone_n, normals["map"], m) * 2 - 1 + np.stack([-gx, gy, np.zeros_like(gx)], -1) * 1.5
    normals["map"] = n / np.linalg.norm(n, axis=-1, keepdims=True) * 0.5 + 0.5
    return np.clip(lerp(stone_col, plaster_col, m), 0, 1)


def wall_plaster():
    return plastered(None)


def wall_plaster_worn():
    return plastered(np.ones((N, N), np.float32))


def wall_plaster_broken():
    """Plaster broken off towards the right edge, bare stone (as wall_stone) at it."""
    line = 250 + 45 * noise(211, 1.6)[:, :1] + 14 * noise(212, 0.9)[:, :1]
    line = np.clip(line, 150, 330)
    m = smoothstep(-1.2, 1.2, line - X + 7 * noise(213, 0.8))
    m *= 1 - smoothstep(1.3, 1.6, noise(214, 1.1)) * smoothstep(0, 40, line - X) * edge_fade()  # a few islands broken out
    return plastered(m)


def wall_stone():
    col, h = stone()
    return finish(col, h, 5.0)


def wall_stone_cracked():
    col, h = stone(chips=3, crack_count=1)
    return finish(col, h, 5.0)


def wall_stone_sand():
    mound = 95 * np.sin(np.pi * X / N) ** 2 * (0.75 + 0.25 * noise(301, 1.8)[0][None, :])
    col, h = stone(extra_sand=mound * edge_fade(v=False)[0][None, :], joint_sand=0.9)
    return finish(col, h, 5.0)


def wall_sandstone():
    col, h = stone(desert=True, joint_sand=0.5)
    return finish(col, h, 5.0)


def wall_sandstone_worn():
    mound = 70 * np.sin(np.pi * X / N) ** 2 * (0.75 + 0.25 * noise(302, 1.8)[0][None, :])
    col, h = stone(extra_sand=mound * edge_fade(v=False)[0][None, :], chips=4, crack_count=1, joint_sand=1.0, desert=True)
    return finish(col, h, 5.0)


def rough(strata_amount, vein=False, dark=1.0):
    big = noise(401, 1.7)
    mid = noise(402, 1.1)
    fine = noise(403, 0.5)
    strata = noise(404, 1.3, sx=9)
    fade = edge_fade()
    amount = 0.35 + (strata_amount - 0.35) * fade
    # Chisel marks: patches of narrow parallel grooves in two directions.
    g1 = (0.5 + 0.5 * np.sin(2 * np.pi * (26 * X + 38 * Y) / N)) ** 6
    g2 = (0.5 + 0.5 * np.sin(2 * np.pi * (-34 * X + 30 * Y) / N)) ** 6
    p = noise(405, 1.8)
    chisel = g1 * smoothstep(0.3, 0.9, p) + g2 * smoothstep(-0.3, -0.9, p)
    h = 1.4 * big + 0.35 * mid - 0.12 * chisel + 0.3 * amount * strata
    col = lerp(SANDSTONE, SANDSTONE_LIGHT, np.clip(0.45 + 0.28 * amount * strata + 0.12 * mid + 0.1 * big, 0, 1))
    col *= (1 + 0.05 * fine + 0.05 * speckle(406, 0.015))[..., None] * dark
    if vein:  # a calcite vein, light and slightly proud of the rock
        v = lines(walk(random.Random(407), (EDGE * 2, N * 0.55), -0.25, 380, 6.0, wander=0.25, branch=0.06)) * fade
        col = lerp(col, np.array([0.88, 0.84, 0.74]) * dark, v * 0.85)
        h += 0.3 * v
    return col, h


def rough_wall(strata_amount, vein=False):
    col, h = rough(strata_amount, vein)
    sand = smoothstep(-2, 2, Y - (N - sand_line()) + 4 * noise(110, 0.8))
    col = lerp(col, lerp(SAND_DARK, SAND, np.clip(0.55 + 0.25 * noise(113, 0.6), 0, 1)), sand)
    h = lerp(h[..., None], np.full((N, N, 1), 0.2), sand)[..., 0]
    return finish(col, h, 4.0, ROUGH_HOLLOWS)


def wall_rough():
    return rough_wall(0.35)


def wall_rough_strata():
    return rough_wall(1.4, vein=True)


# ---------------------------------------------------------------- floors


def floor(extra_sand=0.0, crack_count=0, broken=False, desert=False):
    dist, _, tint = layout(FLOOR_ROWS, 501)
    mott = noise(502, 1.3)
    grain = noise(503, 0.4)
    fade = edge_fade(v=False)
    face = smoothstep(0.5, 8, dist + 1.5 * noise(504, 1.0)) ** 0.6
    slab, mortar = (DESERT_STONE, DESERT_MORTAR) if desert else (SLAB, MORTAR)
    col = slab * tint * (1 + 0.06 * mott + 0.03 * grain + 0.04 * speckle(505, 0.02))[..., None]
    col = lerp(mortar * 0.9, col, face)
    h = face + 0.06 * mott
    if broken:  # a slab corner broken off and sunk
        m = smoothstep(0, 4, 42 - np.hypot(X - 330, Y - 340) + 10 * noise(506, 0.9)) * fade
        h -= 0.6 * m
        col *= (1 - 0.18 * m)[..., None]
    if crack_count:
        c = cracks(507, crack_count, 190, 4.5) * fade
        h -= 0.5 * c
        col *= (1 - 0.45 * c)[..., None]
    # Sand: in the joints, drifted against the back wall, in patches; more or less of it per variant.
    s = 0.9 * noise(508, 1.4) + 2.6 * (1 - Y / N) ** 3 + 1.6 * smoothstep(9, 1, dist) + extra_sand * fade - 1.0
    sand = smoothstep(-0.6, 0.6, s)
    sand_col = lerp(SAND_DARK, SAND, np.clip(0.6 + 0.2 * noise(509, 0.7) + 0.12 * noise(510, 1.5), 0, 1))
    sand_col *= (1 + 0.05 * speckle(511, 0.03))[..., None]
    col = lerp(col, sand_col, sand)
    h = lerp(h[..., None], (0.95 + 0.05 * noise(512, 1.5))[..., None], sand)[..., 0]
    return finish(col, h, 5.0)


def floor_slabs():
    return floor()


def floor_sand():
    return floor(extra_sand=1.6)


def floor_cracked():
    return floor(extra_sand=-0.4, crack_count=2, broken=True)


def floor_sandstone():
    return floor(extra_sand=0.6, desert=True)


def floor_sand_edge():
    """Sand spilling onto a stone floor from the sand floor on its left (mirrored for the right): floor_sand itself,
    opaque at the left edge (where it meets the sand cell, which tiles with it) and thinning out, ragged and grainy,
    by about half the cell. RGBA, drawn over whatever stone floor the cell has."""
    rgb = floor_sand()
    u = X / N + np.zeros_like(Y)
    ragged = 0.1 * noise(71, p=1.7) + 0.025 * noise(72, p=1.0)  # tongues and hollows of the drift
    reach = u - ragged
    alpha = 1.0 - smoothstep(0.18, 0.62, reach)
    grains = np.clip(0.75 + 0.25 * noise(74, p=0.9) + 0.25 * speckle(73, 0.2), 0, 1)
    alpha = np.where(alpha > 0.9, alpha, alpha * grains)  # loose grains where it thins
    alpha[:, :6] = 1.0  # the seam: the same pixels as the sand cell's edge
    return np.dstack([rgb, np.clip(alpha, 0, 1)])


# ---------------------------------------------------------------- ceilings and rock


def star(d, cx, cy, r):
    pts = []
    for k in range(10):
        a = -math.pi / 2 + k * math.pi / 5
        rr = r if k % 2 == 0 else r * 0.42
        pts.append((cx + rr * math.cos(a), cy + rr * math.sin(a)))
    d.polygon(pts, fill=255)


def ceiling_stars():
    """Night sky of the tomb ceilings: yellow stars on blue plaster."""
    img = Image.new("L", (N * 2, N * 2), 0)
    d = ImageDraw.Draw(img)
    for r in range(8):
        for c in range(8):
            for dx in (-N, 0, N):  # draw the wrapped copies so the grid tiles
                star(d, 2 * (c * 64 + 32 + (32 if r % 2 else 0) + dx), 2 * (r * 64 + 32), 30)
    stars = np.asarray(img.resize((N, N), Image.LANCZOS), np.float32) / 255
    mott = noise(601, 1.4)
    col = NIGHT * (1 + 0.08 * mott + 0.03 * noise(602, 0.5))[..., None]
    col = lerp(col, YELLOW, stars * (1 - smoothstep(0.9, 1.3, noise(603, 1.0))))
    holes = smoothstep(1.6, 1.8, noise(604, 1.3))
    s_col, s_h = stone()
    h = lerp(np.full((N, N, 1), 1.3), s_h[..., None], holes)[..., 0]
    col = lerp(col, s_col * 0.85, holes)
    return finish(col, h, 5.0)


def ceiling_slabs():
    dist, _, tint = layout(CEILING_ROWS, 701)
    mott = noise(702, 1.3)
    face = smoothstep(0.5, 9, dist + 2 * noise(703, 1.0)) ** 0.7
    col = lerp(LIME, LIME_LIGHT, np.clip(0.4 + 0.25 * mott, 0, 1)) * tint * 0.85
    col = lerp(MORTAR * 0.7, col, face)
    col *= (1 + 0.035 * noise(704, 0.4) + 0.04 * speckle(705, 0.02))[..., None]
    h = face + 0.08 * mott
    return finish(col, h, 5.0)


def sand_ceiling(sandy=0.0, crack_count=0):
    """The desert's ceiling: wind-worn sandstone, its slab joints half gone under a crust of sand and dust, banded.
    The variants share the base and fade their own detail out at the edges, so they tile with each other."""
    big = noise(711, 1.7)
    mid = noise(712, 1.1)
    bands = noise(713, 1.2, sx=10)
    dist, _, tint = layout(CEILING_ROWS, 714)
    fade = edge_fade()
    joint = smoothstep(9, 1, dist + 4 * noise(715, 1.0)) * smoothstep(-0.4, 0.4, noise(716, 1.4))  # here and there
    h = 1.1 * big + 0.35 * mid + 0.15 * bands - 0.35 * joint
    col = lerp(DESERT_STONE, DESERT_STONE_LIGHT, np.clip(0.45 + 0.18 * bands + 0.12 * mid + 0.08 * big, 0, 1)) * 0.86
    col *= (1 + 0.04 * noise(717, 0.5) + 0.05 * speckle(718, 0.02))[..., None]
    col = lerp(col, DESERT_MORTAR * 0.75, joint * 0.7)
    if crack_count:  # cracks the light comes through, pale sand trickled down round them
        c = cracks(719, crack_count, 210, 5.0) * fade
        halo = soften(c, 6.0) * fade
        col = lerp(col, SAND * 0.95, np.clip(halo * 2.2, 0, 0.75))
        col *= (1 - 0.6 * c)[..., None]
        h -= 0.6 * c
    # A crust of sand and dust: in the hollows and joints, more of it on the sandy variant.
    s = 0.9 * noise(720, 1.3) - 0.8 * big + 1.2 * joint + sandy * fade - 0.9
    crust = smoothstep(-0.5, 0.7, s)
    sand_col = lerp(SAND_DARK, SAND, np.clip(0.55 + 0.25 * noise(721, 0.7), 0, 1)) * 0.92
    col = lerp(col, sand_col, crust)
    h = lerp(h[..., None], (0.3 + 0.1 * noise(722, 1.2))[..., None], crust * 0.7)[..., 0]
    return finish(col, h, 4.5)


def ceiling_sandstone():
    return sand_ceiling()


def ceiling_sandstone_cracked():
    return sand_ceiling(crack_count=2)


def ceiling_sandstone_sandy():
    return sand_ceiling(sandy=1.4)


def ceiling_rough():
    col, h = rough(0.5, dark=0.8)
    return finish(col, h, 4.0, ROUGH_HOLLOWS)


def rock():
    """Face of the solid rock between the rooms: dark, heavy relief. Tiles over 2 x 2 cells."""
    big = noise(801, 1.8)
    mid = noise(802, 1.1)
    strata = noise(803, 1.3, sx=8)
    fine = noise(804, 0.5)
    cr = smoothstep(0.93, 1.0, 1 - np.abs(noise(805, 1.4)))  # thin fissures along the zero line of a noise
    h = 1.6 * big + 0.4 * mid + 0.3 * strata - 0.25 * cr
    col = lerp(np.array([0.22, 0.17, 0.12]), np.array([0.38, 0.30, 0.21]),
               np.clip(0.5 + 0.2 * strata + 0.15 * mid + 0.12 * big, 0, 1))
    col *= (1 + 0.05 * fine + 0.06 * speckle(806, 0.02) - 0.5 * cr)[..., None]
    return baked(col, h, 4.0)


# ---------------------------------------------------------------- zone stones (plan zone-looks)

# The cisterns: cool grey-green blocks, damp streaks down them, darker where the water stood.
WET = np.array([0.40, 0.45, 0.42])
WET_LIGHT = np.array([0.53, 0.58, 0.53])
WET_MORTAR = np.array([0.20, 0.24, 0.22])
MOSS = np.array([0.20, 0.34, 0.14])
MOSS_LIGHT = np.array([0.36, 0.50, 0.21])
SHEEN = np.array([0.74, 0.82, 0.86])
# The Lake of Fire: warm black basalt, roughly hewn; embers in its cracks.
BASALT = np.array([0.15, 0.13, 0.12])
BASALT_LIGHT = np.array([0.24, 0.21, 0.19])
BASALT_MORTAR = np.array([0.07, 0.06, 0.06])
ASH = np.array([0.36, 0.34, 0.32])
EMBER = np.array([1.0, 0.42, 0.10])
EMBER_HALO = np.array([0.55, 0.13, 0.02])
# The deep halls: dark grey granite, pink feldspar and black mica, cut fine and polished.
GRANITE = np.array([0.30, 0.29, 0.30])
GRANITE_LIGHT = np.array([0.41, 0.39, 0.40])
GRANITE_JOINT = np.array([0.10, 0.10, 0.11])
FELDSPAR = np.array([0.58, 0.40, 0.37])
MICA = np.array([0.07, 0.07, 0.08])
DUST = np.array([0.47, 0.45, 0.42])

# Granite is cut in large blocks: two courses a wall.
GRANITE_ROWS = [(0, 256, [100, 360]), (256, 512, [230, 490])]


def granite_grain(seed):
    """Colour factor of the granite's crystals: pink feldspar and black mica grains a few px wide, on grey."""
    g = noise(seed, 0.6, lo=12, hi=110)
    pink = smoothstep(1.0, 1.45, g)
    mica = smoothstep(-1.2, -1.6, noise(seed + 1, 0.6, lo=20, hi=140))
    glint = speckle(seed + 2, 0.004)
    return pink, mica, glint


def granite_colour(face, tint, mott, seed):
    col = lerp(GRANITE, GRANITE_LIGHT, np.clip(0.5 + 0.18 * mott, 0, 1)) * tint
    pink, mica, glint = granite_grain(seed)
    col = lerp(col, FELDSPAR * tint, pink * 0.85)
    col = lerp(col, MICA, mica * 0.9)
    col *= (1 + 0.25 * np.maximum(glint, 0))[..., None]
    return lerp(GRANITE_JOINT, col, face)


def ember(col, c):
    """Glowing cracks over a finished (shaded) texture: a hot core, a red halo round it."""
    halo = np.clip(soften(c, 4.0) * 2.0, 0, 1)
    col = np.clip(col + EMBER_HALO * (halo * 0.55)[..., None], 0, 1)
    return lerp(col, EMBER, np.clip(c * 1.2, 0, 1))


def wet_wall(moss=False):
    dist, dist_h, tint = layout(WALL_ROWS, 901)
    mott = noise(902, 1.3)
    d = dist + 1.5 * noise(903, 1.0)
    face = smoothstep(0.5, 8, d) ** 0.7
    col = lerp(WET, WET_LIGHT, np.clip(0.5 + 0.25 * mott, 0, 1)) * tint
    col *= (1 + 0.04 * noise(904, 0.4) + 0.05 * speckle(905, 0.02))[..., None]
    col = lerp(WET_MORTAR, col, face)
    h = face + 0.08 * mott
    # Damp streaks running down from the joints, the foot dark where the water stood.
    streak = smoothstep(0.2, 1.6, noise(906, 1.1, sy=7))
    col *= (1 - 0.32 * streak)[..., None]
    tide = smoothstep(-6, 6, Y - (N - 150 - 14 * noise(907, 1.4)[0][None, :]))
    col *= (1 - 0.3 * tide)[..., None]
    col = lerp(col, SHEEN, smoothstep(1.3, 2.0, noise(908, 1.2)) * 0.22 * face)
    if moss:  # algae in the joints and along the foot of the wall
        fade = edge_fade()
        joints = smoothstep(7, 1, dist + 2 * noise(909, 0.8)) * smoothstep(-0.4, 0.5, noise(910, 1.2)) * fade
        foot = smoothstep(-4, 4, Y - (N - 70 - 30 * noise(911, 1.5)[0][None, :])) * edge_fade(v=False)
        m = np.clip(np.maximum(joints, foot * smoothstep(-0.8, 0.2, noise(912, 0.9))), 0, 1)
        moss_col = lerp(MOSS, MOSS_LIGHT, np.clip(0.5 + 0.3 * noise(913, 0.6), 0, 1))
        col = lerp(col, moss_col, m)
        h += 0.15 * m
    return finish(col, h, 5.0)


def wall_wetstone():
    return wet_wall()


def wall_wetstone_moss():
    return wet_wall(moss=True)


def basalt_wall(glow=False):
    dist, _, tint = layout(WALL_ROWS, 921)
    mott = noise(922, 1.3)
    hewn = noise(923, 1.0)
    d = dist + 3 * noise(924, 1.0)
    face = smoothstep(0.5, 12, d) ** 0.5
    col = lerp(BASALT, BASALT_LIGHT, np.clip(0.5 + 0.2 * mott + 0.12 * hewn, 0, 1)) * tint
    col *= (1 + 0.04 * noise(925, 0.4) + 0.04 * speckle(926, 0.02))[..., None]
    col = lerp(BASALT_MORTAR, col, face)
    h = face + 0.15 * soften(hewn, 2.0) + 0.08 * mott
    out = finish(col, h, 4.0)
    if glow:
        out = ember(out, cracks(927, 2, 170, 3.0) * edge_fade())
    return out


def wall_basalt():
    return basalt_wall()


def wall_basalt_glow():
    return basalt_wall(glow=True)


def granite_wall(worn=False):
    dist, dist_h, tint = layout(GRANITE_ROWS, 941)
    mott = noise(942, 1.4)
    face = smoothstep(0.5, 3, dist) ** 0.8
    col = granite_colour(face, tint, mott, 943)
    h = face + 0.03 * mott
    if worn:  # chipped block corners, dust on the joints and at the foot
        fade = edge_fade()
        rng = random.Random(944)
        for _ in range(4):
            y0, y1, js = rng.choice(GRANITE_ROWS)
            cx = min(max(rng.choice(js) + rng.uniform(-10, 10), EDGE * 2), N - EDGE * 2)
            cy = rng.choice((y0, y1)) + rng.uniform(-8, 8)
            r = rng.uniform(14, 30)
            m = smoothstep(0, 2, r - np.hypot(X - cx, Y - cy) + 4 * noise(945, 1.1)) * fade
            h -= 0.5 * m
            col = lerp(col, col * 1.12, m)
        dust = smoothstep(5, 1, dist_h + 2 * noise(946, 0.7)) * smoothstep(-0.3, 0.6, noise(947, 1.2)) * fade
        foot = smoothstep(-3, 3, Y - (N - 26 - 10 * noise(948, 1.4)[0][None, :])) * edge_fade(v=False)
        dust = np.maximum(dust, foot)
        col = lerp(col, DUST * (1 + 0.06 * noise(949, 0.6))[..., None], dust * 0.8)
    return finish(col, h, 2.5)


def wall_granite():
    return granite_wall()


def wall_granite_worn():
    return granite_wall(worn=True)


def floor_wetstone():
    dist, _, tint = layout(FLOOR_ROWS, 951)
    mott = noise(952, 1.3)
    face = smoothstep(0.5, 9, dist + 2 * noise(953, 1.0)) ** 0.6
    col = WET * 0.92 * tint * (1 + 0.06 * mott + 0.04 * speckle(954, 0.02))[..., None]
    col = lerp(WET_MORTAR * 0.9, col, face)
    h = face + 0.07 * mott
    joints = smoothstep(6, 1, dist) * smoothstep(-0.2, 0.6, noise(955, 1.1))
    col = lerp(col, MOSS * 0.9, joints * 0.7)
    out = finish(col, h, 5.0)
    # Puddles: darker, with a pale sheen at the far side.
    p = smoothstep(0.7, 1.1, noise(956, 1.6))
    out = lerp(out, out * 0.55 + np.array([0.06, 0.08, 0.10]), p)
    sheen = p * smoothstep(0.8, 1.6, noise(957, 1.0, sx=0.4))
    return np.clip(lerp(out, SHEEN * 0.75, sheen * 0.35), 0, 1)


def floor_basalt():
    dist, _, tint = layout(FLOOR_ROWS, 961)
    mott = noise(962, 1.3)
    face = smoothstep(0.5, 9, dist + 2 * noise(963, 1.0)) ** 0.6
    col = lerp(BASALT, BASALT_LIGHT, np.clip(0.5 + 0.2 * mott, 0, 1)) * tint
    col *= (1 + 0.04 * noise(964, 0.4) + 0.04 * speckle(965, 0.02))[..., None]
    col = lerp(BASALT_MORTAR, col, face)
    h = face + 0.1 * mott
    # Ash drifted against the back wall, in the joints and in patches.
    s = 0.8 * noise(966, 1.4) + 2.4 * (1 - Y / N) ** 3 + 1.2 * smoothstep(8, 1, dist) - 1.7
    ash = smoothstep(-0.6, 0.6, s)
    col = lerp(col, ASH * (1 + 0.06 * noise(967, 0.6))[..., None], ash * 0.6)
    h = lerp(h[..., None], np.full((N, N, 1), 0.9), ash)[..., 0]
    out = finish(col, h, 5.0)
    c = cracks(968, 1, 160, 2.5) * edge_fade(v=False) * (1 - ash)
    return ember(out, c * 0.6)


def floor_granite():
    dist, _, tint = layout(FLOOR_ROWS, 971)
    mott = noise(972, 1.4)
    face = smoothstep(0.5, 3, dist) ** 0.8
    col = granite_colour(face, tint, mott, 973)
    # Polish: soft lighter bands where the lights reflect.
    col = lerp(col, col * 1.25 + 0.03, smoothstep(0.6, 1.6, noise(974, 1.6, sy=0.35)) * 0.6 * face)
    return finish(col, face + 0.02 * mott, 2.0)


def ceiling_wetstone():
    dist, _, tint = layout(CEILING_ROWS, 981)
    mott = noise(982, 1.3)
    face = smoothstep(0.5, 9, dist + 2 * noise(983, 1.0)) ** 0.7
    col = lerp(WET, WET_LIGHT, np.clip(0.4 + 0.25 * mott, 0, 1)) * tint * 0.72
    col = lerp(WET_MORTAR * 0.7, col, face)
    col *= (1 + 0.04 * noise(984, 0.4) + 0.04 * speckle(985, 0.02))[..., None]
    # Mineral stains seeping from the joints: pale lime and rust; drips hanging from them.
    seep = smoothstep(12, 2, dist + 5 * noise(986, 1.0)) * smoothstep(-0.2, 0.7, noise(987, 1.3))
    col = lerp(col, np.array([0.62, 0.64, 0.58]), seep * 0.55)
    rust = smoothstep(0.9, 1.6, noise(988, 1.2)) * (1 - seep)
    col = lerp(col, np.array([0.42, 0.29, 0.18]), rust * 0.5)
    drips = np.maximum(speckle(989, 0.0015), 0) * seep
    col = lerp(col, SHEEN, np.clip(soften(drips, 1.0) * 6, 0, 1) * 0.8)
    return finish(col, face + 0.08 * mott - 0.1 * seep, 5.0)


def ceiling_basalt():
    dist, _, tint = layout(CEILING_ROWS, 991)
    mott = noise(992, 1.3)
    hewn = noise(993, 1.0)
    face = smoothstep(0.5, 12, dist + 3 * noise(994, 1.0)) ** 0.5
    col = lerp(BASALT, BASALT_LIGHT, np.clip(0.45 + 0.2 * mott + 0.1 * hewn, 0, 1)) * tint
    col *= (1 + 0.04 * noise(995, 0.4) + 0.04 * speckle(996, 0.02))[..., None]
    col = lerp(BASALT_MORTAR, col, face)
    soot = smoothstep(-0.3, 1.0, noise(997, 1.5))  # blackened by the fires below
    col *= (1 - 0.45 * soot)[..., None]
    return finish(col, face + 0.15 * soften(hewn, 2.0) + 0.08 * mott, 4.0)


def ceiling_granite():
    dist, _, tint = layout(CEILING_ROWS, 1001)
    mott = noise(1002, 1.4)
    face = smoothstep(0.5, 3, dist) ** 0.8
    col = granite_colour(face, tint, mott, 1003) * 0.85
    # Two carved bands across the slabs.
    band = np.zeros((N, N), np.float32)
    for y0 in (150, 340):
        band = np.maximum(band, smoothstep(0, 2, Y - y0) * smoothstep(0, 2, y0 + 14 - Y))
    col = lerp(col, col * 0.7, band)
    return finish(col, face + 0.03 * mott - 0.4 * band, 3.0)


# ---------------------------------------------------------------- doors (plan map-links)

OAK = np.array([0.42, 0.27, 0.15])
OAK_LIGHT = np.array([0.56, 0.38, 0.22])
IRON = np.array([0.20, 0.20, 0.21])


def door_wood():
    """A plank door: five oak planks upright, dark joints between them, the grain running down; two iron bands across
    with rivets. The planks and bands tile side by side and above each other (a door wider or taller than 2 m)."""
    plank = N // 5
    u = X % plank
    joint = smoothstep(5, 1, np.minimum(u, plank - u))
    k = (X // plank).astype(np.int32)
    tint = (0.92 + 0.08 * np.sin(k * 2.7 + 1.0))[..., None]
    grain = noise(1001, 0.9, sx=0.05, sy=12)
    knots = smoothstep(2.2, 2.8, noise(1002, 1.4))
    col = lerp(OAK, OAK_LIGHT, np.clip(0.5 + 0.22 * grain - 0.4 * knots, 0, 1)) * tint
    col *= (1 + 0.05 * noise(1003, 0.5))[..., None]
    h = 1.0 - 0.9 * joint + 0.06 * grain - 0.2 * knots
    col = lerp(col, OAK * 0.25, joint * 0.85)
    for top in (88, 344):  # the bands, 48 px (19 cm) high
        band = smoothstep(top - 2, top + 2, Y) * smoothstep(top + 50, top + 46, Y)
        band = np.broadcast_to(band, (N, N))
        iron = IRON * (1 + 0.12 * noise(1004, 0.8))[..., None]
        col = lerp(col, iron, band)
        h = h + 0.35 * band
        for cx in range(plank // 2, N, plank):  # a rivet on each plank
            r = np.sqrt((X - cx) ** 2 + (Y - (top + 24)) ** 2)
            rivet = smoothstep(9, 6, r)
            col = lerp(col, IRON * 1.6, rivet)
            h = h + 0.3 * rivet
    return finish(col, h, 5.0)


# ---------------------------------------------------------------- movers (plan map-movers)


def door_iron():
    """A locked door: four riveted iron plates (two across, two up) on dark oak, a lock plate with a keyhole in the
    middle of each tile's right half; it tiles side by side and above each other (a door wider or taller than 2 m)."""
    half = N // 2
    u, v = X % half, Y % half
    seam = smoothstep(4, 1, np.minimum(np.minimum(u, half - u), np.minimum(v, half - v)))
    seam = np.broadcast_to(seam, (N, N))
    mott = noise(1101, 0.8)
    rust = smoothstep(0.6, 1.6, noise(1102, 1.3))
    col = IRON * (1.15 + 0.15 * mott)[..., None]
    col = lerp(col, np.array([0.36, 0.22, 0.13]), rust * 0.6)
    col = lerp(col, OAK * 0.3, seam * 0.9)
    h = 1.0 - 0.8 * seam + 0.05 * mott - 0.1 * rust
    for cy in range(24, N, half // 4):  # rivets along each plate's sides
        for cx in (24, half - 24, half + 24, N - 24):
            r = np.sqrt((X - cx) ** 2 + (Y - cy) ** 2)
            rivet = smoothstep(10, 6, r)
            col = lerp(col, IRON * 2.0, rivet)
            h = h + 0.4 * rivet
    # The lock: a brass plate at the right of the door's middle, a keyhole in it.
    plate = smoothstep(2, 0, np.maximum(np.abs(X - 400) - 34, np.abs(Y - 256) - 52))
    plate = np.broadcast_to(plate, (N, N))
    brass = np.array([0.62, 0.48, 0.20]) * (1 + 0.15 * noise(1103, 0.6))[..., None]
    col = lerp(col, brass, plate)
    h = h + 0.3 * plate
    hole = np.maximum(smoothstep(12, 9, np.sqrt((X - 400) ** 2 + (Y - 240) ** 2)),
                      smoothstep(2, 0, np.maximum(np.abs(X - 400) - 5, np.abs(Y - 262) - 20)))
    col = lerp(col, np.zeros(3), hole)
    h = h - 0.5 * hole
    return finish(col, h, 5.0)


def switch_granite():
    """A switch on a granite wall: an iron plate 0.5 m wide in the middle of the tile, a lever up from its pivot with a
    round knob. Meant for a 1 m wall (`offset 0.5,0` centres it)."""
    wall = granite_wall()
    wall_n = normals["map"]
    plate = smoothstep(2, 0, np.maximum(np.abs(X - 256) - 64, np.abs(Y - 300) - 96))
    plate = np.broadcast_to(plate, (N, N))
    # The lever: from the pivot (256, 330) up and to the right, a knob at its end.
    ax, ay, bx, by = 256.0, 330.0, 300.0, 200.0
    t = np.clip(((X - ax) * (bx - ax) + (Y - ay) * (by - ay)) / ((bx - ax) ** 2 + (by - ay) ** 2), 0, 1)
    d = np.sqrt((X - (ax + t * (bx - ax))) ** 2 + (Y - (ay + t * (by - ay))) ** 2)
    lever = np.maximum(smoothstep(9, 6, d), smoothstep(20, 16, np.sqrt((X - bx) ** 2 + (Y - by) ** 2)))
    pivot = smoothstep(18, 14, np.sqrt((X - ax) ** 2 + (Y - ay) ** 2))
    mott = noise(1111, 0.8)
    col = IRON * (1.2 + 0.2 * mott)[..., None]
    col = lerp(col, IRON * 2.4, np.maximum(lever, pivot))
    h = 0.4 * plate + 0.8 * np.maximum(lever, pivot) + 0.05 * mott
    for cx, cy in ((206, 220), (306, 220), (206, 380), (306, 380)):
        r = np.sqrt((X - cx) ** 2 + (Y - cy) ** 2)
        rivet = smoothstep(8, 5, r)
        col = lerp(col, IRON * 2.0, rivet)
        h = h + 0.3 * rivet
    plate_col = finish(col, h, 5.0)
    m = np.maximum(plate, np.maximum(lever, pivot))
    n = lerp(wall_n, normals["map"], m) * 2 - 1
    normals["map"] = n / np.linalg.norm(n, axis=-1, keepdims=True) * 0.5 + 0.5
    return np.clip(lerp(wall, plate_col, m), 0, 1)


# ---------------------------------------------------------------- the bat cave (plan bat-cave)

CAVE_DARK = np.array([0.27, 0.25, 0.22])
CAVE_LIGHT = np.array([0.50, 0.47, 0.41])
EARTH = np.array([0.30, 0.24, 0.17])
EARTH_LIGHT = np.array([0.43, 0.36, 0.27])


def cave_rock(seed, damp):
    """Natural rock, grey-brown, no joints: big lumps, faint strata, thin fissures; damp streaks running down."""
    big = noise(seed, 1.8)
    mid = noise(seed + 1, 1.1)
    fine = noise(seed + 2, 0.5)
    strata = noise(seed + 3, 1.3, sx=7)
    cr = smoothstep(0.94, 1.0, 1 - np.abs(noise(seed + 4, 1.4)))
    h = 1.6 * big + 0.45 * mid + 0.2 * strata - 0.3 * cr
    # The colour keeps little of the big lumps: a 2 m tile's blotches repeat into a grid on a long wall.
    col = lerp(CAVE_DARK, CAVE_LIGHT, np.clip(0.5 + 0.1 * strata + 0.12 * mid + 0.04 * big, 0, 1))
    col *= (1 + 0.06 * fine + 0.06 * speckle(seed + 5, 0.02) - 0.45 * cr)[..., None]
    if damp:  # water seeping down the face: darker, a little green-brown
        wet = smoothstep(0.6, 1.6, noise(seed + 6, 1.2, sy=8)) * damp
        col = lerp(col, col * np.array([0.62, 0.64, 0.58]), wet)
    return col, h


def cave_wall():
    col, h = cave_rock(901, 0.5)
    return finish(col, h, 4.5, ROUGH_HOLLOWS)


def cave_ceiling():
    col, h = cave_rock(911, 0.0)
    return finish(col * 0.82, h, 4.5, ROUGH_HOLLOWS)


def cave_floor():
    """Packed earth and grit, pebbles, the rock showing through in places; bat droppings dark in the hollows."""
    big = noise(921, 1.6)
    mid = noise(922, 1.0)
    fine = noise(923, 0.5)
    earth = lerp(EARTH, EARTH_LIGHT, np.clip(0.5 + 0.18 * mid + 0.1 * fine, 0, 1))
    rock_col, rock_h = cave_rock(931, 0.0)
    bare = smoothstep(0.6, 1.2, big)
    col = lerp(earth, rock_col, bare)
    base = 0.25 * mid + 0.1 * fine
    h = base + (0.6 + 0.6 * rock_h - base) * bare
    # Pebbles: small round bumps, lighter.
    rng = random.Random(924)
    peb = np.zeros((N, N), dtype=np.float32)
    for _ in range(260):
        cx, cy, r = rng.uniform(0, N), rng.uniform(0, N), rng.uniform(2.5, 7.0)
        dx = (X - cx + N / 2) % N - N / 2
        dy = (Y - cy + N / 2) % N - N / 2
        peb = np.maximum(peb, smoothstep(r, r * 0.4, np.sqrt(dx * dx + dy * dy)))
    col = lerp(col, CAVE_LIGHT * (0.85 + 0.1 * fine[..., None]), peb * 0.8 * (1 - bare))
    h += 0.5 * peb * (1 - bare)
    dung = smoothstep(0.9, 1.5, noise(925, 1.1)) * (1 - bare)
    col = lerp(col, np.array([0.14, 0.12, 0.09]), dung * 0.7)
    return finish(col, h, 4.0, ROUGH_HOLLOWS)


# ---------------------------------------------------------------- the bog cave (plan bog-cave)

PEAT_DARK = np.array([0.21, 0.16, 0.115])
PEAT_LIGHT = np.array([0.44, 0.345, 0.24])
PEAT_ROOT = np.array([0.56, 0.46, 0.33])


def peat(seed, layers, strands):
    """Cut peat, dark brown: soft lumps, `layers` how strongly it lies in beds, `strands` how thick the pale root hairs."""
    big = noise(seed, 1.7)
    mid = noise(seed + 1, 0.9)
    fine = noise(seed + 2, 0.4)
    beds = noise(seed + 3, 1.2, sx=8)
    root = smoothstep(0.93, 0.99, 1 - np.abs(noise(seed + 4, 1.3, sy=4))) * smoothstep(-0.2, 0.8, noise(seed + 5, 1.1)) * strands
    h = 0.9 * big + 0.5 * mid + 0.2 * fine + 0.45 * beds * layers + 0.35 * root
    col = lerp(PEAT_DARK, PEAT_LIGHT, np.clip(0.42 + 0.16 * mid + 0.2 * beds * layers + 0.08 * fine, 0, 1))
    col = col * (1 + 0.08 * speckle(seed + 6, 0.03))[..., None]
    return lerp(col, PEAT_ROOT, root * 0.7), h


def bog_wall():
    col, h = peat(941, 1.0, 1.0)
    return finish(col, h, 4.0, ROUGH_HOLLOWS)


def bog_floor():
    """Trodden mud, wet in its hollows, a little moss."""
    col, h = peat(951, 0.0, 0.3)
    moss = smoothstep(0.7, 1.5, noise(958, 1.2))
    col = lerp(col, np.array([0.17, 0.20, 0.08]), moss * 0.6)
    return finish(col, h * 0.7, 3.5, ROUGH_HOLLOWS)


def bog_ceiling():
    col, h = peat(961, 0.0, 1.6)
    return finish(col * 0.9, h, 4.5, ROUGH_HOLLOWS)


# ---------------------------------------------------------------- the fire proving grounds (plan fire-proving-grounds)

ASH = np.array([0.52, 0.49, 0.45])
CLAY_BAKED = np.array([0.43, 0.285, 0.215])
CHAR = np.array([0.105, 0.095, 0.09])
CHAR_WORN = np.array([0.30, 0.25, 0.20])


def cells(seed, across):
    """Rounded cells over the tile, jittered off a grid `across` wide: distance to the nearest border (0 in the joint, in
    cell sizes), a random number 0 to 1 per cell."""
    rng = np.random.default_rng(seed)
    size = N / across
    wx, wy = X + size * 0.10 * noise(seed + 1, 1.4), Y + size * 0.10 * noise(seed + 2, 1.4)
    first = np.full((N, N), 1e9, np.float32)
    second = np.full((N, N), 1e9, np.float32)
    owner = np.zeros((N, N), np.float32)
    for j in range(across):
        for i in range(across):
            cx = (i + 0.5 * (j % 2) + 0.5 + rng.uniform(-0.27, 0.27)) * size
            cy = (j + 0.5 + rng.uniform(-0.24, 0.24)) * size
            dx = (wx - cx + N / 2) % N - N / 2
            dy = ((wy - cy + N / 2) % N - N / 2) * 1.2  # wider than high, as laid stones
            d = np.sqrt(dx * dx + dy * dy) / size
            nearer = d < first
            second = np.where(nearer, first, np.minimum(second, d))
            owner = np.where(nearer, rng.random(), owner)
            first = np.where(nearer, d, first)
    return second - first, owner


def hearth_wall():
    """Round field stones laid in clay that the fires baked red, sooty in patches."""
    edge, owner = cells(971, 4)
    fine, mid = noise(974, 0.5), noise(975, 1.0)
    stone_in = smoothstep(0.05, 0.17, edge)
    dome = smoothstep(0.0, 0.62, edge)
    grey = lerp(np.array([0.36, 0.34, 0.32]), np.array([0.58, 0.53, 0.46]), owner)
    grey = lerp(grey, np.array([0.55, 0.37, 0.29]), smoothstep(0.78, 0.8, (owner * 7.3) % 1.0) * 0.7)  # a red granite
    stones = grey * (1 + 0.09 * mid + 0.09 * fine + 0.1 * speckle(976, 0.04))[..., None]
    clay = CLAY_BAKED * (0.8 + 0.12 * mid + 0.1 * fine)[..., None]
    col = lerp(clay, stones, stone_in)
    soot = smoothstep(0.1, 1.6, noise(977, 1.3, sy=2.5))
    col = lerp(col, col * 0.42, soot * 0.8)
    h = 1.9 * dome + 0.18 * mid * stone_in + 0.1 * fine
    return finish(col, h, 4.5, 0.5)


def hearth_floor():
    """Clay baked hard and cracked, grey ash trodden over it, bits of charcoal."""
    fine, mid = noise(982, 0.45), noise(983, 1.0)
    crack = cracks(984, 9, 90, 2.2)
    clay = CLAY_BAKED * (0.78 + 0.1 * mid + 0.08 * fine)[..., None]
    ash = ASH * (0.8 + 0.09 * mid + 0.1 * fine)[..., None]
    over = smoothstep(-0.7, 0.7, noise(985, 1.5) + 0.25 * mid)
    col = lerp(clay, ash, over * 0.88)
    col = lerp(col, CHAR, crack * 0.75 * (1 - 0.6 * over))
    coal = smoothstep(0.985, 1.0, 1 - np.abs(noise(986, 0.75) - 1.9) * 0.4) + speckle(987, 0.004) * 0.0
    col = lerp(col, CHAR, np.clip(coal, 0, 1) * 0.85)
    h = 0.35 * mid + 0.15 * fine + 0.25 * over - 0.7 * crack * (1 - over) + 0.5 * coal
    return finish(col, h, 3.5, ROUGH_HOLLOWS)


def hearth_ceiling():
    """Oak logs side by side, charred by the fires under them: the char split into small plates."""
    logs = 4
    pitch = N / logs
    k = np.floor(Y / pitch)
    across = (Y / pitch - k) * 2 - 1
    round_ = np.sqrt(np.clip(1 - across * across * 0.96, 0, 1))
    tint = np.random.default_rng(991).uniform(0.8, 1.25, logs)[k.astype(int) % logs]
    grain = noise(992, 1.0, sx=9)
    fine = noise(993, 0.5)
    # The plates: borders along and across the grain.
    plate = np.minimum(np.abs(noise(994, 0.9, sx=2.2)), np.abs(noise(995, 0.9, sy=1.6)))
    split = smoothstep(0.10, 0.0, plate)
    worn = smoothstep(0.3, 1.5, noise(996, 1.3, sx=3))
    col = lerp(CHAR * 1.35, CHAR_WORN, worn) * (tint * (1 + 0.14 * grain + 0.1 * fine))[..., None]
    col = lerp(col, CHAR * 0.5, split * 0.8)
    col *= (0.35 + 0.65 * smoothstep(0.05, 0.6, round_))[..., None]
    h = 3.2 * round_ + 0.15 * grain - 0.45 * split
    return finish(col, h, 4.5, 0.5)


def hearth_door():
    """A granite slab, the hearth fire's sign cut into it and rubbed with ochre: a sun, its rays, a zigzag over and under."""
    big, mid, fine = noise(1001, 1.7), noise(1002, 1.0), noise(1003, 0.45)
    dx, dy = X - N / 2, Y - N / 2
    r = np.sqrt(dx * dx + dy * dy) / N
    a = np.arctan2(dy, dx)
    ring = np.maximum(smoothstep(0.014, 0.007, np.abs(r - 0.10)), smoothstep(0.014, 0.007, np.abs(r - 0.17)))
    ray = np.abs(((a / (2 * math.pi) * 12) % 1) - 0.5) * (2 * math.pi / 12) * r
    rays = smoothstep(0.012, 0.006, ray) * smoothstep(0.20, 0.21, r) * smoothstep(0.31, 0.30, r)
    tooth = np.abs(((X / N * 8) % 1) - 0.5) * 0.09
    zig = np.maximum(smoothstep(0.013, 0.007, np.abs(np.abs(dy) / N - 0.36 - tooth)),
                     smoothstep(0.013, 0.007, np.abs(np.abs(dy) / N - 0.41 - tooth)))
    cut = np.clip(np.maximum(np.maximum(ring, rays), zig), 0, 1)
    col = np.array([0.44, 0.42, 0.40]) * (1 + 0.05 * big + 0.07 * mid + 0.09 * fine + 0.1 * speckle(1004, 0.05))[..., None]
    col = lerp(col, np.array([0.60, 0.23, 0.10]) * (1 + 0.12 * fine)[..., None], cut * 0.85)
    col = lerp(col, col * 0.5, smoothstep(0.5, 1.7, noise(1005, 1.4)) * 0.7)
    h = 0.35 * big + 0.25 * mid + 0.12 * fine - 1.1 * cut
    return finish(col, h, 4.0, ROUGH_HOLLOWS)


# ---------------------------------------------------------------- the crater of the black stone (plan vilkakalnis-mine)


def scorched(seed):
    """Rock that ran and set again: near black, smooth lumps, a grey crust left in patches, cracks from its cooling."""
    col, h = cave_rock(seed, 0.0)
    fine = noise(seed + 7, 0.5)
    glass = np.array([0.20, 0.195, 0.215]) * (1 + 0.12 * noise(seed + 8, 1.2) + 0.08 * fine)[..., None]
    crust = smoothstep(0.7, 1.7, noise(seed + 9, 1.3))
    d, _ = cells(seed + 10, 5)
    split = smoothstep(0.09, 0.01, d + 0.03 * noise(seed + 11, 1.0))
    col = lerp(glass, col * 0.75, crust * 0.8) * (1 - 0.55 * split)[..., None]
    return col, 0.75 * h - 0.5 * split + 0.12 * crust


def scorched_wall():
    col, h = scorched(1101)
    return finish(col, h, 4.5, ROUGH_HOLLOWS)


def scorched_floor():
    """The same underfoot, grey dust trodden into it."""
    col, h = scorched(1121)
    dust = smoothstep(-0.3, 1.4, noise(1141, 1.2) + 0.3 * noise(1142, 0.5))
    col = lerp(col, np.array([0.36, 0.34, 0.31]) * (1 + 0.1 * noise(1143, 0.5))[..., None], dust * 0.7)
    return finish(col, h * (1 - 0.35 * dust), 4.0, ROUGH_HOLLOWS)


# Every generator the fork brought; INDOOR: the ones this game writes (the rows of content/tables/textures.tsv).
TEXTURES = [
    ("door_wood", door_wood),
    ("door_iron", door_iron),
    ("switch_granite", switch_granite),
    ("wall_plaster", wall_plaster),
    ("wall_plaster_worn", wall_plaster_worn),
    ("wall_plaster_broken", wall_plaster_broken),
    ("wall_stone", wall_stone),
    ("wall_stone_cracked", wall_stone_cracked),
    ("wall_stone_sand", wall_stone_sand),
    ("wall_rough", wall_rough),
    ("wall_rough_strata", wall_rough_strata),
    ("wall_sandstone", wall_sandstone),
    ("wall_sandstone_worn", wall_sandstone_worn),
    ("wall_wetstone", wall_wetstone),
    ("wall_wetstone_moss", wall_wetstone_moss),
    ("wall_basalt", wall_basalt),
    ("wall_basalt_glow", wall_basalt_glow),
    ("wall_granite", wall_granite),
    ("wall_granite_worn", wall_granite_worn),
    ("floor_slabs", floor_slabs),
    ("floor_sand", floor_sand),
    ("floor_cracked", floor_cracked),
    ("floor_sandstone", floor_sandstone),
    ("floor_wetstone", floor_wetstone),
    ("floor_basalt", floor_basalt),
    ("floor_granite", floor_granite),
    ("ceiling_stars", ceiling_stars),
    ("ceiling_slabs", ceiling_slabs),
    ("ceiling_rough", ceiling_rough),
    ("ceiling_sandstone", ceiling_sandstone),
    ("ceiling_sandstone_cracked", ceiling_sandstone_cracked),
    ("ceiling_sandstone_sandy", ceiling_sandstone_sandy),
    ("ceiling_wetstone", ceiling_wetstone),
    ("ceiling_basalt", ceiling_basalt),
    ("ceiling_granite", ceiling_granite),
    ("rock", rock),
    ("cave_wall", cave_wall),
    ("cave_floor", cave_floor),
    ("cave_ceiling", cave_ceiling),
    ("bog_wall", bog_wall),
    ("bog_floor", bog_floor),
    ("bog_ceiling", bog_ceiling),
    ("hearth_wall", hearth_wall),
    ("hearth_floor", hearth_floor),
    ("hearth_ceiling", hearth_ceiling),
    ("hearth_door", hearth_door),
    ("scorched_wall", scorched_wall),
    ("scorched_floor", scorched_floor),
]
INDOOR = ["wall_stone", "wall_granite", "floor_slabs", "floor_granite",
          "ceiling_rough", "ceiling_granite", "door_wood", "door_iron", "switch_granite",
          "cave_wall", "cave_floor", "cave_ceiling",
          "bog_wall", "bog_floor", "bog_ceiling",
          "hearth_wall", "hearth_floor", "hearth_ceiling", "hearth_door",
          "scorched_wall", "scorched_floor"]


def to_image(a):
    return Image.fromarray((np.clip(a, 0, 1) * 255 + 0.5).astype(np.uint8))


def main(out_dir, preview, only=None):
    images = {}
    for name, fn in TEXTURES:
        if name not in (only or INDOOR):
            continue
        normals["map"] = None
        out = fn()
        if normals["map"] is not None:
            to_image(normals["map"]).save(os.path.join(out_dir, name + "_n.png"), optimize=True)
        img = to_image(out)
        img.save(os.path.join(out_dir, name + ".png"), optimize=True)
        images[name] = img
        print("wrote", name)
    if preview:  # the textures written, side by side
        q = N // 2
        sheet = Image.new("RGB", (q * 4, q * ((len(images) + 3) // 4)), (0, 0, 0))
        for k, img in enumerate(images.values()):
            sheet.paste(img.resize((q, q)), ((k % 4) * q, (k // 4) * q))
        sheet.save(preview)
        print("wrote", preview)


if __name__ == "__main__":
    here = os.path.dirname(os.path.abspath(__file__))
    args = sys.argv[1:]
    preview_path = None
    if "--preview" in args:
        i = args.index("--preview")
        preview_path = args[i + 1]
        del args[i:i + 2]
    only = None
    if "--only" in args:  # these textures only, e.g. --only wall_stone,floor_slabs
        i = args.index("--only")
        only = set(args[i + 1].split(","))
        del args[i:i + 2]
    main(args[0] if args else os.path.join(here, "..", "..", "media", "textures", "indoor"), preview_path, only)
