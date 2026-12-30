"""The maces (plan mace-types): seven beside items.py's club and stone-headed mace (the crude mace's model). items.py builds,
bakes and exports them (`--only flail`), tools/weapon_render.py makes the whole range and its pictures.

Built at about the size the paper doll shows (metres; WEAPONS in paper_doll.py), the grip at the bottom. Each head has an
outline of its own: a ball, a hammer's face and spike, a ball hanging on a chain, spikes, flanges. The hammer and the flail
reach out to one side, so their pictures are two cells wide.
"""

import importlib
import math

from mathutils import Vector as V

import weapon_parts
from common import cone, ellipsoid, metal, transform, tube
from decor import box, place, prism

importlib.reload(weapon_parts)
from weapon_parts import FRONT, band, spindle, wrap  # noqa: E402

COL = {
    "dark_iron": metal((0.20, 0.20, 0.22)),
    "worn_iron": metal((0.42, 0.43, 0.46)),
    "flange": metal((0.70, 0.72, 0.76), 0.45),  # half a metal: a flat plate face on would mirror the dark room
}

SPECS = {
    "dark_iron": ("solid", "dark_iron"),
    "worn_iron": ("solid", "worn_iron"),
    "flange": ("solid", "flange"),
}


def shaft(b, mat, z0, z1, r0, r1=None):
    b.add(spindle([(z0, r0), (z1, r1 or r0)], n=12, sub=1), mat, "root")


def grip(b, mat, z0, z1, r, turns):
    """A wound grip with a knob below it."""
    wrap(b, mat, z0, z1, r, turns)
    b.add(ellipsoid((0, 0, z0 - 0.006), (r + 0.004, r + 0.004, 0.012), n=12, rings=5), mat, "root")


def flange(b, mat, a, profile, t):
    """A plate standing out from the Z axis at angle a: profile (out from the axis, z), convex; t thick."""
    c, s = math.cos(a), math.sin(a)
    plate = prism(profile, t)  # (out, z) in x-y, the thickness along z
    b.add(transform(plate, lambda v: V((v.x * c - (v.z - t / 2) * s, v.x * s + (v.z - t / 2) * c, v.y))), mat, "root")


def spikes(b, mat, centre, r, rings, length, base):
    """Pyramid spikes all round a ball: (z offset from the centre, count) a ring, staggered."""
    c = V(centre)
    for i, (dz, count) in enumerate(rings):
        ring = math.sqrt(max(r * r - dz * dz, 0.0))
        for j in range(count):
            a = 2 * math.pi * (j + 0.5 * (i % 2)) / count
            d = V((ring * math.cos(a), ring * math.sin(a), dz)).normalized()
            b.add(cone(c + d * (r - 0.004), d, length, base, n=4), mat, "root")


def stone(b, mat, centre, r, depth):
    """A garnet with a glint, domed out along the head's surface at `centre` (r from the axis)."""
    c = V(centre)
    nrm = V((c.x, c.y, 0)).normalized()
    up = V((0, 0, 1))
    b.add(ellipsoid(c, (r, r * 1.2, depth), n=10, rings=4, axis=nrm, ref=up), mat["gem"], "root")
    g = c + nrm * depth * 0.8 + up * r * 0.4
    b.add(ellipsoid(g, (r * 0.25, r * 0.3, r * 0.12), n=6, rings=3, axis=nrm, ref=up), mat["glint"], "root")


def link(b, mat, a, z, turned):
    """A chain's link: an oval ring along a-z, its plane turned to the camera or across it."""
    a, z = V(a), V(z)
    along = (z - a).normalized()
    side = FRONT if turned else along.cross(FRONT).normalized()
    mid, half = (a + z) / 2, (z - a).length / 2 + 0.004
    keys = [(mid + along * half * math.cos(2 * math.pi * k / 12) + side * 0.0085 * math.sin(2 * math.pi * k / 12), 0.0028, 0.0028) for k in range(12)]
    b.add(tube(keys, sub=1, n=6, ref=along.cross(side).normalized(), closed=True), mat, "root")


# ---------------------------------------------------------------- the maces


