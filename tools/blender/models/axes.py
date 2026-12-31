"""The axes (plan axe-types): nine one-handed ones (the bearded `axe` among them) and eight two-handed ones, halberds and
poleaxes among them. items.py builds, bakes and exports them (`--only halberd`), tools/weapon_render.py makes the whole
range and its pictures.

Built at the size the paper doll shows (metres; WEAPONS in paper_doll.py), the haft up the Z axis with its foot at 0, the
bit to the left (-x), its flat side to the camera. A bit is a wedge (weapon_parts.blade, section "wedge") from rows
(z, edge's x, back's x, half thickness at the back): sharp at the edge, thickest where it meets the haft. Each has an
outline of its own: a beard, a crescent, a fan, a horn swept up, a hammer, a hook or a spike behind, two blades.
"""

import importlib
import math
import random

from mathutils import Vector as V

import weapon_parts
from common import cone, ellipsoid, metal, transform, tube
from decor import box, place, stripes

importlib.reload(weapon_parts)
from weapon_parts import FRONT, SECTIONS, band, blade, outline, smooth, spindle, wrap  # noqa: E402

# A bit is a broad face square to the camera, which mirrors the doll's key light: a metal tints that light by its
# colour, so the bits are darker metals than a sword's blade (a plain colour would mirror it white).
COL = {
    "axe_iron": metal((0.28, 0.28, 0.30)),
    "bit_iron": metal((0.07, 0.07, 0.075)),
    "bit_iron_edge": metal((0.30, 0.31, 0.33)),
    "bit_steel_dark": metal((0.05, 0.05, 0.055)),
    "bit_bright": metal((0.15, 0.155, 0.165)),
    "bit_bright_edge": metal((0.50, 0.51, 0.54)),
    "bit_gold": metal((0.36, 0.23, 0.05)),
    "bit_rust": metal((0.035, 0.014, 0.007)),
    "bit_rust_edge": metal((0.10, 0.06, 0.04)),
    "dull_iron": metal((0.04, 0.04, 0.042)),
    "dull_iron_edge": metal((0.12, 0.12, 0.125)),
    "red_haft": (0.30, 0.055, 0.035),
    "red_haft_dark": (0.17, 0.030, 0.020),
    "bog_oak": (0.10, 0.07, 0.05),
    "bog_oak_dark": (0.045, 0.032, 0.024),
    "velvet": (0.36, 0.025, 0.045),
    "velvet_dark": (0.18, 0.010, 0.020),
    "white_paint": (0.80, 0.78, 0.72),
    "black_paint": (0.04, 0.04, 0.045),
}


def edged(edge, middle, share=6):
    """A bit's colours: the ground edge lighter, at u 0 (the wedge's sharp side)."""
    return stripes("u", 1.0, [(1, edge), (share, middle)])


SPECS = {
    "iron_bit": edged("bit_iron_edge", "bit_iron"),
    "worn_bit": edged("bit_bright_edge", "bit_steel_dark", 5),
    "dull_bit": edged("dull_iron_edge", "dull_iron", 7),
    "rust_bit": edged("bit_rust_edge", "bit_rust", 8),
    "bright_bit": edged("bit_bright_edge", "bit_bright"),
    "gold_bit": edged("bit_bright_edge", "bit_gold", 5),
    "axe_iron": ("solid", "axe_iron"),
    "dull_iron": ("solid", "dull_iron"),
    "red_haft": stripes("u", 1 / 7, [(3, "red_haft"), (1, "red_haft_dark")], "LINEAR"),
    "bog_oak": stripes("u", 1 / 6, [(3, "bog_oak"), (1, "bog_oak_dark")], "LINEAR"),
    "velvet": stripes("v", 0.012, [(3, "velvet"), (1, "velvet_dark")]),
    "order_shaft": stripes("v", 0.12, [(1, "white_paint"), (1, "black_paint")]),
}

WEDGE = SECTIONS["wedge"]


# ---------------------------------------------------------------- parts


