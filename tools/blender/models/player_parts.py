"""Body parts for the player characters' looks on the shared rig (plan character-select, humanoid_player.py).

Every part sits on the shared joints (`humanoid_player.joints`), so a look made of them fits every clip. The fists
stay where the archeologist's are: the engine draws the weapon there (Player::findFists). A look scales the trunk and
limbs a little (sturdier, lighter), never the joints. Head parts are modelled HEAD_DZ higher up, like
archeologist.build_head (the build moves them down); headwear (`hat` callables) in final coordinates around HAT_PIVOT.
"""

import importlib
import math
import os
import sys

from mathutils import Vector as V

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import common  # noqa: E402

importlib.reload(common)
from common import chain_weights, ellipsoid, loft, smoothstep, tube  # noqa: E402
from humanoid_player import TORSO_CHAIN, joints, side_name  # noqa: E402

FWD = V((0, 1, 0))
UP = V((0, 0, 1))

# The archeologist's torso sections (z, rx, ry, y), the base every look scales.
TORSO = [(0.86, 0.13, 0.095, 0.0), (0.93, 0.162, 0.115, 0.0), (1.03, 0.158, 0.112, 0.0), (1.13, 0.162, 0.116, 0.005), (1.23, 0.176, 0.122, 0.01),
         (1.33, 0.19, 0.126, 0.01), (1.41, 0.196, 0.116, 0.0), (1.46, 0.15, 0.09, -0.005), (1.49, 0.07, 0.06, 0.0)]


def torso_sections(sx=1.0, sy=1.0, chest=1.0):
    """TORSO scaled: sx wide, sy deep, chest the extra width of the shoulders and chest (above z 1.2)."""
    out = []
    for z, rx, ry, y in TORSO:
        k = 1.0 + (chest - 1.0) * smoothstep(1.1, 1.35, z)
        out.append((z, rx * sx * k, ry * sy * (1 + (k - 1) * 0.5), y))
    return out


def torso_at(sections, z):
    for (z0, *a), (z1, *b) in zip(sections, sections[1:]):
        if z <= z1:
            t = smoothstep(z0, z1, z) if z > z0 else 0.0
            return [x + (y - x) * t for x, y in zip(a, b)]
    return sections[-1][1:]


def torso_weights():
    return chain_weights(*TORSO_CHAIN, 0.06)


def torso(b, mat, sections, grow=0.0):
    """The trunk from the hips to the neck; grow pads it outwards (a layer worn over it)."""
    def shape(th, a):
        front = max(0.0, math.sin(th))
        return 1.0 + 0.05 * a * front ** 2 - 0.02 * a * max(0.0, -math.sin(th))

    keys = [((0, y, z), rx + grow, ry + grow, 1.0 if 1.2 < z < 1.42 else 0.0) for z, rx, ry, y in sections]
    b.add(tube(keys, sub=2, n=20, ref=FWD, shape=shape, caps=(True, True), bulge=(0.02, 0.02)), mat, torso_weights())


def skirt_weights(top, bottom, follow=0.85):
    """A skirt or robe over the hips: the pelvis at the top, towards the bottom it follows the thigh on its side, and
    both thighs half and half in the middle, front and back (so it parts round the legs instead of being pierced)."""
    def w(co):
        t = follow * smoothstep(top, bottom, co.z)
        side = min(max(co.x / 0.11, -1.0), 1.0)
        r = 0.5 + 0.5 * side
        return {"pelvis": 1 - t, "thigh.R": t * r, "thigh.L": t * (1 - r)}

    return w


def skirt(b, mat, rows, top, bottom, follow=0.85, n=20, caps=(False, False)):
    """rows: (z, rx, ry, y) from the top down."""
    keys = [((0, y, z), rx, ry) for z, rx, ry, y in rows]
    b.add(tube(keys, sub=2, n=n, ref=FWD, caps=caps), mat, skirt_weights(top, bottom, follow))


def neck(b, M_skin, collar=None, collar_mat=None):
    b.add(tube([((0, 0.0, 1.44), 0.064, 0.06), ((0, 0.005, 1.51), 0.058, 0.057), ((0, 0.015, 1.575), 0.054, 0.055)], sub=2, n=12, ref=FWD, caps=(False, False)),
          M_skin, chain_weights([(0, 0, 1.4), (0, 0, 1.47), (0, 0.01, 1.56), (0, 0, 1.83)], ["chest", "neck", "head"], 0.05))
    if collar_mat:
        r = collar or 1.0
        b.add(tube([((0, 0.0, 1.46), 0.07 * r, 0.065 * r), ((0, 0.005, 1.5), 0.066 * r, 0.063 * r)], sub=1, n=12, ref=FWD, caps=(False, False)), collar_mat, "neck")


