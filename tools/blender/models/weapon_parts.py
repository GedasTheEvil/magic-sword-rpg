"""Parts shared by the weapons' builders (plan sword-types; items.py, swords.py): everything stands upright on the Z axis,
the grip at the bottom, a blade's flat side to the camera (-Y).

Each part is added to a Builder `b` in a material of `M` (items.materials). A blade is a list of rows (z, half width, half
thickness[, x shift]) and a section, so one function makes swords, daggers, spear heads and axe bits; its pattern uv is
u 0 to 1 from edge to edge and v in metres along it, so `stripes("u", 1, ...)` lights the edges and `ripple` waves a pattern.
"""

import math
import random

from mathutils import Vector as V

from common import cone, ellipsoid, orient, transform, tube
from decor import box, place, prism

FRONT = V((0, 1, 0))  # the ref of a tube in the x-z plane: rx lies in the plane, ry towards the camera


def diamond(th, a=0.0):
    """Lozenge cross-section (blades): radius multiplier for a unit ellipse."""
    return 1.0 / (abs(math.cos(th)) + abs(math.sin(th)))


def spindle(keys, n=12, ref=FRONT, shape=None, sub=2, bulge=(0.0, 0.0)):
    """Tube along Z through (z, rx[, ry]) keys."""
    return tube([(V((0, 0, k[0])), k[1], k[2] if len(k) > 2 else k[1]) for k in keys], sub=sub, n=n, ref=ref, shape=shape, bulge=bulge)


def band(b, mat, z, r, h, n=14):
    """Short ring around the Z axis (bindings, ferrules)."""
    b.add(spindle([(z - h / 2, r), (z + h / 2, r)], n=n, sub=1), mat, "root")


def wrap(b, mat, z0, z1, r, turns, n=6, steps=10):
    """Cord or leather strip wound round the Z axis from z0 to z1."""
    total = int(turns * steps)
    pts = [V((r * math.cos(2 * math.pi * k / steps), r * math.sin(2 * math.pi * k / steps), z0 + (z1 - z0) * k / total)) for k in range(total + 1)]
    b.add(tube([(p, 0.0035, 0.0035) for p in pts], sub=1, n=n, ref=V((0, 0, 1))), mat, "root")


# ---------------------------------------------------------------- blades

# A blade's section: how thick it is (1 at most) at s, 0 in the middle, -1 at the left edge and 1 at the right one. An axe's
# bit (plan axe-types) is a wedge: sharp at its left edge, thickest at the right, where it meets the haft.
SECTIONS = {
    "diamond": lambda s: 1 - abs(s),
    "flat": lambda s: min(1.0, (1 - abs(s)) / 0.35),
    "blunt": lambda s: 1.0 if abs(s) < 0.9 else 0.6,
    "wedge": lambda s: min(1.0, (1 + s) / 1.6) ** 0.7,
}
STATIONS = {"diamond": (0, 0.5, 1), "flat": (0, 0.65, 1), "blunt": (0, 0.5, 0.88, 1), "wedge": (0, 0.6, 0.9, 1)}


def smooth(rows, sub=4):
    """The rows with Catmull-Rom ones between them (a curved outline; without it the rows are joined by straight lines)."""
    rows = [tuple(r) + (0.0,) * (4 - len(r)) for r in rows]
    out = []
    for i in range(len(rows) - 1):
        p = [rows[max(i - 1, 0)], rows[i], rows[i + 1], rows[min(i + 2, len(rows) - 1)]]
        for k in range(sub):
            t = k / sub
            out.append(tuple(0.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3)
                             for a, b, c, d in zip(*p)))
    return out + [rows[-1]]


def outline(rows, z):
    """(half width, half thickness, x shift) of the blade at z."""
    for low, high in zip(rows, rows[1:]):
        if low[0] <= z <= high[0]:
            t = (z - low[0]) / max(high[0] - low[0], 1e-6)
            low, high = (tuple(r) + (0.0,) * (4 - len(r)) for r in (low, high))
            return tuple(a + (c - a) * t for a, c in zip(low[1:], high[1:]))
    raise ValueError(f"no blade at {z}")


def blade(rows, section="diamond", notches=(), slant=0.0, fine=1):
    """A two-edged blade (an axe's bit: section "wedge"). notches: (z, side -1 or 1, depth, half height) bitten out of an edge; slant: the top row's left end
    so much higher than its right one (a broken point); fine: so many pieces between two stations (a `ripple` wants 4)."""
    if notches:  # rows where the notches begin, are deepest and end
        zs = {r[0] for r in rows} | {z + k * h for z, _, _, h in notches for k in (-1, 0, 1)}
        rows = [(z, *outline(rows, z)) for z in sorted(z for z in zs if rows[0][0] <= z <= rows[-1][0])]
    thick = SECTIONS[section]
    half = STATIONS[section]
    half = [a + (c - a) * k / fine for a, c in zip(half, half[1:]) for k in range(fine)] + [1]
    stations = [-s for s in reversed(half)] + list(half[1:])
    verts, m = [], len(stations)
    for i, row in enumerate(rows):
        z, w, t, shift = tuple(row) + (0.0,) * (4 - len(row))
        left, right = -w, w
        for nz, side, depth, h in notches:
            cut = depth * max(0.0, 1 - abs(z - nz) / h)
            if side < 0:
                left += cut
            else:
                right -= cut
        for face in (-1, 1):
            for s in stations:
                x = -left * s if s < 0 else right * s
                lift = -slant * s / 2 if i == len(rows) - 1 else 0.0
                verts.append(V((shift + x, face * max(t * thick(s), 0.0004), z + lift)))
    faces, fuv = [], []

    def add(ids, out):
        ids = orient(verts, ids, V(out))
        faces.append(ids)
        fuv.append([((stations[i % m] + 1) / 2, verts[i].z) for i in ids])

    for i in range(len(rows) - 1):
        a, c = 2 * m * i, 2 * m * (i + 1)
        for k in range(m - 1):
            add([a + k, a + k + 1, c + k + 1, c + k], (0, -1, 0))
            add([a + m + k, a + m + k + 1, c + m + k + 1, c + m + k], (0, 1, 0))
        add([a, a + m, c + m, c], (-1, 0, 0))
        add([a + m - 1, a + 2 * m - 1, c + 2 * m - 1, c + m - 1], (1, 0, 0))
    for at, out in ((0, (0, 0, -1)), (2 * m * (len(rows) - 1), (0, 0, 1))):
        for k in range(m - 1):
            add([at + k, at + k + 1, at + m + k + 1, at + m + k], out)
    return verts, faces, fuv


