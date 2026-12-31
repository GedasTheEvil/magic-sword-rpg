"""The staves (plan staff-types): six, from the hazel branch to the amber staff (the iron-shod `staff` among them, once
built in paper_doll.py). items.py builds, bakes and exports them (`--only krivule`), tools/weapon_render.py makes the
whole range and its pictures.

Built at the size the paper doll shows (metres; WEAPONS in paper_doll.py): 1.5 tall, the foot at 0, upright on the Z
axis, the camera at -Y. The shafts look alike, so each head has an outline of its own: twigs and leaves, a knob, a ball
with a loop, iron caps, a crook with ribbons, silver roots round an amber lump. All but the krivule's crook stay inside
one cell of the grid (about 0.18 wide).
"""

import importlib
import math

from mathutils import Matrix
from mathutils import Vector as V

import weapon_parts
from common import ellipsoid, metal, tube
from decor import box, place, stripes

importlib.reload(weapon_parts)
from weapon_parts import FRONT, band, spindle  # noqa: E402

COL = {
    "hazel_bark": (0.11, 0.075, 0.05),
    "hazel_bark_light": (0.22, 0.18, 0.13),
    "hazel": (0.32, 0.19, 0.08),
    "hazel_dark": (0.18, 0.10, 0.04),
    "leaf": (0.06, 0.16, 0.02),
    "leaf_dark": (0.03, 0.08, 0.01),
    "cut_wood": (0.78, 0.66, 0.44),
    "tin": metal((0.75, 0.75, 0.72)),
    "staff_iron": metal((0.30, 0.30, 0.32)),
    "ash_black": (0.16, 0.11, 0.07),
    "ash_black_dark": (0.09, 0.06, 0.04),
    "carving": (0.12, 0.07, 0.03),
    "linen_white": (0.62, 0.58, 0.48),
    "ribbon_red": (0.55, 0.04, 0.03),
    "ribbon_green": (0.12, 0.34, 0.14),
}

SPECS = {
    "hazel_bark": stripes("v", 0.05, [(6, "hazel_bark"), (1, "hazel_bark_light")], "LINEAR"),
    "hazel": stripes("u", 1 / 7, [(3, "hazel"), (1, "hazel_dark")], "LINEAR"),
    "leaf": stripes("u", 1.0, [(3, "leaf"), (1, "leaf_dark"), (3, "leaf")], "LINEAR"),
    "cut_wood": ("solid", "cut_wood"),
    "tin": ("solid", "tin"),
    "staff_iron": ("solid", "staff_iron"),
    "ash_black": stripes("u", 1 / 7, [(3, "ash_black"), (1, "ash_black_dark")], "LINEAR"),
    "carving": ("solid", "carving"),
    "ash_dark_ring": ("solid", "hazel_dark"),
    "ribbon_red": stripes("u", 1 / 5, [(2, "linen_white"), (1, "ribbon_red"), (1, "linen_white"), (1, "ribbon_green")]),
    "ribbon_white": stripes("v", 0.02, [(5, "linen_white"), (1, "ribbon_red")]),
}

TOP = 1.5


# ---------------------------------------------------------------- parts


def shaft(b, mat, z0, z1, r0, r1=None, bend=(), n=12):
    """A round shaft up the Z axis; bend: (z, x) points it passes through instead of x 0."""
    r1 = r1 or r0
    keys = sorted([(z0, 0.0), (z1, 0.0)] + list(bend))
    b.add(tube([(V((x, 0, z)), r0 + (r1 - r0) * (z - z0) / (z1 - z0), r0 + (r1 - r0) * (z - z0) / (z1 - z0)) for z, x in keys],
               sub=4, n=n, ref=FRONT), mat, "root")


def twig(b, mat, pts, r):
    """A tapering twig through the points (x, z)."""
    n = len(pts) - 1
    b.add(tube([(V((x, 0, z)), max(r * (1 - 0.8 * k / n), 0.0015), max(r * (1 - 0.8 * k / n), 0.0015)) for k, (x, z) in enumerate(pts)],
               sub=3, n=6, ref=FRONT), mat, "root")


def leaf(b, mat, base, angle, length, width):
    """A flat leaf from `base` (x, z), pointing at `angle` (degrees from up, positive to the right), its face to the camera."""
    d = V((math.sin(math.radians(angle)), 0, math.cos(math.radians(angle))))
    c = V((base[0], -0.002, base[1])) + d * length / 2
    b.add(ellipsoid(c, (width, 0.0015, length / 2), n=10, rings=6, axis=d, ref=FRONT), mat, "root")


def stud(b, mat, x, z, r, y):
    """A round iron stud on both faces, y out from the middle."""
    for s in (-1, 1):
        b.add(ellipsoid((x, s * y, z), (r, r, r * 0.6), n=8, rings=3, axis=V((0, s, 0)), ref=V((0, 0, 1))), mat, "root")


# ---------------------------------------------------------------- the staves