def legs(b, mat, s, top=0.98, bottom=0.40, sx=1.0):
    """A trouser leg from the hip to `bottom`."""
    j = joints(s)
    x = lambda v: V((v[0] * s, v[1], v[2]))  # noqa: E731
    rows = [(0.98, 0.09, 0.0, 0.075), (0.88, 0.098, 0.004, 0.082), (0.72, 0.098, 0.01, 0.07), (0.56, 0.097, 0.012, 0.058),
            (0.48, 0.097, 0.008, 0.056), (0.40, 0.097, -0.002, 0.055), (0.30, 0.097, -0.006, 0.05), (0.20, 0.097, -0.01, 0.046),
            (0.12, 0.097, -0.012, 0.044)]
    keys = [(x((xx, y, z)), r * sx, r * sx * 1.03) for z, xx, y, r in rows if bottom - 1e-6 <= z <= top + 1e-6]
    b.add(tube(keys, sub=2, n=12, ref=FWD, caps=(False, False)), mat,
          chain_weights([x((0.10, 0, 1.08)), j["hip"], j["knee"], j["ankle"]], ["pelvis", side_name("thigh", s), side_name("shin", s)], 0.06))


def shin_wrap(b, mat, s, top=0.40, bottom=0.12, r=0.052, bands=0):
    """A wrapped or booted shin (puttees, a boot shaft) on the shin bone."""
    x = lambda v: V((v[0] * s, v[1], v[2]))  # noqa: E731
    keys = [(x((0.097, -0.002 - 0.01 * (top - z) / max(top - bottom, 0.01), z)), r * (0.88 + 0.12 * (z - bottom) / max(top - bottom, 0.01)),
             r * (0.92 + 0.12 * (z - bottom) / max(top - bottom, 0.01))) for z in (top, (top + bottom) / 2, bottom)]
    b.add(tube(keys, sub=2, n=12, ref=FWD, caps=(False, False)), mat, side_name("shin", s))
    for k in range(bands):
        z = bottom + (top - bottom) * (k + 0.5) / bands
        b.add(tube([(x((0.097, -0.006, z - 0.006)), r + 0.003, r + 0.004), (x((0.097, -0.006, z + 0.006)), r + 0.003, r + 0.004)], sub=1, n=12,
                   caps=(False, False)), mat, side_name("shin", s))


def foot(b, upper, sole, s, low=False):
    """A shoe on the foot bone: the archeologist's boot foot; low: a slipper or sandal (flatter)."""
    j = joints(s)
    x = lambda v: V((v[0] * s, v[1], v[2]))  # noqa: E731
    k = 0.8 if low else 1.0

    def sole_shape(th, a):
        return 0.8 if math.sin(th) < 0 else 1.0

    w = chain_weights([x((0.10, -0.012, 0.2)), j["ankle"], j["toe"]], [side_name("shin", s), side_name("foot", s)], 0.03)
    f = [(x((0.097, -0.075, 0.05)), 0.036, 0.04 * k), (x((0.097, -0.045, 0.065)), 0.046, 0.058 * k), (x((0.098, 0.03, 0.05)), 0.05, 0.045 * k),
         (x((0.1, 0.11, 0.036)), 0.05, 0.032 * k), (x((0.102, 0.17, 0.03)), 0.042, 0.026 * k)]
    b.add(tube(f, sub=2, n=10, ref=UP, shape=sole_shape, bulge=(0.012, 0.014)), upper, w)
    b.add(tube([(x((0.097, -0.085, 0.012)), 0.04, 0.012), (x((0.098, 0.04, 0.012)), 0.053, 0.012), (x((0.102, 0.185, 0.014)), 0.043, 0.012)],
               sub=2, n=10, ref=UP, bulge=(0.01, 0.01)), sole, w)


def arm(b, sleeve, s, sx=1.0, bottom=0.925):
    """A sleeved arm from the shoulder to `bottom` (the wrist by default)."""
    j = joints(s)
    x = lambda v: V((v[0] * s, v[1], v[2]))  # noqa: E731
    rows = [((0.13, 0.0, 1.45), 0.062, 0.064), ((0.19, -0.01, 1.43), 0.07, 0.07), ((0.215, -0.02, 1.32), 0.058, 0.06),
            ((0.232, -0.028, 1.22), 0.052, 0.054), ((0.237, -0.03, 1.15), 0.048, 0.05), ((0.247, -0.022, 1.06), 0.048, 0.048),
            ((0.256, -0.014, 0.96), 0.04, 0.04), ((0.26, -0.01, 0.925), 0.038, 0.038)]
    keys = [(x(p), rx * sx, ry * sx) for p, rx, ry in rows if p[2] >= bottom - 1e-6]
    b.add(tube(keys, sub=2, n=12, ref=FWD, caps=(True, False)), sleeve,
          chain_weights([x((0.12, 0, 1.44)), j["shoulder"], j["elbow"], j["wrist"], j["hand_end"]],
                        ["chest", side_name("upperarm", s), side_name("forearm", s), side_name("hand", s)], 0.05))


