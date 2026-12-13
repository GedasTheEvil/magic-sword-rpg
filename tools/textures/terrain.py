"""Generate the terrain surface textures in media/textures/terrain/ (RGB, 512 x 512 each), one per surface kind
(plan map-outdoor; the kinds and their order: SURFACE_NAMES in src/world/region.h).

    python3 tools/textures/terrain.py [out_dir] [--preview preview.png] [--only name,name]

Each texture tiles with itself (all noise periodic, FFT synthesis) and covers TILE_METRES of ground (the game's
terrain mesh, src/game/terrain_view.cpp, keeps the same number). Beside each one, <name>_n.png: a tangent-space normal
map of the same height field (u east, v north), the relief left to the lights as on dungeon-crawl's surfaces. The
helpers (noise, soften, normal_map, cavity, finish) are dungeon-crawl's tools/textures/surfaces.py (plan
engine-bootstrap there), unchanged.
"""

import math
import os
import random
import sys
from functools import lru_cache

import numpy as np
from PIL import Image, ImageDraw

N = 512
TILE_METRES = 4.0  # ground a texture covers, a side
EDGE = 56

Y = np.arange(N, dtype=np.float32)[:, None]
X = np.arange(N, dtype=np.float32)[None, :]


# ---------------------------------------------------------------- helpers (dungeon-crawl's surfaces.py)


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


def soften(a, sigma):
    """Periodic Gaussian blur."""
    fy = np.fft.fftfreq(N)[:, None]
    fx = np.fft.fftfreq(N)[None, :]
    k = np.exp(-2 * (np.pi * sigma) ** 2 * (fx * fx + fy * fy))
    return np.real(np.fft.ifft2(np.fft.fft2(a) * k)).astype(np.float32)


def speckle(seed, density):
    """Sparse dark / light grains, -1..1."""
    rng = np.random.default_rng(seed)
    s = rng.random((N, N))
    return np.where(s < density, -1.0, np.where(s > 1 - density, 1.0, 0.0)).astype(np.float32)


normals = {"map": None}

NORMAL_SCALE = 3.2  # the world shader (render/lighting.cpp) undoes it for the ambient relief: keep both
NORMAL_SOFTEN = 2.2
CAVITY_SCALE = 0.52
CAVITY_REACH = 3.5
NORMAL_LIFT = 1.06


def finish(col, h, strength, hollows=1.0):
    """The colour with the relief left to the lights; the normal map of h goes to normals["map"]."""
    normals["map"] = normal_map(h, strength * NORMAL_SCALE)
    return np.clip(col * (NORMAL_LIFT * cavity(h, strength * CAVITY_SCALE * hollows))[..., None], 0, 1)


def normal_map(h, strength):
    """Tangent-space normal map of height field h (periodic, so it tiles), RGB = n * 0.5 + 0.5. u runs right, v up."""
    h = soften(h, NORMAL_SOFTEN)
    gx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * 0.5 * strength
    gy = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * 0.5 * strength  # down the image: v falls
    n = np.stack([-gx, gy, np.ones_like(h)], -1)
    n /= np.linalg.norm(n, axis=-1, keepdims=True)
    return n * 0.5 + 0.5


def cavity(h, depth):
    below = soften(h, CAVITY_REACH) - soften(h, 1.2)
    return np.clip(1 - depth * np.maximum(below, 0), 0.55, 1)


# ---------------------------------------------------------------- stones and blades


def wrapped_disc(img, d, cx, cy, rx, ry, fill):
    """An ellipse drawn at its place and its wrapped copies, so the texture still tiles."""
    for ox in (-N, 0, N):
        for oy in (-N, 0, N):
            x, y = cx + ox, cy + oy
            if x + rx < 0 or x - rx > N or y + ry < 0 or y - ry > N:
                continue
            d.ellipse([x - rx, y - ry, x + rx, y + ry], fill=fill)