def haft(b, mat, z0, z1, r0, r1=None, bend=()):
    """A haft up the Z axis, a little flat towards the camera; bend: (z, x) points it passes through instead of x 0."""
    r1 = r1 or r0
    keys = sorted([(z0, 0.0), (z1, 0.0)] + list(bend))
    b.add(tube([(V((x, 0, z)), r0 + (r1 - r0) * (z - z0) / (z1 - z0), (r0 + (r1 - r0) * (z - z0) / (z1 - z0)) * 0.85) for z, x in keys],
               sub=4, n=12, ref=FRONT), mat, "root")


def bit(b, mat, rows, notches=(), smoothed=True):
    """The bit from rows (z, edge's x, back's x, half thickness at the back); returns the blade's rows (z, half width,
    half thickness, x shift) for what goes on its faces."""
    rows = [(z, (back - edge) / 2, t, (edge + back) / 2) for z, edge, back, t in rows]
    rows = smooth(rows) if smoothed else rows
    b.add(blade(rows, "wedge", notches, fine=2), mat, "root")
    return rows


def face(rows, x, z):
    """The bit's half thickness at (x, z)."""
    w, t, shift = outline(rows, z)
    return t * WEDGE(max(-1.0, min(1.0, (x - shift) / w)))


def blots(b, mats, rows, z0, z1, count, seed, size=0.008, across=(-0.6, 0.8)):
    """Flat spots on both faces of a bit (rust, silver), in the materials by turns."""
    rnd = random.Random(seed)
    for k in range(count):
        z = z0 + (z1 - z0) * (k + rnd.random()) / count
        w, t, shift = outline(rows, z)
        x = shift + rnd.uniform(*across) * w
        r = size * rnd.uniform(0.6, 1.3)
        b.add(ellipsoid((x, 0, z), (r, r * rnd.uniform(0.7, 1.8), face(rows, x, z) + 0.0008), n=7, rings=4, axis=FRONT, ref=V((0, 0, 1))),
              mats[k % len(mats)], "root")


def mark(b, mat, rows, x, z, w, h):
    """A flat patch on both faces of a bit (a cross's arm, a cut-through hole), riding the wedge's slope."""
    y = max(face(rows, x + dx, z) for dx in (-w, 0, w)) + 0.0007
    for s in (-1, 1):
        b.add(place(box(2 * w, 0.0012, 2 * h), loc=(x, s * y, z)), mat, "root")


def socket(b, mat, z0, z1, r, poll=0.0):
    """The eye round the haft: an eight-sided sleeve, and a poll behind it (to the right) so far out."""
    b.add(spindle([(z0, r, r * 0.9), (z1, r, r * 0.9)], n=8, sub=1), mat, "root")
    if poll:
        b.add(place(box(poll, r * 1.6, (z1 - z0) * 0.8), loc=(r * 0.6 + poll / 2, 0, (z0 + z1) / 2)), mat, "root")


def langets(b, mat, z0, z1, r, w=0.009, rivets=None):
    """Iron straps down the haft on its two faces, riveted through."""
    for s in (-1, 1):
        b.add(place(box(w, 0.0028, z1 - z0), loc=(0, s * (r * 0.85 + 0.0012), (z0 + z1) / 2)), mat, "root")
        for z in rivets or (z0 + 0.25 * (z1 - z0), z0 + 0.75 * (z1 - z0)):
            b.add(ellipsoid((0, s * (r * 0.85 + 0.003), z), (0.0028, 0.0028, 0.0018), n=6, rings=3, axis=V((0, s, 0)), ref=V((0, 0, 1))), mat, "root")


def spike(b, mat, z0, z1, w, t, at=0.3):
    """A spike up from the top of the haft: a leaf of a diamond section, widest `at` of its length."""
    b.add(blade([(z0, w * 0.55, t), (z0 + at * (z1 - z0), w, t), (z1, 0.0008, 0.0008)], "diamond"), mat, "root")


def horn(b, mat, pts, r, flat=0.45):
    """A tapering hook or spike through the points (x, z), its broad side to the camera."""
    n = len(pts) - 1
    b.add(tube([(V((x, 0, z)), max(r * (1 - k / n), 0.0012), max(r * flat * (1 - k / n), 0.0012)) for k, (x, z) in enumerate(pts)],
               sub=3, n=8, ref=FRONT), mat, "root")


