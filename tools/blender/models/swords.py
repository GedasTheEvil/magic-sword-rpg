"""The swords (plan sword-types): eight one-handed ones beside items.py's bronze sword, eight two-handed ones. items.py builds,
bakes and exports them (`--only iron_sword`), tools/weapon_render.py makes the whole range and its pictures.

Built at the size the paper doll shows (metres; WEAPONS in paper_doll.py). A picture tells the player which sword it is, so
each has an outline of its own: guard, pommel, the blade's width and its tip, not only a colour.
"""

import importlib
import math

from mathutils import Vector as V

import weapon_parts
from common import ellipsoid, metal, tube
from decor import box, place, stripes

importlib.reload(weapon_parts)
from weapon_parts import (FRONT, ball, band, blade, cross, crossbar, disc, fur, hoop, lobes, lozenges, pits, ripple, smooth,  # noqa: E402
                          spindle, wrap)

COL = {
    "bright": metal((0.62, 0.64, 0.68)),
    "bright_edge": metal((0.88, 0.90, 0.94)),
    "groove": metal((0.24, 0.25, 0.28)),
    "iron": metal((0.13, 0.13, 0.145)),
    "iron_edge": metal((0.36, 0.37, 0.40)),
    "black_iron": metal((0.055, 0.055, 0.065)),
    "rust": metal((0.13, 0.058, 0.028), 0.25),
    "rust_edge": metal((0.24, 0.15, 0.10), 0.5),
    "rust_red": (0.27, 0.075, 0.018),
    "rust_dark": (0.035, 0.016, 0.010),
    "silver": metal((0.86, 0.87, 0.88)),
    "niello": (0.03, 0.03, 0.035),
    "brass": metal((0.78, 0.56, 0.20)),
    "damask": metal((0.72, 0.74, 0.78)),
    "damask_dark": metal((0.10, 0.11, 0.14)),
    "amber": (0.86, 0.34, 0.03),
    "oak": (0.42, 0.27, 0.13),
    "oak_dark": (0.27, 0.16, 0.07),
    "white_leather": (0.80, 0.77, 0.68),
    "white_leather_dark": (0.55, 0.51, 0.42),
    "red_leather": (0.24, 0.018, 0.016),
    "red_leather_dark": (0.09, 0.008, 0.008),
    "fur_light": (0.40, 0.25, 0.13),
    "fur_dark": (0.20, 0.11, 0.05),
}


def edged(edge, middle, share=6):
    """A blade's colours from edge to edge: the ground edges lighter (weapon_parts.blade: u 0 to 1)."""
    return stripes("u", 1.0, [(1, edge), (share, middle), (1, edge)])


SPECS = {
    "bright_blade": edged("bright_edge", "bright"),
    "bright": ("solid", "bright"),
    "groove": ("solid", "groove"),
    "iron_blade": edged("iron_edge", "iron"),
    "iron": ("solid", "iron"),
    "giant_blade": edged("iron_edge", "black_iron", 12),
    "black_iron": ("solid", "black_iron"),
    "rust_blade": edged("rust_edge", "rust", 8),
    "rust": ("solid", "rust"),
    "rust_red": ("solid", "rust_red"),
    "rust_dark": ("solid", "rust_dark"),
    "silver": ("solid", "silver"),
    "silver_inlay": stripes("v", 0.007, [(3, "silver"), (2, "niello")]),
    "niello_plain": ("solid", "niello"),
    "brass": ("solid", "brass"),
    "damask": stripes("v", 0.034, [(2, "damask"), (1, "damask_dark"), (1, "damask"), (2, "damask_dark")], "LINEAR"),
    "amber": ("solid", "amber"),
    "oak": stripes("u", 0.21, [(3, "oak"), (1, "oak_dark"), (2, "oak"), (1, "oak_dark")], "LINEAR"),
    "white_leather": stripes("v", 0.012, [(4, "white_leather"), (1, "white_leather_dark")]),
    "red_leather": stripes("v", 0.012, [(4, "red_leather"), (1, "red_leather_dark")]),
    "fur_light": ("solid", "fur_light"),
    "fur_dark": ("solid", "fur_dark"),
}