def stones(seed, count, r0, r1):
    """Rounded stones: a height bump per stone (0 around, up to 1 on top) and an id field (0 none, 1.. per stone)."""
    rng = random.Random(seed)
    h = np.zeros((N, N), np.float32)
    ids = np.zeros((N, N), np.float32)
    for k in range(count):
        img = Image.new("L", (N, N), 0)
        d = ImageDraw.Draw(img)
        cx, cy = rng.uniform(0, N), rng.uniform(0, N)
        r = rng.uniform(r0, r1)
        wrapped_disc(img, d, cx, cy, r, r * rng.uniform(0.6, 1.0), 255)
        m = np.asarray(img, np.float32) / 255
        m = soften(m, r * 0.35)
        h = np.maximum(h, m)
        ids = np.where(m > 0.5, k + 1, ids)
    return h, ids


def blades(seed, count, length):
    """Grass blades: short strokes leaning one way with spread, wrapped; 0..1 coverage."""
    rng = random.Random(seed)
    img = Image.new("L", (N * 2, N * 2), 0)
    d = ImageDraw.Draw(img)
    for _ in range(count):
        x, y = rng.uniform(0, N), rng.uniform(0, N)
        a = -math.pi / 2 + rng.gauss(0, 0.5)
        ln = length * rng.uniform(0.5, 1.2)
        for ox in (-N, 0, N):
            for oy in (-N, 0, N):
                x0, y0 = (x + ox) * 2, (y + oy) * 2
                x1, y1 = x0 + math.cos(a) * ln * 2, y0 + math.sin(a) * ln * 2
                if max(x0, x1) < 0 or min(x0, x1) > N * 2 or max(y0, y1) < 0 or min(y0, y1) > N * 2:
                    continue
                d.line([(x0, y0), (x1, y1)], fill=int(rng.uniform(120, 255)), width=3)
    return np.asarray(img.resize((N, N), Image.LANCZOS), np.float32) / 255


# ---------------------------------------------------------------- the surfaces


GRASS = np.array([0.28, 0.42, 0.16])
GRASS_LIGHT = np.array([0.44, 0.56, 0.22])
GRASS_DRY = np.array([0.52, 0.52, 0.26])
EARTH = np.array([0.40, 0.30, 0.20])
EARTH_LIGHT = np.array([0.52, 0.41, 0.28])
SAND = np.array([0.80, 0.72, 0.54])
SAND_DARK = np.array([0.68, 0.59, 0.42])
GRAVEL = np.array([0.55, 0.52, 0.47])
ROCK = np.array([0.45, 0.45, 0.44])
ROCK_LIGHT = np.array([0.62, 0.61, 0.58])
MUD = np.array([0.30, 0.27, 0.19])
MUD_GREEN = np.array([0.27, 0.31, 0.19])


def grass():
    big = noise(101, 1.5)
    mid = noise(102, 1.0)
    b1 = blades(103, 5200, 10)
    b2 = blades(104, 2600, 14)
    col = lerp(GRASS, GRASS_LIGHT, np.clip(0.45 + 0.18 * big + 0.12 * mid, 0, 1))
    col = lerp(col, GRASS_DRY, np.clip(smoothstep(0.9, 2.0, noise(105, 1.3)) * 0.6, 0, 1))
    col = lerp(col, GRASS * 0.55, 0.5 * np.clip(1 - b1 - b2, 0, 1))  # the shade between the blades
    col = lerp(col, GRASS_LIGHT * 1.15, 0.35 * b2)
    col *= (1 + 0.06 * noise(106, 0.5))[..., None]
    h = 0.8 * b1 + 1.0 * b2 + 0.25 * big
    return finish(col, h, 1.6, hollows=0.4)


def dirt():
    big = noise(201, 1.4)
    mid = noise(202, 0.9)
    pebbles, _ = stones(203, 70, 2.5, 6)
    col = lerp(EARTH, EARTH_LIGHT, np.clip(0.45 + 0.2 * big + 0.12 * mid, 0, 1))
    col = lerp(col, GRAVEL, 0.7 * pebbles)
    col *= (1 + 0.07 * noise(204, 0.5) + 0.05 * speckle(205, 0.02))[..., None]
    h = 0.5 * big + 0.3 * mid + 1.2 * pebbles
    return finish(col, h, 2.0)


