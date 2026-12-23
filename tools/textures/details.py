"""Generate the tiling detail pictures of buildings (plan building-detail-textures) in media/textures/detail/: one
NAME.png and NAME_n.png per layer, 512 x 512, shared by every building.

    python3 tools/textures/details.py [out_dir] [--only name,name]

NAME.png: red a factor on the wall's colour (half: 1, the mean outside the joints is exactly that), green the joint
(255 in the mortar, a seam or a gap; 0 on a brick, a board, a tile), blue unused. NAME_n.png: the tangent-space normal, u right, v
up. Picture row 0 is v = 1 (the game loads bottom up). All noise is periodic. How many bricks, boards or tiles a picture
holds: LAYERS, the same numbers as src/render/detail.cpp and tools/blender/models/common.py (DETAIL).
"""

import os
import sys

import numpy as np
from PIL import Image

N = 512
HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "..", "..", "media", "textures", "detail")


def noise(seed, p=1.0, su=1.0, sv=1.0, lo=1.0, hi=N / 2):
    """Periodic noise [v, u], mean 0, std 1; amplitude f^-p; su / sv > 1 stretch it along u / v; lo, hi: waves a picture."""
    f = np.fft.fft2(np.random.default_rng(seed).standard_normal((N, N)))
    ku, kv = np.meshgrid(np.fft.fftfreq(N, 1 / N), np.fft.fftfreq(N, 1 / N))
    k = np.hypot(ku * su, kv * sv)
    amp = np.where((k >= lo) & (k <= hi), np.maximum(k, 1e-6) ** -p, 0.0)
    out = np.fft.ifft2(f * amp).real
    return (out - out.mean()) / out.std()