def fuller(b, M, z0, z1, w0, w1, y0, y1):
    """The groove down a blade's middle, painted: a dark strip on both faces, a hair above them, running out in a point."""
    b.add(blade([(z0, w0, y0), (z1 - 0.05, w1, y1), (z1, 0.0008, y1)], "blunt"), M["groove"], "root")


def grip(b, mat, z0, z1, r, waist=0.0):
    """A grip a little flat, thicker in its middle (waist below 0: thinner)."""
    b.add(spindle([(z0, r, r * 0.8), ((z0 + z1) / 2, r + 0.002 - waist, r * 0.85), (z1, r, r * 0.8)], n=12), mat, "root")


# ---------------------------------------------------------------- one-handed


def build_wooden_sword(b, M):
    """A practice sword of ash: one plank with a round end, a peg for a guard, cord for a grip, dents in its edges."""
    rows = smooth([(0.0, 0.017, 0.012), (0.13, 0.016, 0.012), (0.17, 0.024, 0.011), (0.45, 0.025, 0.010), (0.66, 0.024, 0.009), (0.70, 0.019, 0.008),
                   (0.72, 0.008, 0.006)])
    notches = ((0.30, 1, 0.007, 0.012), (0.38, -1, 0.006, 0.010), (0.47, 1, 0.005, 0.010), (0.56, -1, 0.008, 0.014))
    b.add(blade(rows, "blunt", notches), M["ash"], "root")
    b.add(place(box(0.15, 0.034, 0.026), loc=(0, 0, 0.148)), M["wood"], "root")
    wrap(b, M["cord"], 0.03, 0.125, 0.0165, 9)


def build_rusty_sword(b, M):
    """Dug out of a field: a brown pitted blade with a chipped edge, one arm of its guard gone, the tang half bare."""
    rows = [(0.13, 0.024, 0.006), (0.35, 0.022, 0.0055), (0.55, 0.018, 0.005), (0.66, 0.012, 0.004), (0.71, 0.002, 0.0015, 0.007)]
    notches = ((0.24, 1, 0.008, 0.012), (0.33, -1, 0.006, 0.010), (0.42, 1, 0.011, 0.016), (0.52, -1, 0.009, 0.013), (0.60, 1, 0.006, 0.012))
    b.add(blade(rows, "flat", notches), M["rust_blade"], "root")
    pits(b, (M["rust_dark"], M["rust_red"]), rows, 0.15, 0.66, 34, seed=5, size=0.009)
    b.add(place(box(0.013, 0.007, 0.13), loc=(0, 0, 0.068)), M["rust"], "root")  # the bare tang
    grip(b, M["leather"], 0.068, 0.122, 0.0125)
    wrap(b, M["leather"], 0.05, 0.12, 0.013, 5)
    crossbar(b, M["rust"], 0.13, 0.055, 0.007, 0.010, x0=-0.026)
    b.add(ellipsoid((0, 0, 0.008), (0.014, 0.009, 0.008), n=8, rings=5), M["rust_dark"], "root")


def build_iron_sword(b, M):
    """A smith's plain work: a broad dark blade with a round tip, a short straight bar of a guard, a half-round pommel."""
    rows = smooth([(0.13, 0.030, 0.007), (0.45, 0.030, 0.006), (0.65, 0.028, 0.005), (0.71, 0.021, 0.004), (0.74, 0.004, 0.002)])
    b.add(blade(rows, "flat"), M["iron_blade"], "root")
    b.add(place(box(0.104, 0.026, 0.018), loc=(0, 0, 0.13)), M["iron"], "root")
    grip(b, M["leather"], 0.03, 0.122, 0.0135)
    wrap(b, M["leather"], 0.036, 0.118, 0.0145, 6)
    b.add(tube([(V((0, 0, 0.034)), 0.027, 0.014), (V((0, 0, 0.018)), 0.024, 0.013), (V((0, 0, 0.003)), 0.012, 0.008)], sub=2, n=14, ref=FRONT), M["iron"], "root")