def sand():
    big = noise(301, 1.6)
    ripples = np.sin(2 * np.pi * (6 * Y + 2 * X) / N + 2.2 * noise(302, 1.6, sx=0.4))
    col = lerp(SAND_DARK, SAND, np.clip(0.55 + 0.2 * big + 0.12 * ripples, 0, 1))
    col *= (1 + 0.05 * noise(303, 0.5) + 0.06 * speckle(304, 0.03))[..., None]
    h = 0.6 * ripples + 0.4 * big
    return finish(col, h, 1.2)


def road():
    """Packed earth with gravel, worn lighter: no ruts, the texture lies the same way whatever way the road runs."""
    big = noise(401, 1.4)
    mid = noise(402, 0.9)
    pebbles, _ = stones(403, 220, 1.5, 4)
    col = lerp(EARTH * 1.1, EARTH_LIGHT * 1.2, np.clip(0.55 + 0.15 * big + 0.1 * mid, 0, 1))
    col = lerp(col, GRAVEL, 0.6 * pebbles)
    col *= (1 + 0.06 * noise(404, 0.5) + 0.05 * speckle(405, 0.03))[..., None]
    h = 0.3 * big + 0.2 * mid + 0.9 * pebbles
    return finish(col, h, 2.0)


def rock():
    big = noise(501, 1.7)
    mid = noise(502, 1.1)
    fine = noise(503, 0.5)
    slabs, ids = stones(504, 26, 30, 70)
    rng = np.random.default_rng(505)
    tone = rng.uniform(-0.12, 0.12, int(ids.max()) + 1)
    tone[0] = 0
    col = lerp(ROCK, ROCK_LIGHT, np.clip(0.45 + 0.15 * big + 0.12 * mid + tone[ids.astype(int)], 0, 1))
    lichen = smoothstep(1.0, 1.8, noise(506, 1.2)) * 0.5
    col = lerp(col, np.array([0.55, 0.58, 0.40]), lichen)
    col *= (1 + 0.06 * fine + 0.05 * speckle(507, 0.02))[..., None]
    h = 1.2 * big + 0.4 * mid + 0.8 * slabs + 0.1 * fine
    return finish(col, h, 2.6)


def lakebed():
    big = noise(601, 1.5)
    mid = noise(602, 0.9)
    pebbles, _ = stones(603, 90, 2, 5)
    col = lerp(MUD, MUD_GREEN, np.clip(0.5 + 0.25 * big + 0.1 * mid, 0, 1))
    col = lerp(col, GRAVEL * 0.8, 0.5 * pebbles)
    col *= (1 + 0.05 * noise(604, 0.5))[..., None]
    h = 0.5 * big + 0.25 * mid + 0.9 * pebbles
    return finish(col, h, 1.6)


def field():
    """Ploughed earth (plan village-map): furrows running east and west, clods along their ridges."""
    big = noise(701, 1.4)
    wobble = noise(702, 1.6, sx=0.3)
    furrows = np.sin(2 * np.pi * 16 * Y / N + 0.8 * wobble)  # 16 furrows a 4 m tile: one every 25 cm
    clods, _ = stones(703, 160, 2, 6)
    ridge = smoothstep(-0.2, 0.9, furrows)
    col = lerp(EARTH * 0.8, EARTH_LIGHT, np.clip(0.35 + 0.35 * ridge + 0.12 * big, 0, 1))
    col = lerp(col, EARTH_LIGHT * 1.1, 0.4 * clods * ridge)
    col *= (1 + 0.06 * noise(704, 0.5) + 0.05 * speckle(705, 0.02))[..., None]
    h = 1.2 * furrows + 0.25 * big + 0.6 * clods
    return finish(col, h, 2.2)


def needles(seed, count, length):
    """Fallen pine needles: thin straight strokes every way, wrapped; 0..1 coverage and a tone per stroke."""
    rng = random.Random(seed)
    img = Image.new("L", (N * 2, N * 2), 0)
    d = ImageDraw.Draw(img)
    for _ in range(count):
        x, y = rng.uniform(0, N), rng.uniform(0, N)
        a = rng.uniform(0, math.pi)
        ln = length * rng.uniform(0.6, 1.2)
        for ox in (-N, 0, N):
            for oy in (-N, 0, N):
                x0, y0 = (x + ox) * 2, (y + oy) * 2
                x1, y1 = x0 + math.cos(a) * ln * 2, y0 + math.sin(a) * ln * 2
                if max(x0, x1) < 0 or min(x0, x1) > N * 2 or max(y0, y1) < 0 or min(y0, y1) > N * 2:
                    continue
                d.line([(x0, y0), (x1, y1)], fill=int(rng.uniform(140, 255)), width=2)
    return np.asarray(img.resize((N, N), Image.LANCZOS), np.float32) / 255