def ripple(geo, amount, waves):
    """The pattern's v waved across u: stripes along v become a damask's waves. Wants a `fine` blade."""
    verts, faces, fuv = geo
    return verts, faces, [[(u, v + amount * math.sin(2 * math.pi * waves * u + 40 * v)) for u, v in f] for f in fuv]


def pits(b, mats, rows, z0, z1, count, seed, size=0.006):
    """Rust: flat blots on both faces of a blade, in the materials by turns."""
    rnd = random.Random(seed)
    for k in range(count):
        z = z0 + (z1 - z0) * (k + rnd.random()) / count
        w, t, shift = outline(rows, z)
        s = rnd.uniform(-0.7, 0.7)
        r = size * rnd.uniform(0.5, 1.4)
        y = t * min(1.0, (1 - abs(s)) / 0.35)  # a "flat" blade's surface there
        b.add(ellipsoid((shift + s * w, 0, z), (r, r * rnd.uniform(0.8, 2.2), y + 0.0008), n=7, rings=4, axis=FRONT, ref=V((0, 0, 1))),
              mats[k % len(mats)], "root")


# ---------------------------------------------------------------- hilts


def crossbar(b, mat, z, half, high, deep, ends=1.0, droop=0.0, n=8, sub=3, x0=None):
    """A guard: a bar along x, `half` to each side, `high` and `deep` its half sizes, its ends `ends` times as high and
    bent up by `droop` (below 0: down). x0: the left end when it is not -half (a broken arm)."""
    x0 = -half if x0 is None else x0
    keys = []
    for k in range(7):
        x = x0 + (half - x0) * k / 6
        t = abs(x) / half
        keys.append((V((x, 0, z + droop * t * t)), high * (1 + (ends - 1) * t * t), deep * (1 + 0.4 * (ends - 1) * t * t)))
    b.add(tube(keys, sub=sub, n=n, ref=FRONT, bulge=(0.002, 0.002)), mat, "root")


def disc(b, mat, z, r, deep, n=20):
    """A round pommel, its flat side to the camera: straight walls, a slightly domed face."""
    b.add(tube([(V((0, -deep, z)), r * 0.86, r * 0.86), (V((0, -deep * 0.6, z)), r, r), (V((0, deep * 0.6, z)), r, r), (V((0, deep, z)), r * 0.86, r * 0.86)],
               sub=1, n=n, ref=V((0, 0, 1))), mat, "root")


def ball(b, mat, z, r, tall=None):
    b.add(ellipsoid((0, 0, z), (r, r, tall or r), n=14, rings=7), mat, "root")


def lobes(b, mat, z, sizes, deep):
    """A lobed pommel: balls side by side, (x, radius) each, on a bar."""
    for x, r in sizes:
        b.add(ellipsoid((x, 0, z), (r, deep, r * 1.15), n=10, rings=6), mat, "root")


def hoop(b, mat, centre, r, wire, n=8, steps=14):
    """A ring standing in the x-z plane."""
    c = V(centre)
    keys = [(c + V((r * math.cos(2 * math.pi * k / steps), 0, r * math.sin(2 * math.pi * k / steps))), wire, wire) for k in range(steps)]
    b.add(tube(keys, sub=1, n=n, ref=FRONT, closed=True), mat, "root")


def cross(b, mat, z, size, arm, y):
    """A cross on both faces of a pommel or blade, `y` from the middle."""
    for s in (-1, 1):
        for sx, sz in ((size, arm), (arm, size)):
            b.add(place(box(2 * sx, 0.002, 2 * sz), loc=(0, s * y, z)), mat, "root")


def lozenges(b, mat, zs, wide, tall, y):
    """Inlaid lozenges down the middle of both faces of a blade."""
    lying = prism([(-wide, 0), (0, -tall), (wide, 0), (0, tall)], 0.0016)  # in the x-y plane
    for z in zs:
        for s in (-1, 1):
            b.add(transform(lying, lambda v: V((v.x, s * y + v.z - 0.0008, z + v.y))), mat, "root")


def fur(b, mat, z0, z1, r, count, seed, length=0.03):
    """A pelt's hairs in tufts round the grip, lying downwards."""
    rnd = random.Random(seed)
    for k in range(count):
        a = 2.399963 * k  # the golden angle: even, never in rows
        z = z0 + (z1 - z0) * (k + 0.5) / count
        d = V((math.cos(a), math.sin(a), -rnd.uniform(0.9, 1.7)))
        b.add(cone(V((r * 0.8 * math.cos(a), r * 0.8 * math.sin(a), z)), d, length * rnd.uniform(0.7, 1.2), 0.007, n=4), mat, "root")