def build_steel_sword(b, M):
    """Bright steel: a tapered blade with one fuller, a slightly bent guard, a disc for a pommel."""
    b.add(blade([(0.13, 0.026, 0.0065), (0.62, 0.018, 0.005), (0.70, 0.013, 0.0045), (0.765, 0.001, 0.001)], "flat"), M["bright_blade"], "root")
    fuller(b, M, 0.13, 0.55, 0.0055, 0.004, 0.0068, 0.0055)
    crossbar(b, M["steel"], 0.132, 0.072, 0.0065, 0.010, ends=1.35, droop=0.012)
    grip(b, M["leather"], 0.045, 0.126, 0.0125)
    wrap(b, M["leather"], 0.050, 0.122, 0.0135, 6)
    disc(b, M["steel"], 0.024, 0.024, 0.010)
    disc(b, M["steel_dark"], 0.024, 0.011, 0.0115)


def build_curonian_sword(b, M):
    """The sea raiders' sword: a broad blade with a wide fuller, two short thick bars, a pommel of five lobes, silver inlaid."""
    rows = smooth([(0.125, 0.031, 0.007), (0.40, 0.029, 0.006), (0.58, 0.026, 0.0055), (0.67, 0.019, 0.0045), (0.72, 0.002, 0.0015)])
    b.add(blade(rows, "flat"), M["bright_blade"], "root")
    fuller(b, M, 0.125, 0.62, 0.011, 0.009, 0.0073, 0.0057)
    crossbar(b, M["silver_inlay"], 0.125, 0.050, 0.011, 0.016, ends=0.8)
    grip(b, M["leather"], 0.055, 0.116, 0.0135)
    for z in (0.066, 0.085, 0.104):
        band(b, M["silver"], z, 0.0155, 0.005)
    crossbar(b, M["silver_inlay"], 0.047, 0.043, 0.009, 0.015, ends=0.8)
    lobes(b, M["silver"], 0.027, ((-0.031, 0.009), (-0.017, 0.013), (0.0, 0.018), (0.017, 0.013), (0.031, 0.009)), 0.012)


def build_knights_sword(b, M):
    """A knight's: a long needle of a blade, a very long straight cross, a red grip and a wheel pommel."""
    b.add(blade([(0.145, 0.024, 0.008), (0.50, 0.015, 0.006), (0.70, 0.008, 0.004), (0.80, 0.001, 0.001)]), M["bright_blade"], "root")
    crossbar(b, M["steel"], 0.145, 0.092, 0.0055, 0.009, ends=1.7)
    b.add(place(box(0.030, 0.024, 0.020), loc=(0, 0, 0.146)), M["steel"], "root")
    grip(b, M["red_leather"], 0.052, 0.138, 0.0125)
    for z in (0.055, 0.095, 0.134):
        band(b, M["gold"], z, 0.0148, 0.004)
    disc(b, M["steel"], 0.027, 0.027, 0.008)
    disc(b, M["steel"], 0.027, 0.017, 0.014)
    disc(b, M["gold"], 0.027, 0.008, 0.0155)


def build_damask_sword(b, M):
    """From the far south: waves in the steel, a blade widest near its tip, brass arms bent towards it, a brass bud below."""
    rows = smooth([(0.13, 0.021, 0.006), (0.35, 0.020, 0.0055), (0.55, 0.026, 0.005), (0.64, 0.025, 0.0045), (0.72, 0.013, 0.0035), (0.765, 0.001, 0.001)])
    b.add(ripple(blade(rows, "diamond", fine=6), 0.009, 1.5), M["damask"], "root")
    crossbar(b, M["brass"], 0.128, 0.058, 0.0065, 0.010, ends=0.8, droop=0.036)
    for s in (-1, 1):
        b.add(ellipsoid((s * 0.058, 0, 0.166), (0.009, 0.009, 0.009), n=10, rings=6), M["brass"], "root")
    b.add(blade([(0.125, 0.017, 0.010), (0.150, 0.012, 0.009), (0.175, 0.001, 0.007)], "flat"), M["brass"], "root")  # the tongue
    grip(b, M["ebony"], 0.045, 0.122, 0.012)
    wrap(b, M["brass"], 0.050, 0.118, 0.0115, 4)
    b.add(spindle([(0.0, 0.003), (0.012, 0.014), (0.026, 0.021), (0.040, 0.016), (0.050, 0.012)], n=8), M["brass"], "root")


