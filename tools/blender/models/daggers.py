"""The daggers (plan dagger-types): six beside items.py's bronze dagger (`dagger`). items.py builds, bakes and exports them
(`--only misericord`), tools/weapon_render.py makes the whole range and its pictures.

Built at about the size the paper doll shows (metres; WEAPONS in paper_doll.py), the grip at the bottom, a blade's flat
side to the camera. A short thing: at 64 x 128 pixels the outline tells them apart, so each has its own: a one-edged blade
with its spine to the left, a spike, round plates, a wavy blade.
"""

import importlib
import math

from mathutils import Vector as V

import weapon_parts
from common import ellipsoid, metal
from decor import stripes

importlib.reload(weapon_parts)
from weapon_parts import band, blade, crossbar, ripple, smooth, spindle, wrap  # noqa: E402

COL = {
    "worn_steel": metal((0.46, 0.47, 0.50)),
    "worn_steel_edge": metal((0.80, 0.81, 0.84)),
    "knife_steel": metal((0.56, 0.57, 0.60)),
    "knife_edge": metal((0.86, 0.87, 0.90)),
    "split_wood": (0.36, 0.24, 0.13),
    "split_wood_dark": (0.18, 0.11, 0.05),
    "bone_ring": (0.48, 0.42, 0.30),
}

SPECS = {
    "worn_blade": stripes("u", 1.0, [(1, "worn_steel"), (5, "worn_steel"), (2, "worn_steel_edge")]),
    "knife_blade": stripes("u", 1.0, [(1, "knife_steel"), (5, "knife_steel"), (2, "knife_edge")]),
    "split_wood": stripes("u", 1 / 6, [(5, "split_wood"), (1, "split_wood_dark")], "LINEAR"),
    "split_wood_dark": ("solid", "split_wood_dark"),
    "bone_rings": stripes("v", 0.016, [(5, "bone"), (1, "bone_ring")]),
}


def one_edged(rows, spine=None):
    """A knife's blade rows from (z, edge's x, half thickness), its back straight at x = spine; or from (z, back's x, edge's x,
    half thickness) when the back bends (a clipped point)."""
    rows = [(r[0], spine, *r[1:]) if spine is not None else r for r in rows]
    return [(z, (edge - back) / 2, t, (edge + back) / 2) for z, back, edge, t in rows]


def groove(b, M, spine, z0, z1, w, y):
    """A groove along the spine, painted on both faces."""
    b.add(blade([(z0, w, y, spine + w + 0.003), (z1 - 0.03, w, y, spine + w + 0.003), (z1, 0.0008, y, spine + 0.004)], "blunt"),
          M["groove"], "root")


def tilted_disc(b, mat, z, r, half, lean=0.6):
    """A round plate across the blade, leant towards the camera so it shows round."""
    axis = V((0, -math.sin(lean), math.cos(lean)))
    b.add(ellipsoid((0, 0, z), (r, r, half), n=20, rings=4, axis=axis, ref=V((1, 0, 0))), mat, "root")


# ---------------------------------------------------------------- the daggers


def build_kitchen_knife(b, M):
    """From the table: a thin blade worn hollow by the whetstone, a wooden handle split and bound again with cord."""
    rows = one_edged([(0.105, 0.012, 0.0017), (0.14, 0.009, 0.0016), (0.18, 0.0045, 0.0014), (0.22, 0.0055, 0.0013), (0.26, 0.0045, 0.0012),
                   (0.29, -0.002, 0.0010), (0.30, -0.0075, 0.0008)], -0.009)
    b.add(blade(smooth(rows), "flat"), M["worn_blade"], "root")
    b.add(spindle([(0.0, 0.010, 0.007), (0.05, 0.012, 0.008), (0.105, 0.011, 0.0075)], n=10), M["split_wood"], "root")
    b.add(spindle([(0.012, 0.0003, 0.0085), (0.07, 0.0003, 0.0088)], n=4), M["split_wood_dark"], "root")
    for z0, z1 in ((0.02, 0.035), (0.075, 0.092)):
        wrap(b, M["cord"], z0, z1, 0.012, 3)
    for z in (0.05, 0.088):
        for s in (-1, 1):
            b.add(ellipsoid((0, s * 0.0078, z), (0.0022, 0.0022, 0.0012), n=8, rings=3, axis=V((0, s, 0)), ref=V((0, 0, 1))), M["steel"], "root")


def build_hunting_knife(b, M):
    """A hunter's: a broad one-edged blade with a belly and a groove along the spine, a small iron bar, a horn grip."""
    spine = -0.014
    rows = one_edged([(0.12, 0.018, 0.0030), (0.20, 0.021, 0.0028), (0.26, 0.019, 0.0025), (0.295, 0.008, 0.0020), (0.315, -0.004, 0.0012),
                   (0.322, -0.009, 0.0008)], spine)
    b.add(blade(smooth(rows), "flat"), M["knife_blade"], "root")
    groove(b, M, spine, 0.13, 0.27, 0.003, 0.0031)
    crossbar(b, M["iron"], 0.117, 0.024, 0.005, 0.008, ends=1.3)
    b.add(spindle([(0.0, 0.013, 0.010), (0.025, 0.015, 0.011), (0.075, 0.0125, 0.0095), (0.112, 0.0135, 0.010)], n=12), M["horn"], "root")
    band(b, M["iron"], 0.006, 0.0135, 0.008)


