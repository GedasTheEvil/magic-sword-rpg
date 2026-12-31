"""The spears (plan spear-types): eight beside items.py's `spear` and `leitis_spear`, pitchforks and tridents among them.
items.py builds, bakes and exports them (`--only war_fork`), tools/weapon_render.py makes the whole range and its
pictures.

Built at about the size the paper doll shows (metres; WEAPONS in paper_doll.py): 1.8 to 1.9 tall, the butt at 0,
upright on the Z axis, the camera at -Y. The shafts look alike, so the heads differ in outline: a chipped flint, two
tines, a leaf with a crossbar, three barbed tines, a long head with langets, a slim point over a hand guard, two long
tines with a hook, a head with wings. A spear stays inside one cell of the grid (about 0.2 wide), a fork or a trident two.
"""

import importlib
import math

from mathutils import Vector as V

import weapon_parts
from common import cone, ellipsoid, metal, tube
from decor import box, place, stripes

importlib.reload(weapon_parts)
from weapon_parts import FRONT, band, blade, diamond, smooth, spindle, wrap  # noqa: E402

COL = {
    "flint": (0.10, 0.10, 0.11),
    "flint_dark": (0.04, 0.04, 0.05),
    "flint_light": (0.24, 0.23, 0.21),
    "bent_wood": (0.40, 0.28, 0.16),
    "bent_wood_dark": (0.22, 0.14, 0.07),
    "fork_iron": metal((0.16, 0.16, 0.17)),
    "polished_ash": (0.68, 0.52, 0.32),
    "polished_ash_dark": (0.50, 0.36, 0.20),
    "oak_bark": (0.09, 0.065, 0.045),
    "oak_bark_light": (0.18, 0.15, 0.11),
    "tar": (0.04, 0.035, 0.03),
    "float_cork": (0.70, 0.52, 0.30),
    "float_red": (0.60, 0.10, 0.05),
    "lance_white": (0.84, 0.82, 0.76),
    "lance_black": (0.05, 0.05, 0.055),
}

SPECS = {
    "flint": stripes("v", 0.018, [(3, "flint"), (1, "flint_dark"), (2, "flint"), (1, "flint_light")], "LINEAR"),
    "bent_wood": stripes("u", 1 / 6, [(4, "bent_wood"), (1, "bent_wood_dark")], "LINEAR"),
    "bent_wood_dark": ("solid", "bent_wood_dark"),
    "fork_iron": ("solid", "fork_iron"),
    "polished_ash": stripes("u", 1 / 7, [(4, "polished_ash"), (1, "polished_ash_dark")], "LINEAR"),
    "oak_bark": stripes("v", 0.03, [(4, "oak_bark"), (1, "oak_bark_light")], "LINEAR"),
    "tar": ("solid", "tar"),
    "net_float": stripes("v", 0.02, [(2, "float_cork"), (1, "float_red"), (2, "float_cork")]),
    "lance_paint": stripes("v", 0.16, [(1, "lance_white"), (1, "lance_black")]),
}


# ---------------------------------------------------------------- parts


def shaft(b, mat, z0, z1, r0, r1=None, bend=()):
    """A round shaft up the Z axis; bend: (z, x) points it passes through instead of x 0."""
    r1 = r1 or r0
    keys = sorted([(z0, 0.0), (z1, 0.0)] + list(bend))
    b.add(tube([(V((x, 0, z)), r0 + (r1 - r0) * (z - z0) / (z1 - z0), r0 + (r1 - r0) * (z - z0) / (z1 - z0)) for z, x in keys],
               sub=4, n=10, ref=FRONT), mat, "root")


def socket(b, mat, z0, z1, r0, r1):
    """The head's socket round the shaft's top, narrowing upwards."""
    b.add(spindle([(z0, r0), ((z0 + z1) / 2, (r0 + r1) / 2 * 1.02), (z1, r1)], n=12), mat, "root")


def butt(b, mat, z1, r):
    """An iron butt cap, pointed."""
    b.add(spindle([(0.0, 0.002), (z1 * 0.5, r * 0.8), (z1, r)], n=10), mat, "root")