def build_dukes_sword(b, M):
    """Carried before the duke: gilded arms rolled up at their ends, amber in the pommel, gold cut into a broad blade."""
    rows = [(0.145, 0.030, 0.007), (0.62, 0.023, 0.0055), (0.72, 0.016, 0.0045), (0.79, 0.001, 0.001)]
    b.add(blade(rows, "flat"), M["bright_blade"], "root")
    b.add(blade([(0.145, 0.013, 0.0078), (0.52, 0.008, 0.0066), (0.56, 0.001, 0.0060)], "flat"), M["gold"], "root")  # the gold field
    lozenges(b, M["niello_plain"], [0.20 + 0.045 * k for k in range(7)], 0.0055, 0.015, 0.0078)
    crossbar(b, M["gold"], 0.140, 0.066, 0.0085, 0.012, ends=0.75, droop=-0.014)
    for s in (-1, 1):  # rolled ends
        hoop(b, M["gold"], (s * 0.070, 0, 0.139), 0.012, 0.0055)
        b.add(ellipsoid((s * 0.070, 0, 0.139), (0.006, 0.007, 0.006), n=8, rings=5), M["amber"], "root")
    b.add(ellipsoid((0, 0, 0.143), (0.021, 0.015, 0.017), n=12, rings=6), M["gold"], "root")
    grip(b, M["red_leather"], 0.062, 0.130, 0.013)
    wrap(b, M["gold"], 0.066, 0.128, 0.0125, 4)
    band(b, M["gold_band"], 0.062, 0.016, 0.008)
    disc(b, M["gold"], 0.029, 0.029, 0.010)
    for s in (-1, 1):
        b.add(ellipsoid((0, s * 0.009, 0.029), (0.020, 0.020, 0.009), n=14, rings=6, axis=V((0, s, 0)), ref=V((0, 0, 1))), M["amber"], "root")
        b.add(ellipsoid((-0.006, s * 0.0165, 0.036), (0.004, 0.005, 0.002), n=6, rings=3, axis=V((0, s, 0)), ref=V((0, 0, 1))), M["glint"], "root")


# ---------------------------------------------------------------- two-handed


def build_wooden_greatsword(b, M):
    """A drill sword of oak: a heavy square-ended plank, a thick peg through it, the grip bare wood with cord at both ends."""
    rows = [(0.0, 0.018, 0.015), (0.27, 0.018, 0.015), (0.31, 0.034, 0.014), (1.09, 0.031, 0.012), (1.13, 0.022, 0.011)]
    notches = ((0.52, 1, 0.008, 0.016), (0.63, -1, 0.007, 0.012), (0.75, 1, 0.006, 0.014), (0.90, -1, 0.010, 0.018))
    b.add(blade(rows, "blunt", notches), M["oak"], "root")
    crossbar(b, M["wood"], 0.285, 0.094, 0.014, 0.022, ends=0.85, sub=1)
    wrap(b, M["cord"], 0.02, 0.07, 0.0195, 5)
    wrap(b, M["cord"], 0.20, 0.26, 0.0195, 6)


def build_rusty_greatsword(b, M):
    """Its point broke off at a slant: pitted, chipped, a bent guard, scraps of leather on the grip."""
    rows = [(0.265, 0.034, 0.008), (0.70, 0.031, 0.007), (1.01, 0.028, 0.006)]
    notches = ((0.42, -1, 0.010, 0.016), (0.55, 1, 0.014, 0.020), (0.68, 1, 0.008, 0.012), (0.80, -1, 0.013, 0.018), (0.92, 1, 0.009, 0.014))
    b.add(blade(rows, "flat", notches, slant=0.075), M["rust_blade"], "root")
    pits(b, (M["rust_dark"], M["rust_red"]), rows, 0.30, 0.96, 46, seed=9, size=0.013)
    crossbar(b, M["rust"], 0.262, 0.085, 0.009, 0.013, droop=-0.030)
    b.add(place(box(0.019, 0.011, 0.24), loc=(0, 0, 0.14)), M["rust"], "root")
    grip(b, M["leather"], 0.06, 0.12, 0.0155)
    grip(b, M["leather"], 0.17, 0.25, 0.0155)
    wrap(b, M["leather"], 0.17, 0.25, 0.0165, 5)
    ball(b, M["rust_dark"], 0.024, 0.024, 0.021)