def hammer(b, mat, z, x0, x1, half, teeth=0):
    """A square hammer behind the haft from x0 to x1, its face at x1; teeth: so many pyramids a side on the face."""
    b.add(place(box(x1 - x0, half * 1.6, half * 1.5), loc=((x0 + x1) / 2, 0, z)), mat, "root")
    b.add(place(box(0.012, half * 2, half * 2), loc=(x1 - 0.006, 0, z)), mat, "root")
    step = 2 * half / max(teeth, 1)
    for i in range(teeth):
        for j in range(teeth):
            b.add(cone(V((x1, -half + step * (i + 0.5), z - half + step * (j + 0.5))), V((1, 0, 0)), step * 0.7, step * 0.45, n=4), mat, "root")


def garnet(b, M, x, z, r, y):
    """A garnet with a glint on both faces, y out from the middle."""
    for s in (-1, 1):
        b.add(ellipsoid((x, s * y, z), (r, r, r * 0.55), n=10, rings=4, axis=V((0, s, 0)), ref=V((0, 0, 1))), M["gem"], "root")
        b.add(ellipsoid((x - r * 0.3, s * (y + r * 0.45), z + r * 0.3), (r * 0.25, r * 0.3, r * 0.1), n=6, rings=3, axis=V((0, s, 0)), ref=V((0, 0, 1))),
              M["glint"], "root")


def grip(b, mat, z0, z1, r, turns):
    wrap(b, mat, z0, z1, r, turns)


def crescent(z0, z1, edge, horn_x, back_far, neck, t, zc=None, steps=10, curve=1.3):
    """Rows of a crescent or a fan: the edge out to `edge` at zc (default the middle), `horn_x` at the two ends, the back
    straight from the haft (x `neck`) near zc, out to `back_far` at the ends: curve 1 straight (a fan), below 1 hollow (a
    crescent on a narrow neck)."""
    zc = (z0 + z1) / 2 if zc is None else zc
    rows = []
    for k in range(steps + 1):
        z = z0 + (z1 - z0) * k / steps
        d = (z - zc) / ((zc - z0) if z < zc else (z1 - zc))  # -1 to 1
        e = edge + (horn_x - edge) * d * d
        back = neck + (back_far - neck) * max(0.0, (abs(d) - 0.2) / 0.8) ** curve
        rows.append((z, e, max(back, e + 0.004), t * (1 - 0.75 * abs(d))))
    return rows


# ---------------------------------------------------------------- one-handed


def build_rusty_axe(b, M):
    """For firewood: a thick wedge brown with rust, its edge bitten by knots, on a split haft tied up with cord."""
    haft(b, M["split_wood"], 0.0, 0.50, 0.0165, 0.0145)
    b.add(spindle([(0.06, 0.0003, 0.0145), (0.30, 0.0003, 0.0135)], n=4), M["split_wood_dark"], "root")  # the split
    for z0, z1 in ((0.13, 0.155), (0.27, 0.30)):
        wrap(b, M["cord"], z0, z1, 0.0175, 3)
    rows = bit(b, M["rust_bit"], [(0.35, -0.135, -0.08, 0.004), (0.375, -0.148, -0.016, 0.010), (0.43, -0.150, -0.015, 0.016),
                                  (0.47, -0.145, -0.015, 0.015), (0.492, -0.128, -0.017, 0.011)],
               notches=((0.405, -1, 0.008, 0.009), (0.452, -1, 0.006, 0.008)))
    blots(b, (M["rust_dark"], M["rust_red"]), rows, 0.37, 0.488, 12, seed=3, size=0.007)
    socket(b, M["rust"], 0.37, 0.50, 0.021, poll=0.012)
    b.add(ellipsoid((0.004, 0, 0.502), (0.012, 0.010, 0.004), n=8, rings=3), M["split_wood_dark"], "root")  # the wedge in the eye