def build_iron_mace(b, M):
    """A smith's plain work: a round iron head with a ring round its middle and a knob on top, on an ash shaft."""
    shaft(b, M["ash"], 0.0, 0.47, 0.0155, 0.014)
    grip(b, M["leather"], 0.02, 0.17, 0.0165, 9)
    band(b, M["iron"], 0.44, 0.019, 0.04)
    b.add(ellipsoid((0, 0, 0.51), (0.05, 0.05, 0.052), n=16, rings=8), M["iron"], "root")
    band(b, M["worn_iron"], 0.51, 0.0515, 0.012, n=16)
    b.add(ellipsoid((0, 0, 0.564), (0.012, 0.012, 0.011), n=10, rings=5), M["worn_iron"], "root")


def build_war_hammer(b, M):
    """A square face on one side, a long back spike on the other, a short spike on top, iron langets down the shaft."""
    shaft(b, M["ash"], 0.0, 0.56, 0.015)
    grip(b, M["leather"], 0.02, 0.17, 0.016, 9)
    for s in (-1, 1):
        b.add(place(box(0.011, 0.003, 0.17), loc=(0, s * 0.0155, 0.445)), M["dark_iron"], "root")
        for z in (0.39, 0.47):
            b.add(ellipsoid((0, s * 0.0175, z), (0.003, 0.002, 0.003), n=6, rings=3, axis=V((0, s, 0)), ref=V((0, 0, 1))), M["worn_iron"], "root")
    b.add(place(box(0.044, 0.040, 0.080), loc=(0, 0, 0.54)), M["iron"], "root")
    b.add(place(box(0.060, 0.034, 0.040), loc=(0.050, 0, 0.54)), M["iron"], "root")
    b.add(place(box(0.026, 0.056, 0.064), loc=(0.090, 0, 0.54)), M["iron"], "root")
    b.add(place(box(0.004, 0.054, 0.062), loc=(0.1035, 0, 0.54)), M["worn_iron"], "root")  # the face, bright from blows
    b.add(cone(V((-0.02, 0, 0.545)), V((-1, 0, -0.32)), 0.12, 0.02, n=4), M["iron"], "root")
    b.add(cone(V((0, 0, 0.578)), V((0, 0, 1)), 0.045, 0.012, n=4), M["iron"], "root")


def build_flail(b, M):
    """A banded handle, a ring on its top, a short chain hanging over to one side and an iron ball on it (still: no motion)."""
    shaft(b, M["wood"], 0.0, 0.40, 0.0175, 0.016)
    grip(b, M["leather"], 0.04, 0.16, 0.0185, 7)
    for z in (0.03, 0.175, 0.29, 0.385):
        band(b, M["dark_iron"], z, 0.0195, 0.012)
    b.add(spindle([(0.39, 0.017), (0.415, 0.011), (0.425, 0.006)], n=10), M["dark_iron"], "root")
    path = [V((0, 0, 0.43)), V((0.026, 0, 0.462)), V((0.062, 0, 0.476)), V((0.096, 0, 0.462)), V((0.118, 0, 0.432)), V((0.128, 0, 0.398)),
            V((0.132, 0, 0.364))]
    for k, (a, z) in enumerate(zip(path, path[1:])):
        link(b, M["worn_iron"], a, z, k % 2 == 0)
    b.add(ellipsoid((0.133, 0, 0.315), (0.044, 0.044, 0.044), n=16, rings=8), M["iron"], "root")
    b.add(ellipsoid((0.133, 0, 0.356), (0.012, 0.012, 0.008), n=10, rings=4), M["dark_iron"], "root")  # the eye the chain hangs on
    spikes(b, M["dark_iron"], (0.133, 0, 0.315), 0.044, [(-0.022, 5), (0.012, 6)], 0.018, 0.009)


def build_morning_star(b, M):
    """A ball set all round with long spikes, fixed on a stout shaft with a spike on top."""
    shaft(b, M["ash"], 0.0, 0.47, 0.017)
    grip(b, M["leather"], 0.02, 0.17, 0.0185, 9)
    band(b, M["dark_iron"], 0.44, 0.021, 0.045)
    centre = (0, 0, 0.51)
    b.add(ellipsoid(centre, (0.042, 0.042, 0.044), n=16, rings=8), M["iron"], "root")
    spikes(b, M["worn_iron"], centre, 0.043, [(-0.026, 6), (0.0, 8), (0.026, 6)], 0.036, 0.009)
    b.add(cone(V((0, 0, 0.548)), V((0, 0, 1)), 0.045, 0.011, n=4), M["worn_iron"], "root")