def leaf(b, mat, rows):
    """A leaf head from rows (z, half width, half thickness), a diamond section: a midrib down its middle."""
    b.add(spindle(rows, n=8, shape=diamond, sub=3), mat, "root")


def langets(b, mat, z0, z1, r, w=0.008):
    """Steel straps down the shaft from the socket, on its two faces, riveted."""
    for s in (-1, 1):
        b.add(place(box(w, 0.0025, z1 - z0), loc=(0, s * (r + 0.001), (z0 + z1) / 2)), mat, "root")
        for z in (z0 + 0.2 * (z1 - z0), z0 + 0.7 * (z1 - z0)):
            b.add(ellipsoid((0, s * (r + 0.003), z), (0.0026, 0.0026, 0.0016), n=6, rings=3, axis=V((0, s, 0)), ref=V((0, 0, 1))), mat, "root")


def tine(b, mat, pts, r, tip=0.0012):
    """A round tine through the points (x, z), tapering to its tip."""
    n = len(pts) - 1
    b.add(tube([(V((x, 0, z)), r + (tip - r) * max(0.0, (k - n + 2) / 2), r + (tip - r) * max(0.0, (k - n + 2) / 2)) for k, (x, z) in enumerate(pts)],
               sub=3, n=8, ref=FRONT), mat, "root")


def barb(b, mat, x, z, side, size=0.022):
    """A barb back down from a tine's tip, to the side (-1 left, 1 right)."""
    b.add(cone(V((x, 0, z)), V((side * 0.45, 0, -1)), size, 0.0045, n=5), mat, "root")


def crosspiece(b, mat, z, half, r):
    """The iron bar a fork's tines rise from, bent up a little at its ends."""
    b.add(tube([(V((-half, 0, z + 0.012)), r, r), (V((-half * 0.5, 0, z + 0.002)), r, r), (V((0, 0, z)), r * 1.15, r * 1.15),
                (V((half * 0.5, 0, z + 0.002)), r, r), (V((half, 0, z + 0.012)), r, r)], sub=3, n=8, ref=FRONT), mat, "root")


# ---------------------------------------------------------------- the spears


def build_flint_spear(b, M):
    """A chipped grey flint tied with sinew into a split, crooked stick."""
    shaft(b, M["bent_wood"], 0.0, 1.60, 0.0150, 0.0125, bend=((0.3, 0.008), (0.7, -0.010), (1.05, 0.006), (1.35, -0.006)))
    b.add(spindle([(1.48, 0.0003, 0.0128), (1.64, 0.0003, 0.0118)], n=4), M["bent_wood_dark"], "root")  # the split
    rows = [(1.58, 0.012, 0.007), (1.61, 0.026, 0.009), (1.635, 0.031, 0.010), (1.66, 0.027, 0.009), (1.69, 0.030, 0.008),
            (1.72, 0.022, 0.007), (1.745, 0.023, 0.006), (1.77, 0.013, 0.004), (1.80, 0.003, 0.002)]
    b.add(spindle(rows, n=7, shape=diamond, sub=1), M["flint"], "root")  # few sections: the chipped facets
    wrap(b, M["sinew"], 1.56, 1.64, 0.0140, 9)
    wrap(b, M["sinew"], 1.50, 1.53, 0.0135, 3)


def build_pitchfork(b, M):
    """Two iron tines, the right one bent out, on a shaft polished by hands."""
    shaft(b, M["polished_ash"], 0.0, 1.50, 0.0150, 0.0140)
    b.add(ellipsoid((0, 0, 0.004), (0.015, 0.015, 0.008), n=10, rings=4), M["polished_ash"], "root")
    socket(b, M["fork_iron"], 1.44, 1.56, 0.0165, 0.012)
    crosspiece(b, M["fork_iron"], 1.555, 0.075, 0.007)
    tine(b, M["fork_iron"], [(-0.075, 1.567), (-0.078, 1.62), (-0.078, 1.72), (-0.074, 1.83)], 0.0065)
    tine(b, M["fork_iron"], [(0.075, 1.567), (0.078, 1.62), (0.092, 1.68), (0.118, 1.74), (0.135, 1.80)], 0.0065)