def build_carpenters_axe(b, M):
    """A carpenter's: a broad straight edge reaching down, the iron worn bright at it, on a short haft bent like a bow."""
    haft(b, M["ash"], 0.0, 0.47, 0.016, 0.0145, bend=((0.08, 0.022), (0.2, 0.014), (0.33, 0.004)))
    b.add(ellipsoid((0.026, 0, 0.012), (0.02, 0.016, 0.016), n=10, rings=5), M["ash"], "root")  # the knob
    bit(b, M["worn_bit"], [(0.29, -0.150, -0.140, 0.003), (0.31, -0.152, -0.11, 0.004), (0.34, -0.152, -0.06, 0.007),
                           (0.375, -0.152, -0.016, 0.011), (0.44, -0.150, -0.016, 0.011), (0.458, -0.143, -0.03, 0.009),
                           (0.466, -0.130, -0.05, 0.006)], smoothed=False)
    socket(b, M["dark_iron"], 0.37, 0.47, 0.020, poll=0.03)


def build_axe(b, M):
    """The bearded axe: a beard drawn down along the edge, an iron socket, plain ash."""
    haft(b, M["ash"], 0.0, 0.50, 0.0155, 0.014)
    grip(b, M["leather"], 0.02, 0.14, 0.017, 7)
    bit(b, M["iron_bit"], [(0.28, -0.168, -0.155, 0.003), (0.31, -0.175, -0.12, 0.004), (0.35, -0.172, -0.07, 0.006),
                           (0.39, -0.166, -0.016, 0.010), (0.45, -0.162, -0.016, 0.011), (0.475, -0.150, -0.022, 0.009),
                           (0.488, -0.138, -0.03, 0.006)])
    socket(b, M["axe_iron"], 0.39, 0.495, 0.019, poll=0.012)


def build_iron_axe(b, M):
    """The war axe: a narrow neck and a wide crescent of an edge, iron langets down the haft."""
    haft(b, M["ash"], 0.0, 0.54, 0.015, 0.0135)
    grip(b, M["leather"], 0.02, 0.15, 0.0165, 8)
    bit(b, M["iron_bit"], crescent(0.31, 0.54, -0.19, -0.165, -0.16, -0.016, 0.011, zc=0.44, curve=0.55))
    socket(b, M["axe_iron"], 0.405, 0.475, 0.0185, poll=0.014)
    langets(b, M["axe_iron"], 0.25, 0.405, 0.0135)


def build_steel_axe(b, M):
    """Bright and slim: a long thin neck flaring to a short edge, a steel socket, the grip bound with leather."""
    haft(b, M["ash"], 0.0, 0.55, 0.0145, 0.013)
    grip(b, M["leather"], 0.02, 0.24, 0.016, 13)
    band(b, M["steel"], 0.245, 0.016, 0.008)
    bit(b, M["bright_bit"], [(0.395, -0.165, -0.155, 0.002), (0.415, -0.172, -0.10, 0.004), (0.44, -0.170, -0.04, 0.006),
                             (0.455, -0.165, -0.015, 0.008), (0.49, -0.165, -0.015, 0.008), (0.505, -0.170, -0.05, 0.005),
                             (0.522, -0.165, -0.12, 0.003)])
    socket(b, M["steel"], 0.445, 0.505, 0.017, poll=0.01)
    langets(b, M["steel"], 0.36, 0.445, 0.013, w=0.007)


def build_semigallian_axe(b, M):
    """A blade flaring out like a fan with a cross cut through it, bronze rings round the haft."""
    haft(b, M["ash"], 0.0, 0.55, 0.015, 0.0135)
    for z in (0.03, 0.12, 0.21, 0.30):
        band(b, M["bronze_plain"], z, 0.017, 0.009)
    rows = bit(b, M["iron_bit"], crescent(0.31, 0.55, -0.205, -0.185, -0.18, -0.015, 0.011, curve=1.0), smoothed=False)
    for w, h in ((0.006, 0.022), (0.018, 0.006)):
        mark(b, M["niello_plain"], rows, -0.105, 0.43, w, h)
    socket(b, M["axe_iron"], 0.41, 0.47, 0.018, poll=0.01)
    band(b, M["bronze_plain"], 0.402, 0.019, 0.008)