def smooth(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


V, U = np.meshgrid((np.arange(N) + 0.5) / N, (np.arange(N) + 0.5) / N, indexing="ij")


def cells(nu, nv, size, offset):
    """Of nu x nv cells: (u, v) inside each (metres), the cell's number; the even rows moved by `offset` cells, as
    Blender's brick texture does."""
    y = V * nv
    row = np.floor(y)
    x = U * nu + np.where(row % 2 == 0, offset, 0.0)
    col = np.floor(x)
    return (x - col) * size[0] / nu, (y - row) * size[1] / nv, ((col % nu) + row * nu).astype(int)


def per_cell(seed, ids, lo, hi):
    return np.random.default_rng(seed).uniform(lo, hi, ids.max() + 1)[ids]


def pits(seed, level, p=0.6, lo=30, hi=120):
    """Small round holes: 1 in them."""
    n = noise(seed, p, lo=lo, hi=hi)
    return smooth(level, level + 0.7, n)


def wood_grain(seed, su=1.0):
    """Fibres along v: (colour, height in mm); dark drying cracks with ragged ends."""
    fine = noise(seed, 0.35, su=1.0, sv=26.0, lo=12, hi=250)
    broad = noise(seed + 1, 0.9, su=1.0, sv=12.0, lo=4, hi=60)
    lines = noise(seed + 2, 0.5, su=1.0, sv=60.0, lo=22, hi=160)
    crack = smooth(2.1, 2.9, lines + 0.5 * noise(seed + 3, 1.0, lo=2, hi=12))
    colour = 1 + 0.055 * fine + 0.05 * broad - 0.36 * crack
    return colour, 0.22 * fine + 0.3 * broad - 2.2 * crack


def wood(size):
    c, h = wood_grain(11)
    return c, h, np.zeros((N, N))


def plank(size):
    c, h = wood_grain(31)
    x, _, ids = cells(5, 1, size, 0.0)
    w = size[0] / 5
    d = np.minimum(x, w - x) * 1000 + 0.8 * noise(35, 1.2, sv=10.0, lo=2, hi=40)  # mm to the seam, a little ragged
    joint = 1 - smooth(2.0, 4.5, d)
    h = h + per_cell(36, ids, -1.0, 1.0) - 7 * (1 - smooth(2.0, 11.0, d))
    c = c * (1 - 0.35 * (1 - smooth(3.0, 14.0, d)))
    return c, h, joint


def masonry(dx, dy, ids):
    """Brick faces in mortar: dx, dy the distance to a brick's cell's edges (mm), ids its number."""
    ragged = 0.9 * noise(41, 1.0, lo=6, hi=90)
    r = 14.0  # mm: worn corners
    inset = lambda e: np.maximum(r - e, 0)  # noqa: E731
    d = np.where((dx < r) & (dy < r), r - np.hypot(inset(dx), inset(dy)), np.minimum(dx, dy)) - 1.5 + ragged
    joint = 1 - smooth(8.5, 11.5, d)
    grit = noise(42, 0.25, lo=40, hi=250)
    cloud = noise(43, 1.1, lo=5, hi=60)
    holes = pits(44, 1.9)
    drag = noise(45, 0.6, su=14.0, sv=1.0, lo=20, hi=160)  # the mould's marks along the brick
    face = 1 + 0.05 * grit + 0.075 * cloud + 0.03 * drag - 0.3 * holes
    mortar = 1 + 0.10 * grit + 0.08 * cloud - 0.25 * pits(46, 1.6)
    edge = 1 - smooth(11.0, 17.0, d)
    c = np.where(joint > 0.5, mortar, face * (1 - 0.18 * edge))
    h = 0.3 * grit + 0.55 * cloud + 0.25 * drag - 1.6 * holes + per_cell(47, ids, -0.8, 0.8)
    h = h * (1 - joint) + joint * (0.7 * grit + 0.5 * cloud) - 6.5 * (1 - smooth(7.5, 15.0, d))
    return c, h, joint


def brick(size):
    nu, nv = 4, 8
    x, y, ids = cells(nu, nv, size, 0.5)
    w, t = size[0] / nu, size[1] / nv
    return masonry(np.minimum(x, w - x) * 1000, np.minimum(y, t - y) * 1000, ids)


def net(size):
    """The castle's brick with its diaper (order_castle.py, NET): a whole period, 10 half bricks by 10 courses; a burnt
    header is a brick of its own, a joint on both its sides."""
    nh, nv = 10, 10
    w, t = size[0] / nh, size[1] / nv
    x, y = U * nh, V * nv
    h, row = np.floor(x).astype(int), np.floor(y).astype(int)
    burnt = lambda k: ((k + row) % 10 == 0) | ((k - row) % 10 == 0)  # noqa: E731
    seam = lambda k: ((k + (row + 1) % 2) % 2 == 0) | burnt(k) | burnt(k - 1)  # noqa: E731  (at the half brick k's left)
    left = np.where(seam(h), h, h - 1)
    right = np.where(seam(h + 1), h + 1, h + 2)
    dx = np.minimum(x - left, right - x) * w * 1000
    dy = np.minimum(y - row, row + 1 - y) * t * 1000
    return masonry(dx, dy, (left % nh) + row * nh)


def clay(size):
    """Moulded brick and ridge tiles: a fired face without joints."""
    grit, cloud = noise(141, 0.25, lo=40, hi=250), noise(143, 1.1, lo=3, hi=60)
    holes = pits(144, 1.8)
    c = 1 + 0.055 * grit + 0.09 * cloud - 0.32 * holes
    return c, 0.3 * grit + 0.8 * cloud - 1.6 * holes, np.zeros((N, N))


def shingle(size):
    """Split aspen shingles, v down the slope, each row's lower edge over the next."""
    nu, nv = 4, 4
    x, y, ids = cells(nu, nv, size, 0.5)
    w, t = size[0] / nu, size[1] / nv
    c, h = wood_grain(151)
    dx = np.minimum(x, w - x) * 1000 + 0.8 * noise(152, 1.2, sv=8.0, lo=3, hi=60)
    lip = (t - y) * 1000 + 1.6 * noise(153, 0.8, lo=8, hi=90) + per_cell(154, ids, -5.0, 5.0)
    joint = np.maximum(1 - smooth(1.5, 4.0, dx), 1 - smooth(6.0, 10.0, lip))
    c = c * per_cell(155, ids, 0.93, 1.07) * (1 - 0.38 * (1 - smooth(0.0, 40.0, y * 1000)))
    h = h + 9.0 * y / t + per_cell(156, ids, -1.2, 1.2) - 4.0 * (1 - smooth(1.5, 7.0, dx)) - 6.0 * (1 - smooth(5.0, 14.0, lip))
    return c, h, joint


def straw(size):
    """Thatch and hay: stalks down the slope (v), a little crossed, dark between the bundles."""
    a = noise(161, 0.25, su=1.0, sv=22.0, lo=18, hi=250)
    shear = lambda f, k: f[(np.arange(N)[:, None]), (np.arange(N)[None, :] + k * np.arange(N)[:, None] // 8) % N]  # noqa: E731
    b, d = shear(noise(162, 0.25, sv=16.0, lo=18, hi=200), 1), shear(noise(163, 0.25, sv=16.0, lo=18, hi=200), -1)
    top = np.maximum(a, np.maximum(b, d) - 0.5)
    bundle = noise(164, 0.8, sv=5.0, lo=4, hi=30)
    gap = 1 - smooth(-0.9, 0.1, top)
    c = 1 + 0.11 * top + 0.06 * bundle - 0.32 * gap
    return c, 0.9 * top + 0.9 * bundle - 1.2 * gap, np.zeros((N, N))


def turf(size):
    """Grass from above: short blades in every direction, dark between the tufts."""
    blades = np.max([noise(171 + k, 0.2, su=s, sv=v, lo=22, hi=230) for k, (s, v) in enumerate(((1, 5), (5, 1), (1, 3), (3, 1)))], 0)
    tuft = noise(176, 0.9, lo=5, hi=40)
    gap = 1 - smooth(-0.1, 0.8, blades)
    c = 1 + 0.12 * blades + 0.10 * tuft - 0.3 * gap
    return c, 1.0 * blades + 1.6 * tuft, np.zeros((N, N))


def cloth(size):
    """A plain weave, its threads uneven."""
    n = 96
    warp = np.sin(2 * np.pi * n * U) * np.where(np.floor(V * n) % 2 == 0, 1, -1)
    weft = np.sin(2 * np.pi * n * V)
    slub = noise(181, 0.6, su=1.0, sv=20.0, lo=10, hi=120) + noise(182, 0.6, su=20.0, sv=1.0, lo=10, hi=120)
    c = 1 + 0.05 * warp + 0.04 * weft + 0.045 * slub
    return c, 0.12 * warp + 0.12 * weft + 0.12 * slub + 1.5 * noise(183, 1.3, lo=2, hi=12), np.zeros((N, N))


def stone(size):
    grit = noise(51, 0.2, lo=30, hi=250)
    cloud = noise(52, 1.0, lo=3, hi=60)
    dark = smooth(1.5, 2.1, noise(53, 0.4, lo=30, hi=110))  # mica
    pale = smooth(1.4, 2.0, noise(54, 0.4, lo=25, hi=90))  # feldspar
    c = 1 + 0.06 * grit + 0.08 * cloud - 0.32 * dark + 0.24 * pale
    return c, 0.35 * grit + 1.5 * cloud - 0.7 * pits(55, 1.7), np.zeros((N, N))


def tile(size):
    nu, nv = 4, 4
    x, y, ids = cells(nu, nv, size, 0.5)
    w, t = size[0] / nu, size[1] / nv
    dx = np.minimum(x, w - x) * 1000 + 0.5 * noise(61, 1.0, lo=6, hi=60)
    lip = (t - y) * 1000 + 1.0 * noise(62, 1.0, lo=4, hi=60) + per_cell(63, ids, -2.5, 2.5)  # mm to its lower edge
    top = y * 1000
    joint = np.maximum(1 - smooth(2.0, 4.5, dx), 1 - smooth(3.0, 7.0, lip))
    grit, cloud = noise(64, 0.3, lo=40, hi=250), noise(65, 1.1, lo=4, hi=50)
    c = 1 + 0.045 * grit + 0.075 * cloud - 0.2 * pits(66, 1.9)
    c = c * (1 - 0.32 * (1 - smooth(0.0, 45.0, top)))  # the shadow and dirt under the tile above
    h = 13.0 * y / t + 2.5 * (1 - (2 * x / w - 1) ** 2) + 0.2 * grit + 0.5 * cloud + per_cell(67, ids, -1.0, 1.0)
    h = h - 6.0 * (1 - smooth(2.0, 9.0, dx)) - 6.0 * (1 - smooth(2.0, 12.0, lip))
    return c, h, joint


def plaster(size):
    """Lime plaster: a trowel's sweeps, sand, hairline cracks, chips."""
    grit, cloud = noise(71, 0.3, lo=40, hi=250), noise(72, 1.2, lo=3, hi=60)
    sweep = noise(73, 0.8, su=5.0, sv=1.0, lo=8, hi=90)
    crack = 1 - smooth(0.0, 0.035, np.abs(noise(75, 1.5, lo=2, hi=80)))
    crack = crack * smooth(0.6, 1.2, noise(76, 1.2, lo=1, hi=6))
    chip = pits(74, 2.0, 0.9, 12, 90)
    c = 1 + 0.035 * grit + 0.05 * cloud + 0.02 * sweep - 0.3 * crack - 0.12 * chip
    return c, 0.24 * grit + 0.8 * cloud + 0.22 * sweep - 1.2 * crack - 0.9 * chip, np.zeros((N, N))


# name: (generator, the metres a picture covers, u and v)
LAYERS = {"wood": (wood, (0.8, 1.6)), "plank": (plank, (1.0, 1.6)), "brick": (brick, (1.6, 1.2)), "stone": (stone, (0.8, 0.8)),
          "tile": (tile, (0.88, 0.96)), "plaster": (plaster, (1.0, 1.0)), "net": (net, (2.0, 1.5)), "clay": (clay, (0.8, 0.8)),
          "shingle": (shingle, (0.64, 0.8)), "straw": (straw, (0.8, 1.2)), "turf": (turf, (0.8, 0.8)), "cloth": (cloth, (0.4, 0.4))}


def write(name, out):
    make, size = LAYERS[name]
    c, h, joint = make(size)
    if joint.any():
        inner = joint < 0.05
        c = np.where(joint > 0.5, c / c[joint > 0.5].mean(), c / c[inner].mean())
    else:
        c = c / c.mean()
    grad = lambda a, axis: (np.roll(a, -1, axis) - np.roll(a, 1, axis)) / 2  # noqa: E731
    slope_u, slope_v = grad(h, 1) * N / (size[0] * 1000), grad(h, 0) * N / (size[1] * 1000)
    n = np.stack([-slope_u, -slope_v, np.ones_like(h)], -1)
    n /= np.linalg.norm(n, axis=-1, keepdims=True)
    colour = np.dstack([c * 0.5, joint, np.zeros_like(c)])
    to8 = lambda a: np.clip(np.round(a * 255), 0, 255).astype(np.uint8)[::-1]  # noqa: E731
    Image.fromarray(to8(colour), "RGB").save(os.path.join(out, name + ".png"), optimize=True)
    Image.fromarray(to8(n * 0.5 + 0.5), "RGB").save(os.path.join(out, name + "_n.png"), optimize=True)
    print("%s: slope rms %.2f, 99%% %.2f" % (name, np.hypot(slope_u, slope_v).std(), np.quantile(np.hypot(slope_u, slope_v), 0.99)))


def main(args):
    only = args[args.index("--only") + 1].split(",") if "--only" in args else list(LAYERS)
    dirs = [a for a in args if not a.startswith("--") and a != ",".join(only)]
    out = dirs[0] if dirs else OUT
    os.makedirs(out, exist_ok=True)
    for name in only:
        write(name, out)


if __name__ == "__main__":
    main(sys.argv[1:])