def build_long_knife(b, M):
    """The raftsmen's: a long straight one-edged blade with a clipped point, a short bar, a bone grip cut with rings."""
    spine = -0.016
    rows = [(0.15, spine, 0.018, 0.0040), (0.40, spine, 0.016, 0.0036), (0.43, -0.009, 0.0155, 0.0030), (0.46, -0.001, 0.013, 0.0022),
            (0.485, 0.006, 0.0085, 0.0012), (0.495, 0.0075, 0.0080, 0.0008)]
    b.add(blade(one_edged(rows), "flat"), M["bright_blade"], "root")
    groove(b, M, spine, 0.16, 0.37, 0.0025, 0.0041)
    crossbar(b, M["iron"], 0.146, 0.030, 0.006, 0.010, ends=1.2)
    b.add(spindle([(0.012, 0.014, 0.011), (0.07, 0.0155, 0.012), (0.14, 0.0135, 0.010)], n=12), M["bone_rings"], "root")
    b.add(ellipsoid((0, 0, 0.012), (0.017, 0.013, 0.013), n=12, rings=5), M["iron"], "root")


def build_misericord(b, M):
    """A knight's mercy: a slim spike of three edges, a small round guard, an octagonal grip in steel wire, a pear of a pommel."""
    b.add(spindle([(0.125, 0.0125), (0.20, 0.0105), (0.29, 0.0072), (0.34, 0.0035), (0.37, 0.0006)], n=3, sub=2, ref=V((1, 0, 0))),
          M["bright"], "root")
    b.add(spindle([(0.112, 0.015), (0.128, 0.011)], n=8, sub=1), M["steel"], "root")
    b.add(ellipsoid((0, 0, 0.108), (0.026, 0.026, 0.0045), n=18, rings=4, axis=V((0, -0.6, 0.8)), ref=V((1, 0, 0))), M["steel"], "root")
    b.add(spindle([(0.03, 0.0115), (0.07, 0.0128), (0.104, 0.0115)], n=8), M["ebony"], "root")
    wrap(b, M["steel"], 0.036, 0.1, 0.012, 7, n=4)
    b.add(spindle([(0.0, 0.004), (0.006, 0.012), (0.017, 0.0155), (0.027, 0.012), (0.033, 0.009)], n=10), M["steel"], "root")


def build_rondel_dagger(b, M):
    """Round plates above and below the hand, a stiff bright blade of a diamond section."""
    rows = [(0.115, 0.016, 0.0065), (0.27, 0.0115, 0.0055), (0.33, 0.0065, 0.004), (0.365, 0.0008, 0.0008)]
    b.add(blade(rows, "diamond"), M["bright_blade"], "root")
    for z, r in ((0.106, 0.036), (0.012, 0.032)):
        tilted_disc(b, M["steel"], z, r, 0.007, 0.9)
        tilted_disc(b, M["steel_dark"], z, r * 0.5, 0.0075, 0.9)
    b.add(spindle([(0.02, 0.0115), (0.06, 0.0135), (0.098, 0.0115)], n=12), M["red_leather"], "root")
    wrap(b, M["steel"], 0.025, 0.093, 0.013, 5, n=4)


def build_damask_dagger(b, M):
    """From the far south: waves in a broad leaf of a blade, a silver hilt with arms bent towards the blade, a garnet."""
    rows = smooth([(0.115, 0.017, 0.0055), (0.17, 0.020, 0.005), (0.24, 0.018, 0.0045), (0.30, 0.010, 0.0035), (0.345, 0.0008, 0.0008)])
    b.add(ripple(blade(rows, "diamond", fine=6), 0.007, 1.5), M["damask"], "root")
    crossbar(b, M["silver"], 0.11, 0.038, 0.0055, 0.009, ends=0.8, droop=0.022)
    for s in (-1, 1):
        b.add(ellipsoid((s * 0.038, 0, 0.133), (0.006, 0.006, 0.006), n=10, rings=6), M["silver"], "root")
    b.add(spindle([(0.03, 0.0105), (0.065, 0.0125), (0.104, 0.0105)], n=12), M["ebony"], "root")
    for z in (0.04, 0.065, 0.09):
        band(b, M["silver"], z, 0.013, 0.005)
    b.add(spindle([(0.0, 0.004), (0.008, 0.014), (0.022, 0.016), (0.03, 0.011)], n=12), M["silver"], "root")
    for s in (-1, 1):
        b.add(ellipsoid((0, s * 0.012, 0.015), (0.0075, 0.0075, 0.004), n=12, rings=5, axis=V((0, s, 0)), ref=V((0, 0, 1))), M["gem"], "root")
        b.add(ellipsoid((-0.002, s * 0.0155, 0.018), (0.002, 0.0025, 0.001), n=6, rings=3, axis=V((0, s, 0)), ref=V((0, 0, 1))), M["glint"], "root")


BUILDERS = {
    "kitchen_knife": build_kitchen_knife,
    "hunting_knife": build_hunting_knife,
    "long_knife": build_long_knife,
    "misericord": build_misericord,
    "rondel_dagger": build_rondel_dagger,
    "damask_dagger": build_damask_dagger,
}