def build_riders_axe(b, M):
    """Made for the saddle: a small blade, a hammer behind it, the haft steel all through with a leather grip."""
    haft(b, M["steel"], 0.0, 0.55, 0.0115, 0.0105)
    grip(b, M["red_leather"], 0.03, 0.18, 0.0125, 9)
    b.add(ellipsoid((0, 0, 0.012), (0.016, 0.016, 0.014), n=10, rings=5), M["steel"], "root")
    bit(b, M["bright_bit"], [(0.45, -0.118, -0.108, 0.003), (0.465, -0.124, -0.06, 0.005), (0.48, -0.124, -0.013, 0.008),
                             (0.52, -0.122, -0.013, 0.008), (0.535, -0.118, -0.05, 0.005), (0.545, -0.108, -0.095, 0.002)])
    socket(b, M["steel_dark"], 0.475, 0.53, 0.016)
    hammer(b, M["steel"], 0.502, 0.01, 0.062, 0.014)
    b.add(ellipsoid((0, 0, 0.535), (0.011, 0.011, 0.012), n=10, rings=5), M["steel"], "root")


def build_boyars_axe(b, M):
    """A boyar's: the edge's upper horn swept up above the haft, silver beasts chased over blade and socket, a dark red haft."""
    haft(b, M["red_haft"], 0.0, 0.52, 0.015, 0.0135)
    b.add(ellipsoid((0, 0, 0.008), (0.018, 0.018, 0.014), n=10, rings=5), M["silver"], "root")
    rows = bit(b, M["bright_bit"], [(0.355, -0.140, -0.125, 0.003), (0.385, -0.160, -0.07, 0.006), (0.415, -0.170, -0.016, 0.010),
                                    (0.465, -0.176, -0.016, 0.010), (0.50, -0.182, -0.04, 0.007), (0.54, -0.188, -0.10, 0.004),
                                    (0.575, -0.192, -0.17, 0.002)])
    blots(b, (M["silver"], M["niello_plain"]), rows, 0.40, 0.53, 22, seed=11, size=0.006, across=(-0.3, 0.7))
    b.add(spindle([(0.41, 0.0185, 0.0165), (0.52, 0.0185, 0.0165)], n=8, sub=1), M["silver_inlay"], "root")
    band(b, M["silver"], 0.405, 0.0195, 0.007)


def build_voivodes_axe(b, M):
    """The voivode's: a long slim beard, gilded, garnets round the socket, a dark haft banded with silver."""
    haft(b, M["ebony"], 0.0, 0.56, 0.0148, 0.0135)
    for z in (0.02, 0.10, 0.18, 0.26, 0.34):
        band(b, M["silver"], z, 0.0165, 0.010)
    bit(b, M["gold_bit"], [(0.22, -0.150, -0.140, 0.002), (0.26, -0.160, -0.135, 0.003), (0.31, -0.166, -0.12, 0.004),
                           (0.36, -0.168, -0.09, 0.005), (0.41, -0.168, -0.04, 0.008), (0.445, -0.166, -0.016, 0.010),
                           (0.50, -0.160, -0.016, 0.010), (0.52, -0.150, -0.03, 0.008), (0.532, -0.138, -0.06, 0.004)])
    socket(b, M["gold"], 0.44, 0.545, 0.0185, poll=0.012)
    for z in (0.465, 0.52):
        garnet(b, M, 0.0, z, 0.0075, 0.0158)


# ---------------------------------------------------------------- two-handed


def build_felling_axe(b, M):
    """A woodcutter's long axe: a heavy dull wedge of a head on a long haft swelling at its foot."""
    haft(b, M["wood"], 0.02, 1.15, 0.019, 0.016)
    b.add(ellipsoid((0.004, 0, 0.03), (0.022, 0.019, 0.03), n=10, rings=5), M["wood"], "root")
    bit(b, M["dull_bit"], [(0.985, -0.150, -0.02, 0.011), (1.01, -0.162, -0.02, 0.020), (1.06, -0.168, -0.02, 0.025),
                           (1.105, -0.162, -0.02, 0.023), (1.135, -0.150, -0.022, 0.016)])
    socket(b, M["dull_iron"], 0.99, 1.14, 0.024, poll=0.03)


def build_long_axe(b, M):
    """A broad thin crescent on a haft as tall as a man."""
    haft(b, M["ash"], 0.0, 1.66, 0.017, 0.0155)
    grip(b, M["leather"], 0.55, 0.75, 0.0185, 10)
    bit(b, M["iron_bit"], crescent(1.45, 1.77, -0.27, -0.215, -0.20, -0.017, 0.010, zc=1.60))
    socket(b, M["axe_iron"], 1.565, 1.665, 0.0205, poll=0.012)
    langets(b, M["axe_iron"], 1.42, 1.565, 0.0155)