def build_boar_spear(b, M):
    """A broad leaf of iron with a crossbar under it to stop the boar, the bark left on the shaft."""
    shaft(b, M["oak_bark"], 0.0, 1.50, 0.0170, 0.0155)
    for z in (0.35, 0.8, 1.15):  # knots
        b.add(ellipsoid((0.008, 0, z), (0.018, 0.018, 0.024), n=8, rings=4), M["oak_bark"], "root")
    wrap(b, M["leather"], 0.68, 0.92, 0.0175, 16)
    butt(b, M["fork_iron"], 0.05, 0.0165)
    socket(b, M["axe_iron"], 1.46, 1.60, 0.0185, 0.012)
    b.add(tube([(V((-0.065, 0, 1.53)), 0.007, 0.006), (V((0, 0, 1.535)), 0.009, 0.008), (V((0.065, 0, 1.53)), 0.007, 0.006)],
               sub=2, n=8, ref=FRONT), M["axe_iron"], "root")  # the crossbar
    for x in (-0.068, 0.068):
        b.add(ellipsoid((x, 0, 1.53), (0.009, 0.008, 0.009), n=8, rings=4), M["axe_iron"], "root")
    wrap(b, M["leather"], 1.505, 1.55, 0.0195, 3)
    leaf(b, M["iron_blade"], [(1.59, 0.012, 0.008), (1.63, 0.048, 0.008), (1.68, 0.058, 0.0075), (1.73, 0.050, 0.007),
                              (1.79, 0.030, 0.006), (1.84, 0.010, 0.004), (1.86, 0.0015, 0.0015)])


def build_fishing_trident(b, M):
    """Three barbed tines bound on with tarred cord, a net float still tied to the shaft."""
    shaft(b, M["ash"], 0.0, 1.50, 0.0150, 0.0140)
    socket(b, M["fork_iron"], 1.46, 1.56, 0.0160, 0.012)
    wrap(b, M["tar"], 1.42, 1.52, 0.0175, 10)
    crosspiece(b, M["fork_iron"], 1.555, 0.085, 0.006)
    for x, sway in ((-0.085, -0.02), (0.0, 0.0), (0.085, 0.02)):
        top = 1.84 if x == 0 else 1.79
        tine(b, M["fork_iron"], [(x, 1.56), (x + sway * 0.3, 1.64), (x + sway, top)], 0.0055)
        barb(b, M["fork_iron"], x + sway - 0.001, top - 0.012, -1 if x <= 0 else 1)
        if x == 0:
            barb(b, M["fork_iron"], x + 0.001, top - 0.012, 1)
    b.add(tube([(V((0.012, -0.006, 1.05)), 0.0018, 0.0018), (V((0.03, -0.008, 0.98)), 0.0018, 0.0018), (V((0.045, -0.008, 0.93)), 0.0018, 0.0018)],
               sub=2, n=5, ref=FRONT), M["cord"], "root")
    wrap(b, M["cord"], 1.04, 1.07, 0.0155, 3)
    b.add(ellipsoid((0.05, -0.008, 0.90), (0.022, 0.018, 0.034), n=12, rings=6), M["net_float"], "root")


def build_steel_spear(b, M):
    """A long bright head with a midrib, on steel langets, a steel butt."""
    shaft(b, M["ash"], 0.0, 1.52, 0.0150, 0.0135)
    butt(b, M["steel"], 0.07, 0.0158)
    wrap(b, M["leather"], 0.70, 0.95, 0.016, 18)
    langets(b, M["steel"], 1.30, 1.48, 0.0138)
    socket(b, M["steel"], 1.47, 1.56, 0.0165, 0.010)
    band(b, M["steel_dark"], 1.475, 0.0182, 0.01)
    leaf(b, M["steel_blade"], [(1.55, 0.010, 0.0075), (1.60, 0.026, 0.0078), (1.68, 0.030, 0.0072), (1.78, 0.025, 0.0062),
                               (1.86, 0.014, 0.0045), (1.91, 0.0015, 0.0015)])