def forearm_band(b, mat, s, top, bottom, r0, r1):
    """A cuff or bracer round the forearm between two heights."""
    x = lambda v: V((v[0] * s, v[1], v[2]))  # noqa: E731

    def at(z):
        t = (1.15 - z) / (1.15 - 0.925)
        return x((0.237 + (0.26 - 0.237) * t, -0.03 + 0.02 * t, z))

    b.add(tube([(at(top), r0, r0), (at((top + bottom) / 2), (r0 + r1) / 2, (r0 + r1) / 2), (at(bottom), r1, r1)], sub=1, n=12, caps=(False, False)),
          mat, side_name("forearm", s))


def fist(b, M_skin, s):
    """The archeologist's fist and thumb: the weapon is drawn there."""
    j = joints(s)
    w, e = j["wrist"], j["hand_end"]
    d = (e - w).normalized()
    f = [(w - d * 0.02, 0.026, 0.03), (w + d * 0.025, 0.032, 0.043), (w + d * 0.06, 0.036, 0.05), (w + d * 0.09, 0.034, 0.046), (w + d * 0.108, 0.022, 0.03)]
    b.add(tube(f, sub=2, n=10, ref=FWD, bulge=(0, 0.006)), M_skin, side_name("hand", s))
    th = [(w + d * 0.03 + V((0, 0.032, 0)), 0.014, 0.014), (w + d * 0.06 + V((-0.004 * s, 0.047, 0)), 0.012, 0.012), (w + d * 0.08 + V((-0.008 * s, 0.049, 0)), 0.01, 0.01)]
    b.add(tube(th, sub=1, n=8, ref=V((1, 0, 0)), bulge=(0.004, 0.006)), M_skin, side_name("hand", s))


def strap(b, mat, sections, z0, amp, grow=0.014, width=0.024, tilt=1.0):
    """A strap in a tilted loop round the torso: over the right shoulder (tilt 1) or the left (-1) to the other hip."""
    path = []
    for i in range(36):
        phi = 2 * math.pi * i / 36
        z = z0 + amp * math.cos(phi) * tilt
        rx, ry, y = torso_at(sections, z)
        path.append(V(((rx + grow) * math.cos(phi), y + (ry + grow + 0.002) * math.sin(phi), z)))

    b.add(loft(path, [(width, 0.004)] * 36, n=6, ref=lambda i: V((path[i].x, path[i].y, 0)).normalized(), closed=True), mat, torso_weights())


def belt(b, mat, sections, z, h=0.03, grow=0.012, buckle=None, n=20):
    rx, ry, y = torso_at(sections, z)
    b.add(tube([((0, y, z - h / 2), rx + grow, ry + grow), ((0, y, z + h / 2), rx + grow, ry + grow)], sub=1, n=n, ref=FWD, caps=(False, False)), mat, "pelvis")
    if buckle:
        b.add(ellipsoid(V((0, y + ry + grow + 0.004, z)), (0.024, 0.006, h * 0.6), n=10, rings=4, axis=FWD, ref=UP), buckle, "pelvis")


def bag(b, M_bag, M_flap, M_buckle, c, size=(0.035, 0.1, 0.1)):
    """A flat, rounded bag on the hip (centre c, half sizes x, y, z), flap and buckle on the outside (-X side)."""
    def boxy(th):
        co, si = abs(math.cos(th)), abs(math.sin(th))
        return 1.0 / (co ** 4 + si ** 4) ** 0.25

    hx, hy, hz = size
    side = -1 if c.x < 0 else 1
    path = [V((c.x, c.y + y, c.z)) for y in (-hy - 0.01, -hy, hy, hy + 0.01)]
    b.add(loft(path, [(hx * k, hz * k, boxy) for k in (0.75, 1.0, 1.0, 0.75)], n=16, ref=UP, bulge=(0.004, 0.004)), M_bag, "pelvis")
    flap = [V((c.x + side * (hx + 0.003), c.y + y, c.z + hz * 0.5)) for y in (-hy + 0.005, 0.0, hy - 0.005)]
    b.add(loft(flap, [(0.006, hz * 0.55)] * 3, n=8, ref=UP), M_flap, "pelvis")
    if M_buckle:
        b.add(ellipsoid(V((c.x + side * (hx + 0.011), c.y, c.z + hz * 0.1)), (0.006, 0.018, 0.014), n=8, rings=4, axis=V((1, 0, 0)), ref=UP), M_buckle, "pelvis")