def build_bardiche(b, M):
    """A tall curved blade fixed to the shaft at two places, its lower end lashed to the wood, its point over the top."""
    haft(b, M["ash"], 0.0, 1.55, 0.0175, 0.016)
    b.add(spindle([(0.0, 0.01), (0.03, 0.017), (0.06, 0.0175)], n=10), M["axe_iron"], "root")  # the butt
    bit(b, M["iron_bit"], [(1.12, -0.022, -0.018, 0.003), (1.17, -0.10, -0.022, 0.006), (1.27, -0.15, -0.024, 0.008),
                           (1.40, -0.175, -0.024, 0.009), (1.53, -0.178, -0.024, 0.009), (1.63, -0.160, -0.03, 0.007),
                           (1.71, -0.115, -0.04, 0.005), (1.76, -0.06, -0.045, 0.002)])
    for z in (1.40, 1.50):
        socket(b, M["axe_iron"], z - 0.025, z + 0.025, 0.021)
    wrap(b, M["leather"], 1.11, 1.17, 0.025, 4)


def build_halberd(b, M):
    """An axe blade, a hook behind it and a spike on top, all of plain iron, langets down the shaft."""
    haft(b, M["ash"], 0.0, 1.62, 0.0165, 0.015)
    grip(b, M["leather"], 0.6, 0.78, 0.018, 9)
    bit(b, M["iron_bit"], [(1.40, -0.130, -0.10, 0.003), (1.425, -0.140, -0.05, 0.006), (1.45, -0.140, -0.016, 0.009),
                           (1.53, -0.133, -0.016, 0.009), (1.575, -0.138, -0.03, 0.006), (1.60, -0.152, -0.08, 0.003)],
        smoothed=False)
    horn(b, M["axe_iron"], [(0.01, 1.52), (0.05, 1.515), (0.09, 1.50), (0.115, 1.47)], 0.022)
    socket(b, M["axe_iron"], 1.43, 1.62, 0.019)
    spike(b, M["axe_iron"], 1.60, 1.81, 0.017, 0.007)
    langets(b, M["axe_iron"], 1.25, 1.43, 0.015)


def build_poleaxe(b, M):
    """A small blade, a toothed hammer behind it, a spike on top, long steel langets and a disc to guard the hands."""
    haft(b, M["ash"], 0.0, 1.50, 0.0165, 0.015)
    grip(b, M["leather"], 0.55, 0.72, 0.018, 8)
    b.add(ellipsoid((0, 0, 0.98), (0.045, 0.045, 0.005), n=16, rings=4, axis=V((0, -0.6, 0.8)), ref=V((1, 0, 0))), M["steel"], "root")
    bit(b, M["bright_bit"], [(1.36, -0.110, -0.10, 0.003), (1.38, -0.118, -0.05, 0.006), (1.40, -0.118, -0.014, 0.009),
                             (1.46, -0.116, -0.014, 0.009), (1.48, -0.110, -0.05, 0.006), (1.495, -0.100, -0.09, 0.003)])
    hammer(b, M["steel"], 1.43, 0.012, 0.085, 0.020, teeth=3)
    socket(b, M["steel_dark"], 1.38, 1.50, 0.018)
    spike(b, M["steel"], 1.49, 1.68, 0.014, 0.0065, at=0.15)
    langets(b, M["steel"], 1.08, 1.38, 0.015, rivets=(1.12, 1.2, 1.28, 1.34))