def build_hazel_branch(b, M):
    """A crooked hazel branch, bark on, a few twigs and two leaves left at the top, the cut ends pale."""
    bend = ((0.25, 0.010), (0.55, -0.012), (0.85, 0.008), (1.15, -0.010), (1.36, 0.004))
    shaft(b, M["hazel_bark"], 0.0, 1.44, 0.019, 0.012, bend)
    b.add(ellipsoid((0, 0, 0.0), (0.019, 0.019, 0.003), n=10, rings=3), M["cut_wood"], "root")  # the cut foot
    for x, z, s in ((0.012, 0.42, 1), (-0.014, 0.72, -1), (0.010, 1.02, 1)):  # twigs cut off, their stumps
        twig(b, M["hazel_bark"], [(x, z), (x + s * 0.018, z + 0.012)], 0.006)
        b.add(ellipsoid((x + s * 0.019, 0, z + 0.013), (0.004, 0.004, 0.002), n=6, rings=3, axis=V((s, 0, 0.6))), M["cut_wood"], "root")
    twig(b, M["hazel_bark"], [(0.004, 1.30), (0.022, 1.37), (0.036, 1.44), (0.042, 1.49)], 0.006)
    twig(b, M["hazel_bark"], [(-0.008, 1.22), (-0.025, 1.29), (-0.038, 1.34)], 0.005)
    twig(b, M["hazel_bark"], [(0.004, 1.42), (0.0, 1.47), (-0.010, 1.51)], 0.006)
    leaf(b, M["leaf"], (0.042, 1.485), 20, 0.070, 0.024)
    leaf(b, M["leaf"], (-0.038, 1.335), -30, 0.064, 0.022)


def build_staff(b, M):
    """Seasoned hazel, as tall as its bearer, knots where the twigs were, a knob at the top, shod with iron."""
    shaft(b, M["hazel"], 0.03, 1.44, 0.018, 0.020)
    for z in (0.5, 0.93, 1.2):
        b.add(ellipsoid((0.006, 0, z), (0.024, 0.022, 0.03), n=10, rings=5), M["hazel"], "root")
    b.add(ellipsoid((0, 0, 1.44), (0.032, 0.032, 0.06), n=12, rings=6), M["hazel"], "root")
    b.add(spindle([(0.0, 0.008), (0.015, 0.019), (0.08, 0.020)], n=12), M["staff_iron"], "root")
    band(b, M["staff_iron"], 0.08, 0.0205, 0.008)


def build_pilgrims_staff(b, M):
    """A turned knob, a leather loop for the wrist under it, a small tin badge from a far shrine."""
    shaft(b, M["ash"], 0.03, 1.38, 0.016, 0.017)
    b.add(spindle([(0.0, 0.006), (0.012, 0.015), (0.035, 0.0165)], n=10), M["staff_iron"], "root")
    turned = [(1.36, 0.017), (1.375, 0.024), (1.39, 0.017), (1.405, 0.014), (1.42, 0.022), (1.45, 0.033), (1.48, 0.031),
              (1.50, 0.020), (1.508, 0.006)]
    b.add(spindle(turned, n=16, sub=2), M["ash"], "root")
    for z in (1.375, 1.42):
        band(b, M["ash_dark_ring"], z, 0.0245 if z < 1.4 else 0.0225, 0.004)
    band(b, M["leather"], 1.31, 0.019, 0.02)
    loop = [(0.0, 1.31), (-0.03, 1.27), (-0.045, 1.21), (-0.035, 1.16), (-0.012, 1.15), (0.008, 1.19), (0.012, 1.25), (0.006, 1.30)]
    b.add(tube([(V((x, -0.012, z)), 0.007, 0.0018) for x, z in loop], sub=3, n=6, ref=FRONT), M["leather"], "root")
    for s in (-1, 1):  # the badge: a scallop of tin
        b.add(ellipsoid((0, s * 0.017, 1.24), (0.019, 0.003, 0.022), n=12, rings=3, axis=V((0, s, 0)), ref=V((0, 0, 1))), M["tin"], "root")
        for k in range(5):
            a = math.radians(-50 + 25 * k)
            b.add(place(box(0.0015, 0.001, 0.03), loc=(0.009 * math.sin(a), s * 0.0205, 1.236)), M["staff_iron"], "root")


def build_ironbound_staff(b, M):
    """Dark ash with iron bands and studs at both ends: either end will do."""
    shaft(b, M["ash_black"], 0.03, 1.47, 0.019)
    for z0, z1 in ((0.0, 0.03), (1.47, 1.5)):
        b.add(spindle([(z0, 0.017 if z0 == 0 else 0.0195), (z1, 0.0195 if z0 == 0 else 0.016)], n=12, sub=1), M["staff_iron"], "root")
    for end in (0.0, 1.5):
        s = 1 if end == 0 else -1
        for dz in (0.03, 0.12, 0.21):
            band(b, M["staff_iron"], end + s * dz, 0.022, 0.024)
        for dz in (0.075, 0.165):
            for x in (-0.008, 0.008):
                stud(b, M["staff_iron"], x, end + s * dz, 0.006, 0.0175)