LITTER = np.array([0.36, 0.25, 0.14])
LITTER_LIGHT = np.array([0.55, 0.40, 0.22])
LEAF = np.array([0.56, 0.38, 0.16])
MOSS = np.array([0.27, 0.36, 0.14])
MOSS_LIGHT = np.array([0.42, 0.48, 0.20])
MOSS_RED = np.array([0.50, 0.30, 0.18])


def forest():
    """The forest floor (plan village-map): dark earth under fallen needles, old leaves and a few moss patches."""
    big = noise(801, 1.5)
    mid = noise(802, 0.9)
    lines = needles(803, 4200, 9)
    leaves, ids = stones(805, 110, 7, 15)
    rng = np.random.default_rng(806)
    tone = rng.uniform(-0.35, 0.1, int(ids.max()) + 1)
    col = lerp(MUD * 0.8, LITTER, np.clip(0.5 + 0.2 * big + 0.12 * mid, 0, 1))
    col = lerp(col, LITTER_LIGHT * 1.1, 0.9 * lines)
    col = lerp(col, LEAF * (1 + tone[ids.astype(int)])[..., None], 0.55 * smoothstep(0.2, 0.7, leaves))
    col = lerp(col, MOSS, 0.6 * smoothstep(0.8, 1.6, noise(807, 1.3)))
    col *= (1 + 0.06 * noise(808, 0.5))[..., None]
    h = 0.5 * big + 0.3 * mid + 0.5 * lines + 0.6 * leaves
    return finish(col, h, 1.8)


def moss():
    """Bog moss (plan village-map): soft green and rusty cushions, wet dark hollows between them."""
    big = noise(901, 1.5)
    cushions = noise(902, 1.4, lo=4)
    fine = noise(903, 0.6)
    col = lerp(MOSS, MOSS_LIGHT, np.clip(0.5 + 0.25 * cushions + 0.1 * fine, 0, 1))
    col = lerp(col, MOSS_RED, 0.55 * smoothstep(0.5, 1.5, noise(904, 1.4)))
    col = lerp(col, MUD * 0.6, 0.6 * smoothstep(-0.6, -1.4, cushions))
    col *= (1 + 0.05 * fine + 0.03 * speckle(905, 0.03))[..., None]
    h = 1.0 * cushions + 0.3 * big + 0.25 * fine
    return finish(col, h, 1.6, hollows=1.3)


TEXTURES = [("grass", grass), ("dirt", dirt), ("sand", sand), ("road", road), ("rock", rock), ("lakebed", lakebed),
            ("field", field), ("forest", forest), ("moss", moss)]


def to_image(a):
    return Image.fromarray((np.clip(a, 0, 1) * 255 + 0.5).astype(np.uint8))


def main(out_dir, preview, only=None):
    os.makedirs(out_dir, exist_ok=True)
    images = {}
    for name, fn in TEXTURES:
        if only and name not in only:
            continue
        normals["map"] = None
        img = to_image(fn())
        img.save(os.path.join(out_dir, name + ".png"), optimize=True)
        to_image(normals["map"]).save(os.path.join(out_dir, name + "_n.png"), optimize=True)
        images[name] = img
        print("wrote", name)
    if preview:  # each texture 2 x 2, to see it tile
        sheet = Image.new("RGB", (N * len(images), N), (0, 0, 0))
        for k, img in enumerate(images.values()):
            half = img.resize((N // 2, N // 2))
            for ox in (0, N // 2):
                for oy in (0, N // 2):
                    sheet.paste(half, (k * N + ox, oy))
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
    only_names = None
    if "--only" in args:
        i = args.index("--only")
        only_names = set(args[i + 1].split(","))
        del args[i:i + 2]
    main(args[0] if args else os.path.join(here, "..", "..", "media", "textures", "terrain"), preview_path, only_names)