def build_order_halberd(b, M):
    """The Order's: a bright crescent of a blade with a black cross cut through it, a straight beak behind, a long leaf
    on top, the shaft painted white and black."""
    haft(b, M["order_shaft"], 0.0, 1.60, 0.0165, 0.015)
    rows = bit(b, M["bright_bit"], [(1.36, -0.105, -0.095, 0.003), (1.38, -0.140, -0.07, 0.005), (1.42, -0.158, -0.016, 0.009),
                                    (1.50, -0.162, -0.016, 0.009), (1.56, -0.158, -0.04, 0.006), (1.60, -0.140, -0.09, 0.003),
                                    (1.625, -0.105, -0.10, 0.002)])
    for w, h in ((0.006, 0.030), (0.020, 0.006)):
        mark(b, M["niello_plain"], rows, -0.085, 1.48, w, h)
    horn(b, M["steel"], [(0.01, 1.50), (0.06, 1.505), (0.105, 1.515), (0.15, 1.53)], 0.016, flat=0.5)
    socket(b, M["steel_dark"], 1.40, 1.60, 0.019)
    spike(b, M["steel"], 1.59, 1.82, 0.022, 0.006, at=0.35)
    langets(b, M["steel_dark"], 1.24, 1.40, 0.015)


def build_princes_poleaxe(b, M):
    """A prince's: a gilded head (a crescent of a blade, a crowned hammer, a spike), velvet round the shaft, a tassel."""
    haft(b, M["ebony"], 0.0, 1.50, 0.0165, 0.015)
    b.add(spindle([(0.0, 0.008), (0.03, 0.017), (0.06, 0.0175)], n=10), M["gold"], "root")
    b.add(spindle([(0.55, 0.019), (1.25, 0.018)], n=12, sub=1), M["velvet"], "root")
    for z in (0.55, 0.9, 1.25):
        band(b, M["gold_band"], z, 0.0205, 0.016)
    bit(b, M["gold_bit"], crescent(1.34, 1.53, -0.150, -0.105, -0.10, -0.015, 0.009, zc=1.44))
    hammer(b, M["gold"], 1.44, 0.012, 0.075, 0.017)
    for dz in (-0.011, 0.011):  # the crowned face
        for dy in (-0.011, 0.011):
            b.add(cone(V((0.075, dy, 1.44 + dz)), V((1, 0, 0)), 0.014, 0.006, n=4), M["gold"], "root")
    socket(b, M["gold"], 1.37, 1.51, 0.0185)
    garnet(b, M, 0.0, 1.44, 0.007, 0.0158)
    spike(b, M["bright"], 1.50, 1.68, 0.016, 0.006)
    b.add(ellipsoid((0, 0, 1.35), (0.02, 0.02, 0.012), n=10, rings=5), M["gold"], "root")  # the tassel's knot
    for k in range(9):
        a = 2 * math.pi * k / 9
        top = V((0.016 * math.cos(a), 0.016 * math.sin(a), 1.34))
        bottom = top + V((0.012 * math.cos(a), 0.012 * math.sin(a), -0.10))
        b.add(tube([(top, 0.003, 0.003), (bottom, 0.0025, 0.0025)], sub=1, n=5), M["red"] if k % 3 else M["gold"], "root")


def build_oak_feller(b, M):
    """Two huge blades back to back on a haft of bog oak bound in iron."""
    haft(b, M["bog_oak"], 0.0, 1.34, 0.021, 0.019)
    for z in (0.02, 0.35, 0.70, 0.98):
        band(b, M["black_iron"], z, 0.0235, 0.018)
    left = crescent(1.04, 1.34, -0.175, -0.135, -0.12, -0.02, 0.014, zc=1.19)
    bit(b, M["iron_bit"], left)
    rows = bit(b, M["iron_bit"], left)
    b.add(transform(blade(rows, "wedge", fine=2), lambda v: V((-v.x, -v.y, v.z))), M["iron_bit"], "root")  # the other, turned round
    socket(b, M["black_iron"], 1.13, 1.30, 0.025)


BUILDERS = {
    "rusty_axe": build_rusty_axe,
    "carpenters_axe": build_carpenters_axe,
    "axe": build_axe,
    "iron_axe": build_iron_axe,
    "steel_axe": build_steel_axe,
    "semigallian_axe": build_semigallian_axe,
    "riders_axe": build_riders_axe,
    "boyars_axe": build_boyars_axe,
    "voivodes_axe": build_voivodes_axe,
    "felling_axe": build_felling_axe,
    "long_axe": build_long_axe,
    "bardiche": build_bardiche,
    "halberd": build_halberd,
    "poleaxe": build_poleaxe,
    "order_halberd": build_order_halberd,
    "princes_poleaxe": build_princes_poleaxe,
    "oak_feller": build_oak_feller,
}