def build_iron_greatsword(b, M):
    """A broad dark bar with a spade's end, a plain square guard and a ball for a counterweight."""
    rows = smooth([(0.27, 0.043, 0.009), (0.70, 0.043, 0.008), (1.02, 0.041, 0.007), (1.11, 0.030, 0.006), (1.15, 0.006, 0.003)])
    b.add(blade(rows, "flat"), M["iron_blade"], "root")
    b.add(place(box(0.190, 0.034, 0.024), loc=(0, 0, 0.27)), M["iron"], "root")
    grip(b, M["leather"], 0.05, 0.26, 0.016)
    wrap(b, M["leather"], 0.055, 0.255, 0.017, 13)
    ball(b, M["iron"], 0.027, 0.028)


def build_steel_greatsword(b, M):
    """The hired men's: a slim bright blade, a very long leather grip, a ring on each arm of the guard, a pear pommel."""
    b.add(blade([(0.30, 0.029, 0.008), (0.80, 0.023, 0.0065), (1.08, 0.015, 0.005), (1.18, 0.001, 0.001)], "flat"), M["bright_blade"], "root")
    fuller(b, M, 0.30, 0.68, 0.006, 0.005, 0.0083, 0.0072)
    crossbar(b, M["steel"], 0.30, 0.120, 0.0075, 0.012, ends=1.3)
    for s in (-1, 1):
        hoop(b, M["steel"], (s * 0.066, 0, 0.333), 0.027, 0.0055)
    grip(b, M["leather"], 0.055, 0.292, 0.0155)
    wrap(b, M["leather"], 0.060, 0.170, 0.0165, 8)
    band(b, M["steel"], 0.178, 0.019, 0.010)
    b.add(spindle([(0.0, 0.010), (0.012, 0.021), (0.030, 0.022), (0.060, 0.014)], n=12), M["steel"], "root")


def build_order_greatsword(b, M):
    """The brothers': a white grip, a black cross on a great silver disc, another on the blade, the guard flared like a cross."""
    b.add(blade([(0.29, 0.036, 0.008), (0.95, 0.029, 0.0065), (1.10, 0.020, 0.005), (1.18, 0.001, 0.001)], "flat"), M["bright_blade"], "root")
    crossbar(b, M["steel"], 0.29, 0.125, 0.0075, 0.012, ends=2.3)
    grip(b, M["white_leather"], 0.085, 0.282, 0.0165)
    for z in (0.088, 0.185, 0.278):
        band(b, M["steel_dark"], z, 0.0195, 0.007)
    disc(b, M["silver"], 0.043, 0.043, 0.012)
    cross(b, M["niello_plain"], 0.043, 0.031, 0.0075, 0.012)
    cross(b, M["niello_plain"], 0.375, 0.019, 0.005, 0.0082)


def build_flame_sword(b, M):
    """The blade waved like a flame above two side lugs, the guard's arms curled down, a red grip."""
    rows = []
    for k in range(73):
        t = k / 72
        rows.append((0.42 + 0.76 * t, 0.030 * (1 - 0.35 * t) * min(1.0, (1 - t) / 0.10 + 0.03), 0.0075 - 0.0035 * t,
                     0.013 * math.sin(2 * math.pi * 6.5 * t) * min(1.0, 6 * t, 5 * (1 - t))))
    b.add(blade(rows, "diamond"), M["bright_blade"], "root")
    b.add(blade([(0.29, 0.020, 0.010), (0.42, 0.022, 0.009)], "flat"), M["steel_dark"], "root")  # the blunt foot of the blade
    for s in (-1, 1):  # the lugs: hooks to catch a blade
        b.add(tube([(V((s * 0.012, 0, 0.395)), 0.013, 0.008), (V((s * 0.038, 0, 0.412)), 0.010, 0.006), (V((s * 0.060, 0, 0.448)), 0.002, 0.002)],
                   sub=3, n=8, ref=FRONT), M["steel"], "root")
        hoop(b, M["steel"], (s * 0.112, 0, 0.262), 0.015, 0.0055)
    crossbar(b, M["steel"], 0.288, 0.105, 0.008, 0.012, droop=-0.014)
    grip(b, M["red_leather"], 0.060, 0.280, 0.016)
    for z in (0.065, 0.170, 0.275):
        band(b, M["brass"], z, 0.019, 0.007)
    b.add(spindle([(0.0, 0.006), (0.014, 0.022), (0.034, 0.026), (0.052, 0.019), (0.064, 0.013)], n=8), M["brass"], "root")