# ---------------------------------------------------------------- head (modelled HEAD_DZ higher up)

HEAD_ROWS = [((0, 0.04, 1.615), 0.022, 0.022), ((0, 0.035, 1.628), 0.05, 0.052), ((0, 0.02, 1.655), 0.07, 0.082), ((0, 0.01, 1.695), 0.08, 0.097),
             ((0, 0.0, 1.745), 0.086, 0.104), ((0, -0.005, 1.795), 0.087, 0.104), ((0, -0.01, 1.84), 0.075, 0.09), ((0, -0.01, 1.872), 0.045, 0.056),
             ((0, -0.01, 1.884), 0.012, 0.012)]


def head(b, M, skin, jaw=1.0, nose=1.0, brow="hair", eyes=True, ears=True):
    """The archeologist's head and face; jaw widens the lower face, nose scales the nose."""
    rows = [(p, rx * (jaw if p[2] < 1.72 else 1.0), ry) for p, rx, ry in HEAD_ROWS]
    b.add(tube(rows, sub=2, n=16, ref=FWD, bulge=(0.004, 0.003)), M[skin], "head")
    b.add(tube([((0, 0.098, 1.77), 0.012 * nose, 0.012), ((0, 0.116, 1.74), 0.016 * nose, 0.016 * nose), ((0, 0.12 + 0.01 * (nose - 1), 1.722), 0.018 * nose, 0.014)],
               sub=2, n=8, ref=UP, caps=(False, True), bulge=(0, 0.006)), M[skin], "head")
    b.add(ellipsoid((0, 0.104, 1.68), (0.004, 0.003, 0.02), n=8, rings=3, axis=V((1, 0, 0))), M["black"], "head")
    for s in (1, -1):
        x = lambda v: V((v[0] * s, v[1], v[2]))  # noqa: E731
        if eyes:
            b.add(ellipsoid(x((0.036, 0.096, 1.765)), (0.014, 0.008, 0.009), n=8, rings=4), M["white"], "head")
            b.add(ellipsoid(x((0.036, 0.103, 1.765)), (0.006, 0.004, 0.006), n=6, rings=3), M["black"], "head")
        b.add(tube([(x((0.018, 0.104, 1.787)), 0.006, 0.006), (x((0.04, 0.101, 1.792)), 0.007, 0.007), (x((0.058, 0.09, 1.787)), 0.005, 0.005)],
                   sub=2, n=6, ref=FWD), M[brow], "head")
        if ears:
            b.add(ellipsoid(x((0.088, -0.005, 1.748)), (0.012, 0.024, 0.032), n=8, rings=4), M[skin], "head")


def hair_cap(b, mat, low=1.795, r=(0.093, 0.1, 0.097), back=0.0):
    """Short hair over the crown; back > 0 lets it come lower at the back of the head."""
    b.add(ellipsoid((0, -0.02 - back, low), r, n=16, rings=8), mat, "head")


def moustache(b, mat, droop=0.0, r=1.0):
    for s in (1, -1):
        x = lambda v: V((v[0] * s, v[1], v[2]))  # noqa: E731
        b.add(tube([(x((0.003, 0.118, 1.705)), 0.008 * r, 0.006), (x((0.025, 0.111, 1.698 - droop * 0.3)), 0.01 * r, 0.007),
                    (x((0.044, 0.097, 1.688 - droop)), 0.006 * r, 0.005)], sub=2, n=6, ref=UP), mat, "head")


def beard(b, mat, length=0.05, full=1.0):
    """A beard round the jaw and chin; length below the chin."""
    rows = [((0, 0.02, 1.705), 0.084, 0.088), ((0, 0.03, 1.67), 0.078 * full, 0.08), ((0, 0.04, 1.638), 0.058 * full, 0.068),
            ((0, 0.045, 1.615 - length * 0.5), 0.04 * full, 0.05), ((0, 0.05, 1.61 - length), 0.012, 0.014)]

    def front(th, a):  # the cheeks and chin; pulled in at the back (the neck) and over the mouth's corners
        return 1.0 if math.sin(th) > -0.35 else 0.55

    b.add(tube(rows, sub=2, n=14, ref=FWD, shape=front, caps=(False, True)), mat, "head")


def material_set(prefix, specs, palette):
    return {name: common.make_material(prefix + "_" + name, spec, palette) for name, spec in specs.items()}