def build_krivule(b, M):
    """The krivis' sign: a stave grown bent at the top into a crook, carved with signs down its face, linen ribbons tied
    where it bends."""
    crook = [(V((0, 0, 0.0)), 0.016, 0.016), (V((0, 0, 0.6)), 0.017, 0.017), (V((0.004, 0, 1.15)), 0.018, 0.018),
             (V((0.0, 0, 1.32)), 0.018, 0.018), (V((-0.025, 0, 1.43)), 0.018, 0.017), (V((-0.08, 0, 1.49)), 0.017, 0.016),
             (V((-0.145, 0, 1.49)), 0.016, 0.015), (V((-0.19, 0, 1.45)), 0.015, 0.014), (V((-0.205, 0, 1.39)), 0.014, 0.013),
             (V((-0.195, 0, 1.34)), 0.013, 0.012)]
    b.add(tube(crook, sub=4, n=12, ref=FRONT), M["hazel"], "root")
    b.add(ellipsoid((-0.194, 0, 1.335), (0.012, 0.011, 0.006), n=8, rings=3), M["hazel"], "root")
    for k in range(9):  # the signs: notches, crosses and zigzags cut down its face
        z = 0.62 + 0.065 * k
        kind = k % 3
        for s in (-1, 1):
            y = s * 0.0172
            if kind == 0:
                b.add(place(box(0.022, 0.0012, 0.0025), loc=(0, y, z)), M["carving"], "root")
                b.add(place(box(0.022, 0.0012, 0.0025), loc=(0, y, z + 0.012)), M["carving"], "root")
            elif kind == 1:
                for a in (0.7, -0.7):
                    b.add(place(box(0.024, 0.0012, 0.0025), r=_rot_y(a), loc=(0, y, z + 0.006)), M["carving"], "root")
            else:
                for j in range(4):
                    a = 0.8 if j % 2 else -0.8
                    b.add(place(box(0.009, 0.0012, 0.0022), r=_rot_y(a), loc=(-0.012 + 0.008 * j, y, z + 0.006)), M["carving"], "root")
    band(b, M["ribbon_white"], 1.30, 0.0195, 0.016)
    for k, (dx, length, mat) in enumerate(((-0.02, 0.30, "ribbon_red"), (0.012, 0.24, "ribbon_white"), (-0.004, 0.34, "ribbon_red"))):
        pts = [V((dx + 0.02 * math.sin(5 * t + k) - 0.03 * t * (k - 1), -0.006 + 0.003 * k, 1.30 - length * t)) for t in [i / 8 for i in range(9)]]
        b.add(tube([(p, 0.009, 0.0012) for p in pts], sub=2, n=6, ref=FRONT), M[mat], "root")


def _rot_y(a):
    return Matrix.Rotation(a, 3, "Y")


def build_amber_staff(b, M):
    """Black bog oak, and at its head a lump of clear amber held by silver roots."""
    shaft(b, M["bog_oak"], 0.03, 1.34, 0.0175, 0.0195)
    b.add(spindle([(0.0, 0.008), (0.012, 0.017), (0.035, 0.018)], n=12), M["silver"], "root")
    for z in (0.75, 0.80):
        band(b, M["silver"], z, 0.020, 0.006)
    b.add(spindle([(1.30, 0.020), (1.34, 0.024), (1.36, 0.020)], n=12), M["silver"], "root")
    b.add(ellipsoid((0, 0, 1.415), (0.040, 0.034, 0.055), n=14, rings=8), M["amber"], "root")
    b.add(ellipsoid((-0.012, -0.03, 1.43), (0.008, 0.004, 0.014), n=6, rings=3), M["glint"], "root")
    for k in range(5):  # the roots: silver wires from the collar up round the amber
        a = 2 * math.pi * k / 5 + 0.3
        pts = []
        for j in range(7):
            t = j / 6
            r = 0.022 + 0.022 * math.sin(math.pi * t * 0.85)
            pts.append((V((r * math.cos(a + 0.5 * t), r * math.sin(a + 0.5 * t), 1.355 + 0.1 * t)), 0.0035 * (1 - 0.6 * t), 0.0035 * (1 - 0.6 * t)))
        b.add(tube(pts, sub=3, n=6, ref=V((0, 0, 1))), M["silver"], "root")
    for k in range(3):  # small roots down the oak
        a = 2 * math.pi * k / 3
        pts = [(V((0.0195 * math.cos(a + 0.4 * t), 0.0195 * math.sin(a + 0.4 * t), 1.30 - 0.07 * t)), 0.0025 * (1 - 0.6 * t), 0.0025 * (1 - 0.6 * t)) for t in (0, 0.5, 1)]
        b.add(tube(pts, sub=3, n=6, ref=V((0, 0, 1))), M["silver"], "root")


BUILDERS = {
    "hazel_branch": build_hazel_branch,
    "staff": build_staff,
    "pilgrims_staff": build_pilgrims_staff,
    "ironbound_staff": build_ironbound_staff,
    "krivule": build_krivule,
    "amber_staff": build_amber_staff,
}