def build_buzdygan(b, M):
    """The steppe's: six steel flanges round the top of a steel shaft, a finial, a corded grip."""
    shaft(b, M["steel"], 0.0, 0.49, 0.0135, 0.0125)
    grip(b, M["red_leather"], 0.02, 0.18, 0.0145, 3)
    wrap(b, M["cord"], 0.03, 0.17, 0.016, 10)
    band(b, M["steel_dark"], 0.19, 0.016, 0.012)
    band(b, M["steel_dark"], 0.455, 0.017, 0.012)
    for k in range(6):
        flange(b, M["flange"], math.pi * k / 3, [(0.010, 0.462), (0.034, 0.48), (0.046, 0.515), (0.040, 0.548), (0.010, 0.566)], 0.0045)
    b.add(ellipsoid((0, 0, 0.574), (0.014, 0.014, 0.012), n=12, rings=5), M["steel"], "root")
    b.add(cone(V((0, 0, 0.582)), V((0, 0, 1)), 0.02, 0.006, n=8), M["steel"], "root")


def build_knights_mace(b, M):
    """Long pointed flanges, each pierced with a cross, a spike on top, a steel disc to guard the hand above a red grip."""
    shaft(b, M["steel"], 0.0, 0.52, 0.0135, 0.0125)
    grip(b, M["red_leather"], 0.025, 0.155, 0.015, 7)
    b.add(ellipsoid((0, 0, 0.012), (0.022, 0.022, 0.016), n=12, rings=6), M["steel"], "root")
    b.add(ellipsoid((0, 0, 0.172), (0.038, 0.038, 0.006), n=16, rings=4), M["steel"], "root")
    band(b, M["steel_dark"], 0.375, 0.017, 0.02)
    profile = [(0.010, 0.385), (0.026, 0.42), (0.048, 0.53), (0.046, 0.575), (0.010, 0.605)]
    for k in range(6):
        flange(b, M["flange"], math.pi * k / 3, profile, 0.004)
    for s in (-1, 1):  # the crosses on the two flanges facing the camera
        for x in (-0.031, 0.031):
            for w, h in ((0.0035, 0.016), (0.011, 0.0035)):
                b.add(place(box(2 * w, 0.0012, 2 * h), loc=(x, s * 0.0026, 0.515)), M["niello_plain"], "root")
    b.add(cone(V((0, 0, 0.6)), V((0, 0, 1)), 0.05, 0.01, n=4), M["steel"], "root")


def build_bulava(b, M):
    """The hetman's: a gilded pear of a head set with garnets, a gold finial with one more, an ebony shaft in silver bands."""
    shaft(b, M["ebony"], 0.0, 0.47, 0.0145, 0.013)
    for z in (0.02, 0.10, 0.18, 0.26, 0.34, 0.42):
        band(b, M["silver"], z, 0.0165, 0.012)
    b.add(spindle([(0.44, 0.016), (0.455, 0.021), (0.465, 0.018)], n=14), M["gold"], "root")
    head = transform(ellipsoid((0, 0, 0.51), (0.044, 0.044, 0.05), n=18, rings=9), lambda v: V((v.x * (1 + 3 * (v.z - 0.47) * 0.6), v.y * (1 + 3 * (v.z - 0.47) * 0.6), v.z)))
    b.add(head, M["gold"], "root")
    for i, (z, count, r) in enumerate(((0.506, 8, 0.0075), (0.537, 6, 0.0058))):
        for j in range(count):
            a = 2 * math.pi * (j + 0.5 * i) / count - math.pi / 2
            ring = 0.0475 if i == 0 else 0.041
            stone(b, M, (ring * math.cos(a), ring * math.sin(a), z), r * 1.3, 0.005)
    b.add(spindle([(0.556, 0.012), (0.568, 0.008), (0.58, 0.004)], n=10), M["gold"], "root")
    b.add(ellipsoid((0, 0, 0.586), (0.0055, 0.0055, 0.0065), n=10, rings=5), M["gem"], "root")


BUILDERS = {
    "iron_mace": build_iron_mace,
    "war_hammer": build_war_hammer,
    "flail": build_flail,
    "morning_star": build_morning_star,
    "buzdygan": build_buzdygan,
    "knights_mace": build_knights_mace,
    "bulava": build_bulava,
}