def build_knights_lance(b, M):
    """A slim point, a round guard over the hand, the shaft painted white and black, swelling to the guard."""
    b.add(spindle([(0.0, 0.010), (0.06, 0.016), (0.62, 0.016), (0.70, 0.013), (0.86, 0.013), (0.93, 0.021), (1.2, 0.019),
                   (1.6, 0.013), (1.72, 0.011)], n=12, sub=3), M["lance_paint"], "root")
    wrap(b, M["leather"], 0.70, 0.86, 0.0145, 12)
    b.add(tube([(V((0, 0, 0.88)), 0.016, 0.016), (V((0, 0, 0.91)), 0.045, 0.045), (V((0, 0, 0.94)), 0.068, 0.068),
                (V((0, 0, 0.945)), 0.070, 0.070), (V((0, 0, 0.96)), 0.04, 0.04), (V((0, 0, 0.99)), 0.021, 0.021)],
               sub=2, n=20, ref=FRONT), M["steel"], "root")  # the vamplate, its open side down over the hand
    socket(b, M["steel"], 1.70, 1.76, 0.0125, 0.0085)
    leaf(b, M["steel_blade"], [(1.75, 0.008, 0.007), (1.79, 0.015, 0.007), (1.84, 0.011, 0.005), (1.89, 0.0015, 0.0015)])


def build_war_fork(b, M):
    """Two long straight steel tines and a hook at the side to pull a man down."""
    shaft(b, M["ash"], 0.0, 1.42, 0.0155, 0.0145)
    butt(b, M["steel"], 0.06, 0.016)
    wrap(b, M["leather"], 0.68, 0.92, 0.0165, 16)
    langets(b, M["steel"], 1.20, 1.40, 0.0145)
    socket(b, M["steel"], 1.38, 1.47, 0.0170, 0.013)
    crosspiece(b, M["steel"], 1.47, 0.07, 0.0085)
    for x in (-0.07, 0.07):
        tine(b, M["steel"], [(x, 1.475), (x, 1.60), (x, 1.75), (x * 0.96, 1.90)], 0.0068)
    tine(b, M["steel"], [(0.012, 1.43), (0.07, 1.425), (0.125, 1.40), (0.145, 1.37), (0.14, 1.34), (0.124, 1.33)], 0.0065)


def build_winged_spear(b, M):
    """Wings stand out under a head of welded patterns; silver bands the socket."""
    shaft(b, M["ash"], 0.0, 1.47, 0.0150, 0.0138)
    butt(b, M["steel"], 0.07, 0.0158)
    wrap(b, M["red_leather"], 0.70, 0.94, 0.016, 18)
    socket(b, M["steel_dark"], 1.43, 1.60, 0.0175, 0.011)
    for z in (1.445, 1.50, 1.555):
        band(b, M["silver"], z, 0.0175 - 0.012 * (z - 1.43), 0.010)
    for s in (-1, 1):  # the wings
        b.add(blade(smooth([(1.515, 0.004, 0.004, s * 0.020), (1.53, 0.020, 0.0045, s * 0.045), (1.545, 0.020, 0.004, s * 0.060),
                            (1.555, 0.006, 0.003, s * 0.070)], 3), "diamond"), M["steel"], "root")
    leaf(b, M["damask"], [(1.59, 0.011, 0.008), (1.64, 0.034, 0.008), (1.71, 0.039, 0.0075), (1.79, 0.031, 0.0065),
                          (1.86, 0.016, 0.0045), (1.91, 0.0015, 0.0015)])


BUILDERS = {
    "flint_spear": build_flint_spear,
    "pitchfork": build_pitchfork,
    "boar_spear": build_boar_spear,
    "fishing_trident": build_fishing_trident,
    "steel_spear": build_steel_spear,
    "knights_lance": build_knights_lance,
    "war_fork": build_war_fork,
    "winged_spear": build_winged_spear,
}