def build_headsman_sword(b, M):
    """No point: a very broad straight blade cut off square, a wide fuller, a short thick guard, a dark grip."""
    fuller(b, M, 0.26, 0.70, 0.014, 0.012, 0.0083, 0.0076)
    b.add(blade([(0.26, 0.050, 0.008), (0.62, 0.050, 0.0075), (1.09, 0.052, 0.0055), (1.10, 0.048, 0.003)], "flat"), M["bright_blade"], "root")
    for x in (-0.024, 0.0, 0.024):  # three holes: they whistle
        b.add(ellipsoid((x, 0, 1.055), (0.0085, 0.0085, 0.0072), n=10, rings=5, axis=FRONT, ref=V((0, 0, 1))), M["niello_plain"], "root")
    crossbar(b, M["brass"], 0.258, 0.080, 0.012, 0.016, ends=1.25)
    grip(b, M["ebony"], 0.060, 0.248, 0.0165)
    wrap(b, M["steel"], 0.068, 0.240, 0.0155, 9)
    b.add(spindle([(0.0, 0.016), (0.010, 0.026), (0.034, 0.028), (0.062, 0.016)], n=6, sub=1), M["brass"], "root")


def build_giants_sword(b, M):
    """Too big for a man: a black blade as broad as a hand with a clipped tip and old notches, horns for a guard, fur on the grip."""
    rows = [(0.32, 0.055, 0.012), (0.42, 0.066, 0.011), (1.05, 0.074, 0.009), (1.18, 0.072, 0.008), (1.34, 0.006, 0.003, -0.062)]
    notches = ((0.62, 1, 0.016, 0.022), (0.78, -1, 0.012, 0.016), (0.95, 1, 0.012, 0.018))
    b.add(blade(rows, "flat", notches), M["giant_blade"], "root")
    crossbar(b, M["bone"], 0.315, 0.130, 0.024, 0.028, ends=0.25, droop=0.060)
    band(b, M["black_iron"], 0.316, 0.036, 0.052)
    grip(b, M["fur_dark"], 0.070, 0.290, 0.021)
    fur(b, M["fur_light"], 0.095, 0.292, 0.024, 110, seed=3)
    fur(b, M["fur_dark"], 0.085, 0.290, 0.024, 90, seed=4)
    ball(b, M["black_iron"], 0.036, 0.040, 0.036)
    for k in range(6):
        a = 2 * math.pi * k / 6
        b.add(ellipsoid((0.036 * math.cos(a), 0.036 * math.sin(a), 0.036), (0.009, 0.009, 0.009), n=8, rings=5), M["iron"], "root")


BUILDERS = {
    "wooden_sword": build_wooden_sword,
    "rusty_sword": build_rusty_sword,
    "iron_sword": build_iron_sword,
    "steel_sword": build_steel_sword,
    "curonian_sword": build_curonian_sword,
    "knights_sword": build_knights_sword,
    "damask_sword": build_damask_sword,
    "dukes_sword": build_dukes_sword,
    "wooden_greatsword": build_wooden_greatsword,
    "rusty_greatsword": build_rusty_greatsword,
    "iron_greatsword": build_iron_greatsword,
    "steel_greatsword": build_steel_greatsword,
    "order_greatsword": build_order_greatsword,
    "flame_sword": build_flame_sword,
    "headsman_sword": build_headsman_sword,
    "giants_sword": build_giants_sword,
}
