"""Procedural forage plants and the reagents picked from them (plan foraging): nine plants of the forest floor, the
meadow and the village's linden (snowdrop and nightshade: plan alchemy-base, the white and the dark potion's), each a decor model where it grows, and the reagent it gives as an item lying in the
world (its inventory picture: tools/item_pictures.py). flora.py's technique (Builder parts, noise node materials in
object space, albedo x ambient occlusion baked), at the scale of a mushroom.

    MCP:  p = ".../tools/blender/models/forage.py"; g = {"__file__": p, "__name__": "forage"}
          exec(open(p).read(), g); g["build"](bake=False)      # then g["export"](objs)
    CLI:  blender -b --python tools/blender/models/forage.py -- [--export] [--bake] [--only plant_bilberry,bilberry] [--review OUT_DIR]

Blender space: Z up, real metres. No facing: the map's yaw turns the plants, the items lie any way.

The plants (decor, plant_<reagent>, a decor.tsv row each with box none: walked through). The engine draws decor at file
scale, so these are their sizes in the world, a little larger than life so they read from 3 to 6 m away. Origin on the
ground at the middle of the clump; stems and stalks reach SINK below it so nothing floats on a slope.

* plant_chanterelle: six egg-yolk funnels with wavy rims on a low mound of moss and needles, ~0.4 m across, 0.11 m high.
* plant_fly_agaric: three fly agarics on a small mound of needles: an open cap (0.3 m), a smaller one and a domed young
  one; red caps with raised white spots (geometry, not texture: they read from afar), white stems with a skirt and a
  bulb at the foot.
* plant_bilberry: a low shrub, ~0.37 m high and ~0.68 m across: angular green stems fanning out of the ground with a side
  twig each, whorls of oval leaves along them, big blue-black berries under the whorls.
* plant_lingonberry: an evergreen mat, ~0.2 m high and ~0.55 m across: short shoots stacked with whorls of dark leathery
  leaves, clusters of bright red berries at most tips.
* plant_st_johns_wort: an upright clump, ~0.6 m high: green-brown stems with pairs of narrow leaves, each crowned by a
  few five-petalled yellow cups (turned out, so they read from the side too) and a bud.
* plant_wormwood: a silver grey-green clump, ~0.6 m high: a rosette of big feathery whorls (thin lobes) at the foot,
  upright stems with smaller ones up them and nodding yellowish flower beads on their tops.
* plant_linden_blossom: a fallen linden twig on the ground, ~0.6 m long: heart-shaped leaves and blossom clusters, each
  hanging from its long pale bract.
* plant_snowdrop: a clump of snowdrops, ~0.3 m high: pairs of grey-green strap leaves, slender stalks arching over at
  the top, each with a green bead and a nodding white bell of three petals.
* plant_nightshade: a deadly nightshade bush, ~0.65 m high: upright stems with big oval leaves, dull purple bells and
  glossy black berries, each on a green star of a calyx.

The items (media/models/items/<reagent>.md3, plan data-tables; reagents.tsv's model column), real metres like
items.py's (the engine centres each item and scales it to its size), lying on the ground (lowest point z = 0): chanterelle
(three mushrooms, one lying), fly_agaric (one standing, a small one lying), bilberry and lingonberry (a heap of berries
on their leaves), st_johns_wort and wormwood (a bunch of stems tied with twine), linden_blossom (a sprig: a blossom
cluster on its bract and a leaf), snowdrop (a bunch of flowering stalks tied with twine), nightshade (a sprig: three
leaves and black berries). The flat ones lie diagonally in x-y, so the inventory's view from above
(tools/item_pictures.py VIEWS) shows them corner to corner in the cell.

Closed, opaque meshes (thin closed leaves and petals, as flora.py's blades); textures RGB, albedo x ambient occlusion,
no metal. The foliage is whorls (whorl: one flat closed star, 6 triangles a leaf) rather than single blades (16): it
keeps the bushes near 2,000-2,600 triangles. A body of lumpy blobs (flora.py's crowns) was tried for the bushes: at
this size it reads as a mossy rock, so it is not used. The mounds under the mushrooms go below the ground (the
model viewer shows their sides; the terrain hides them).

Review: --review OUT_DIR writes forage_<name>.png (each close, EEVEE on a green ground) and forage_row.png (the plants
in a row from 4 m at eye height); the engine's look: bin/model-viewer media/models/decor/plant_<id>.md3 --shot DIR
--pitch 25 (its light is warm: the silver and yellow read browner there than in the sun).

Files: media/models/decor/plant_<id>.md3, media/textures/decor/plant_<id>.png (512); media/models/items/<id>.md3,
media/textures/items/<id>.png (512).
"""

import importlib
import math
import os
import random
import sys

import bpy
from mathutils import Matrix
from mathutils import Vector as V

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import common  # noqa: E402
import trees  # noqa: E402

importlib.reload(common)
importlib.reload(trees)
from common import REPO, Builder, ellipsoid, transform, tube  # noqa: E402
from trees import colour_ramp, fresh, lumpy, multiply, noise_ramp, normal_z, revolve  # noqa: E402

COLL = "forage_new"
REAGENTS = ["chanterelle", "fly_agaric", "bilberry", "lingonberry", "st_johns_wort", "wormwood", "linden_blossom", "snowdrop",
            "nightshade"]
PLANTS = ["plant_" + r for r in REAGENTS]
MODELS = PLANTS + REAGENTS
TEX_SIZE = 512
SPACING = 1.2  # spread along X in the scene (bake/review only; export is at the origin)
SINK = 0.03  # the plants' stems below the ground

COL = {
    "moss": (0.12, 0.22, 0.04),
    "moss_pale": (0.26, 0.36, 0.08),
    "moss_dark": (0.05, 0.10, 0.02),
    "needle": (0.30, 0.15, 0.05),
    "chanterelle": (0.88, 0.42, 0.015),
    "chanterelle_pale": (0.98, 0.60, 0.06),
    "chanterelle_dark": (0.62, 0.24, 0.01),
    "agaric": (0.66, 0.025, 0.01),
    "agaric_pale": (0.80, 0.07, 0.015),
    "agaric_dark": (0.46, 0.015, 0.008),
    "agaric_white": (0.86, 0.84, 0.74),
    "agaric_white_pale": (0.95, 0.94, 0.86),
    "agaric_white_dark": (0.62, 0.58, 0.46),
    "bilberry_leaf": (0.08, 0.22, 0.03),
    "bilberry_leaf_pale": (0.17, 0.35, 0.05),
    "bilberry_leaf_dark": (0.03, 0.09, 0.012),
    "bilberry_stem": (0.16, 0.30, 0.06),
    "bilberry_stem_pale": (0.24, 0.38, 0.08),
    "bilberry_stem_dark": (0.08, 0.16, 0.03),
    "bilberry": (0.045, 0.055, 0.15),
    "bilberry_pale": (0.16, 0.19, 0.38),
    "bilberry_dark": (0.01, 0.01, 0.035),
    "lingonberry_leaf": (0.035, 0.11, 0.02),
    "lingonberry_leaf_pale": (0.09, 0.22, 0.04),
    "lingonberry_leaf_dark": (0.01, 0.04, 0.008),
    "lingonberry": (0.78, 0.03, 0.03),
    "lingonberry_pale": (0.96, 0.18, 0.10),
    "lingonberry_dark": (0.38, 0.01, 0.01),
    "wort_leaf": (0.10, 0.25, 0.04),
    "wort_leaf_pale": (0.20, 0.38, 0.07),
    "wort_leaf_dark": (0.04, 0.11, 0.015),
    "wort_stem": (0.16, 0.18, 0.05),
    "wort_stem_pale": (0.26, 0.28, 0.08),
    "wort_stem_dark": (0.16, 0.07, 0.03),
    "wort_flower": (0.95, 0.66, 0.02),
    "wort_flower_pale": (1.0, 0.84, 0.14),
    "wort_flower_dark": (0.72, 0.36, 0.0),
    "wormwood": (0.42, 0.52, 0.40),
    "wormwood_pale": (0.64, 0.72, 0.60),
    "wormwood_dark": (0.22, 0.30, 0.20),
    "wormwood_flower": (0.72, 0.62, 0.12),
    "wormwood_flower_pale": (0.78, 0.72, 0.30),
    "wormwood_flower_dark": (0.40, 0.34, 0.08),
    "linden_leaf": (0.14, 0.33, 0.05),
    "linden_leaf_pale": (0.28, 0.46, 0.10),
    "linden_leaf_dark": (0.06, 0.16, 0.02),
    "bract": (0.56, 0.62, 0.22),
    "bract_pale": (0.72, 0.76, 0.34),
    "bract_dark": (0.38, 0.44, 0.12),
    "blossom": (0.86, 0.80, 0.34),
    "blossom_pale": (0.96, 0.92, 0.55),
    "blossom_dark": (0.62, 0.56, 0.16),
    "twig": (0.22, 0.14, 0.08),
    "twig_pale": (0.34, 0.24, 0.14),
    "twig_dark": (0.10, 0.06, 0.03),
    "snowdrop": (0.88, 0.90, 0.86),
    "snowdrop_pale": (0.97, 0.98, 0.95),
    "snowdrop_dark": (0.62, 0.68, 0.60),
    "snowdrop_leaf": (0.20, 0.32, 0.22),
    "snowdrop_leaf_pale": (0.34, 0.46, 0.36),
    "snowdrop_leaf_dark": (0.08, 0.16, 0.09),
    "nightshade_leaf": (0.09, 0.22, 0.04),
    "nightshade_leaf_pale": (0.18, 0.34, 0.07),
    "nightshade_leaf_dark": (0.03, 0.09, 0.015),
    "nightshade": (0.03, 0.025, 0.035),
    "nightshade_pale": (0.20, 0.17, 0.26),
    "nightshade_dark": (0.005, 0.004, 0.008),
    "nightshade_flower": (0.36, 0.13, 0.26),
    "nightshade_flower_pale": (0.50, 0.24, 0.38),
    "nightshade_flower_dark": (0.18, 0.05, 0.10),
    "twine": (0.55, 0.44, 0.26),
    "twine_pale": (0.70, 0.60, 0.40),
    "twine_dark": (0.34, 0.25, 0.12),
}


# ---------------------------------------------------------------- materials (noise in object space: metres)


def tone(name, key, scale=30.0, side=True):
    """The key's colour in blotches of its dark and pale (lumps of about 1 / scale metres); the undersides darker."""
    mat, nt = fresh(name)
    coord = nt.nodes.new("ShaderNodeTexCoord")
    patch = noise_ramp(nt, coord, scale, 3.0, (0.3, 0.0), (0.7, 1.0))
    out = colour_ramp(nt, patch.outputs["Color"], [(0.0, COL[key + "_dark"]), (0.5, COL[key]), (1.0, COL[key + "_pale"])])
    if side:
        out = multiply(nt, out, [colour_ramp(nt, normal_z(nt), [(0.1, (0.55,) * 3), (0.6, (0.9,) * 3), (0.95, (1.05,) * 3)])])
    nt.links.new(out, nt.nodes["Principled BSDF"].inputs["Base Color"])
    return mat


def moss_material():
    """Moss in greens, brown needles showing through in streaks."""
    mat, nt = fresh("forage_moss")
    coord = nt.nodes.new("ShaderNodeTexCoord")
    f = noise_ramp(nt, coord, 40.0, 6.0, (0.0, 0.0), (1.0, 1.0), rough=0.7)
    out = colour_ramp(nt, f.outputs["Color"], [(0.3, COL["needle"]), (0.44, COL["moss_dark"]), (0.56, COL["moss"]), (0.7, COL["moss_pale"])])
    nt.links.new(out, nt.nodes["Principled BSDF"].inputs["Base Color"])
    return mat


def materials():
    return {
        "moss": moss_material(),
        "chanterelle": tone("forage_chanterelle", "chanterelle", 40.0),
        "agaric": tone("forage_agaric", "agaric", 30.0, side=False),
        "agaric_white": tone("forage_agaric_white", "agaric_white", 50.0),
        "bilberry_leaf": tone("forage_bilberry_leaf", "bilberry_leaf", 25.0),
        "bilberry_stem": tone("forage_bilberry_stem", "bilberry_stem", 25.0),
        "bilberry": tone("forage_bilberry", "bilberry", 80.0, side=False),
        "lingonberry_leaf": tone("forage_lingonberry_leaf", "lingonberry_leaf", 60.0),
        "lingonberry": tone("forage_lingonberry", "lingonberry", 80.0, side=False),
        "wort_leaf": tone("forage_wort_leaf", "wort_leaf", 25.0),
        "wort_stem": tone("forage_wort_stem", "wort_stem", 12.0),
        "wort_flower": tone("forage_wort_flower", "wort_flower", 60.0, side=False),
        "wormwood": tone("forage_wormwood", "wormwood", 30.0),
        "wormwood_flower": tone("forage_wormwood_flower", "wormwood_flower", 60.0, side=False),
        "linden_leaf": tone("forage_linden_leaf", "linden_leaf", 20.0),
        "bract": tone("forage_bract", "bract", 30.0),
        "blossom": tone("forage_blossom", "blossom", 60.0, side=False),
        "twig": tone("forage_twig", "twig", 40.0),
        "twine": tone("forage_twine", "twine", 80.0),
        "snowdrop": tone("forage_snowdrop", "snowdrop", 60.0, side=False),
        "snowdrop_leaf": tone("forage_snowdrop_leaf", "snowdrop_leaf", 25.0),
        "nightshade_leaf": tone("forage_nightshade_leaf", "nightshade_leaf", 20.0),
        "nightshade": tone("forage_nightshade", "nightshade", 80.0, side=False),
        "nightshade_flower": tone("forage_nightshade_flower", "nightshade_flower", 60.0, side=False),
    }


# ---------------------------------------------------------------- parts


def turned(geo, m=None, loc=(0, 0, 0), s=1.0):
    """geo scaled by s, turned by the 3x3 matrix m (None: not turned), then moved to loc."""
    loc = V(loc)
    return transform(geo, lambda v: (m @ (v * s) if m else v * s) + loc)


def towards(d):
    """The turn that takes +Z to d."""
    return V((0, 0, 1)).rotation_difference(V(d).normalized()).to_matrix()


def tilt(rnd, deg):
    """A random lean of up to deg degrees off the vertical."""
    a = rnd.uniform(0, 2 * math.pi)
    return Matrix.Rotation(math.radians(rnd.uniform(0, deg)), 3, V((math.cos(a), math.sin(a), 0)))


def out_dir(yaw_deg, up=0.0):
    a = math.radians(yaw_deg)
    return V((math.cos(a), math.sin(a), up)).normalized()


OVAL = [(0.0, 0.08), (0.3, 0.46), (0.7, 0.4), (1.0, 0.02)]
NARROW = [(0.0, 0.1), (0.45, 0.5), (1.0, 0.02)]
STRAP = [(0.0, 0.25), (0.2, 0.5), (0.8, 0.45), (1.0, 0.05)]
HEART = [(-0.07, 0.18), (0.05, 0.46), (0.3, 0.5), (0.62, 0.36), (0.86, 0.14), (1.0, 0.01)]


def leaf(b, mat, base, d, up, length, width, profile=OVAL, bend=0.08, droop=0.0, thick=0.0015, tag="leaf"):
    """A thin closed blade from base along d, its flat side facing up: width along the profile's (t, half-width
    fraction); its midrib arched by bend (of the length) and its tip dropped by droop."""
    d = V(d).normalized()
    up = V(up)
    up = (up - up.dot(d) * d).normalized()
    keys = []
    for t, w in profile:
        p = V(base) + d * (t * length) + up * (bend * length * 4 * t * (1 - t) - droop * length * t * t)
        keys.append((p, max(w * width, 0.0008), thick))
    b.add(tube(keys, sub=1, n=4, ref=up, caps=(False, False)), mat, "root", tag)


def stem(b, mat, pts, r0, r1, n=4, tag="stem"):
    """A stalk through pts, tapering from r0 to r1, the tip capped."""
    k = len(pts) - 1
    keys = [(V(p), r0 + (r1 - r0) * i / k, r0 + (r1 - r0) * i / k) for i, p in enumerate(pts)]
    b.add(tube(keys, sub=1, n=n, ref=V((0, 0, 1)) if abs((V(pts[-1]) - V(pts[0])).normalized().z) < 0.9 else V((1, 0, 0)),
               caps=(False, True)), mat, "root", tag)


def berry(b, mat, c, r, rings=3, n=6):
    b.add(ellipsoid(V(c), (r, r, r * 0.94), n=n, rings=rings), mat, "root", "berry")


def mound(b, mat, r, h, seed, c=(0, 0, 0)):
    """A low lumpy hump of moss, its rim below the ground."""
    c = V(c) + V((0, 0, -h * 0.5))
    b.add(lumpy(ellipsoid(c, (r, r * 0.92, h * 1.5), n=14, rings=5), c, 0.12, 12.0, seed), mat, "root", "ground")


def mound_z(x, y, r, h):
    """The mound's top at (x, y) (before its lumps)."""
    q = 1 - (x * x + y * y) / (r * r)
    return -h * 0.5 + h * 1.5 * math.sqrt(max(q, 0.0)) - 0.004


def chanterelle(h, r, seed, n=14, wave=1.0):
    """One chanterelle standing on the origin: a funnel cap with a wavy, irregular rim (wave: how much) narrowing into
    the stem."""
    rnd = random.Random(seed)
    ph, ph2 = rnd.uniform(0, 6.3), rnd.uniform(0, 6.3)
    rs = 0.3 * r
    profile = [(0.0, h - 0.3 * r), (0.5 * r, h - 0.12 * r), (r, h + 0.04 * r), (1.04 * r, h - 0.1 * r), (0.75 * r, h - 0.32 * r),
               (0.42 * r, h - 0.6 * r), (rs * 1.05, h * 0.42), (rs * 0.85, 0.0), (0.0, -SINK)]
    return revolve(profile, n, lambda th: 1 + wave * (0.13 * math.sin(4 * th + ph) + 0.07 * math.sin(7 * th + ph2)),
                   lambda th: wave * r * (0.16 * math.sin(5 * th + ph2) + 0.07 * math.sin(9 * th + ph)))


def agaric(b, M, h, r, d, seed, loc=(0, 0, 0), m=None, spots=14):
    """A fly agaric standing on the origin (moved to loc, turned by m): a red cap (dome of depth d) with raised white
    spots, white gills, a white stem with a skirt and a bulb at the foot."""
    rnd = random.Random(seed)
    rb = r * 0.2
    z0 = h - d  # the cap's rim
    put = (lambda g: turned(g, m, loc))
    stalk = [((0, 0, -SINK), rb * 1.2, rb * 1.2), ((0, 0, 0.0), rb * 1.45, rb * 1.45), ((0.004, 0, h * 0.1), rb * 1.3, rb * 1.3),
             ((0.006, 0, h * 0.3), rb * 0.92, rb * 0.92), ((0.003, 0, z0 * 0.8), rb * 0.8, rb * 0.8), ((0, 0, z0 + 0.01), rb * 0.72, rb * 0.72)]
    b.add(put(tube(stalk, sub=1, n=10, ref=V((1, 0, 0)), caps=(True, True))), M["agaric_white"], "root", "stem")
    zr = z0 - (z0 - h * 0.3) * 0.25
    b.add(put(revolve([(rb * 0.7, zr + 0.008), (rb * 2.0, zr - 0.02), (rb * 1.9, zr - 0.026), (rb * 0.7, zr - 0.004)], 12,
                      droop=lambda th: 0.004 * math.sin(5 * th))), M["agaric_white"], "root", "skirt")
    cap = []
    for k in range(7):
        phi = math.pi / 2 * k / 6
        cap.append((r * math.sin(phi), z0 + d * math.cos(phi)))
    cap += [(r * 0.95, z0 - 0.005), (r * 0.6, z0 + 0.008), (0.0, z0 + 0.012)]
    b.add(put(revolve(cap, 16, lambda th: 1 + 0.025 * math.sin(3 * th + seed))), M["agaric"], "root", "cap")
    b.add(put(revolve([(0.0, z0 + 0.006), (r * 0.93, z0 + 0.002), (r * 0.93, z0 - 0.003), (rb * 0.9, z0 - 0.008), (0.0, z0 - 0.008)], 16)),
          M["agaric_white"], "root", "gills")
    placed = []
    for _ in range(spots * 6):
        if len(placed) >= spots:
            break
        phi = math.acos(rnd.uniform(math.cos(1.35), 0.995))
        th = rnd.uniform(0, 2 * math.pi)
        p = V((r * math.sin(phi) * math.cos(th), r * math.sin(phi) * math.sin(th), z0 + d * math.cos(phi)))
        s = r * rnd.uniform(0.09, 0.15)
        if any((p - q).length < (s + t) * 1.25 for q, t in placed):
            continue
        placed.append((p, s))
        nrm = V((math.sin(phi) / r * math.cos(th), math.sin(phi) / r * math.sin(th), math.cos(phi) / d)).normalized()
        b.add(put(ellipsoid(p + nrm * s * 0.1, (s, s * 0.9, s * 0.4), n=5, rings=3, axis=nrm)), M["agaric_white"], "root", "spot")


def star(b, mat, c, facing, r, petals=5, n=15, twist=0.0, cup=0.0, notch=0.4, sharp=0.6, tag="flower"):
    """A flower of round petals at c facing the way given, flat or a shallow cup (the petal tips raised by cup, dropped
    when below 0). Also a whorl of leaves: notch the radius between them (of r), sharp > 1 thins them."""
    geo = revolve([(0.0, 0.004), (r, cup), (0.0, -0.003)], n,
                  lambda th: notch + (1 - notch) * abs(math.cos(petals * th / 2)) ** sharp, twist=twist)
    b.add(turned(geo, towards(facing), c), mat, "root", tag)


def whorl(b, mat, c, facing, r, rnd, leaves=5, notch=0.2, sharp=1.2, droop=0.25):
    """A whorl of leaves round c (one closed flat star, cheap: a leaf costs 6 triangles), the tips drooping by droop
    of r: from afar, many of them read as foliage."""
    star(b, mat, c, facing, r, leaves, leaves * 3, rnd.uniform(0, 1), -droop * r, notch, sharp, "leaf")


def bead(b, mat, c, r, n=4):
    b.add(ellipsoid(V(c), (r, r, r * 1.2), n=n, rings=3), mat, "root", "bead")


# ---------------------------------------------------------------- the plants


def build_plant_chanterelle(b, M):
    rnd = random.Random(5)
    R, H = 0.22, 0.03
    mound(b, M["moss"], R, H, 3)
    for k, (x, y, h, r) in enumerate(((0.0, 0.0, 0.11, 0.05), (0.09, 0.05, 0.09, 0.045), (-0.08, 0.07, 0.085, 0.04),
                                      (-0.03, -0.1, 0.095, 0.046), (0.1, -0.07, 0.06, 0.03), (-0.12, -0.03, 0.05, 0.026))):
        x += rnd.uniform(-0.01, 0.01)
        y += rnd.uniform(-0.01, 0.01)
        lean = tilt(rnd, 18) @ Matrix.Rotation(rnd.uniform(0, 6.3), 3, "Z")
        b.add(turned(chanterelle(h, r, k + 1), lean, (x, y, mound_z(x, y, R, H))), M["chanterelle"], "root", "cap")


def build_plant_fly_agaric(b, M):
    rnd = random.Random(7)
    R, H = 0.21, 0.025
    mound(b, M["moss"], R, H, 5)
    for k, (x, y, h, r, d) in enumerate(((0.05, 0.03, 0.3, 0.14, 0.05), (-0.13, -0.01, 0.21, 0.095, 0.05), (0.09, -0.12, 0.12, 0.055, 0.05))):
        agaric(b, M, h, r, d, k + 11, loc=(x, y, mound_z(x, y, R, H)), m=tilt(rnd, 8), spots=(16, 12, 9)[k])


def build_plant_bilberry(b, M):
    rnd = random.Random(13)
    for k in range(9):
        out = out_dir(k * 40 + rnd.uniform(-12, 12))
        base = out * rnd.uniform(0.0, 0.06) - V((0, 0, SINK))
        reach = rnd.uniform(0.2, 0.3)
        h = rnd.uniform(0.26, 0.36)
        kink = base + out * reach * 0.35 + V((0, 0, h * 0.5))
        top = base + out * reach + V((0, 0, h))
        stem(b, M["bilberry_stem"], [base, kink, top], 0.006, 0.003)
        side = V((-out.y, out.x, 0)) * (1 if k % 2 else -1)
        twig_end = kink + (out * 0.7 + side * 0.7).normalized() * rnd.uniform(0.15, 0.2) + V((0, 0, 0.03))
        stem(b, M["bilberry_stem"], [kink, (kink + twig_end) / 2 + V((0, 0, 0.02)), twig_end], 0.004, 0.002)
        for p0, p1, ts in ((kink, top, (0.45, 1.0)), (kink, twig_end, (0.45, 1.0)), (base, kink, (1.0,))):
            for t in ts:
                p = p0 + (p1 - p0) * t
                facing = V((0, 0, 1)) + out * 0.5 + V((rnd.uniform(-0.3, 0.3), rnd.uniform(-0.3, 0.3), 0))
                whorl(b, M["bilberry_leaf"], p, facing, rnd.uniform(0.05, 0.06), rnd, leaves=5)
                if t < 1 or k % 2:
                    berry(b, M["bilberry"], p + out * 0.024 + V((0, 0, -0.012)), rnd.uniform(0.015, 0.018), n=5)


def build_plant_lingonberry(b, M):
    rnd = random.Random(17)
    for k in range(16):
        a = k * 137.5 + rnd.uniform(-10, 10)
        dist = 0.24 * math.sqrt((k + 0.5) / 16)
        out = out_dir(a)
        base = out * dist - V((0, 0, SINK))
        h = rnd.uniform(0.1, 0.15) * (1.2 - dist * 1.6)
        top = base + out * 0.04 + V((rnd.uniform(-0.02, 0.02), rnd.uniform(-0.02, 0.02), h + SINK))
        stem(b, M["lingonberry_leaf"], [base, (base + top) / 2 + out * 0.01, top], 0.004, 0.002, n=3)
        for t in (0.35, 0.7, 1.0):
            facing = V((0, 0, 1)) + out * 0.4 + V((rnd.uniform(-0.3, 0.3), rnd.uniform(-0.3, 0.3), 0))
            whorl(b, M["lingonberry_leaf"], base + (top - base) * t, facing, rnd.uniform(0.04, 0.05) * (1.2 - 0.3 * t), rnd, leaves=4,
                  notch=0.3, sharp=1.0, droop=0.2)
        if k % 4 == 0:
            continue
        for i in range(3 if k % 2 else 4):
            off = out_dir(rnd.uniform(0, 360)) * 0.016 + out * 0.012
            berry(b, M["lingonberry"], top + off + V((0, 0, rnd.uniform(-0.004, 0.012))), rnd.uniform(0.012, 0.015), n=5)


def build_plant_st_johns_wort(b, M):
    rnd = random.Random(19)
    for k in range(9):
        out = out_dir(k * 40 + rnd.uniform(-15, 15))
        base = out * rnd.uniform(0.0, 0.05) - V((0, 0, SINK))
        h = rnd.uniform(0.42, 0.58)
        lean = rnd.uniform(0.06, 0.16)
        mid = base + out * lean * 0.4 + V((0, 0, h * 0.5))
        top = base + out * lean + V((0, 0, h))
        stem(b, M["wort_stem"], [base, mid, top], 0.005, 0.003)
        along = (top - base).normalized()
        for i in range(4):  # leaf pairs, each turned a quarter from the last
            p = base + (top - base) * (0.22 + 0.15 * i)
            a = k * 40 + i * 90 + rnd.uniform(-15, 15)
            for s in (0, 180):
                leaf(b, M["wort_leaf"], p, out_dir(a + s, 0.35), V((0, 0, 1)), 0.065 - i * 0.008, 0.024, NARROW, bend=0.1, droop=0.1)
        for i in range(3 if k % 3 else 4):  # the flowers on short stalks round the top, turned out to be seen from the side
            d = out_dir(k * 40 + i * 120 + rnd.uniform(-25, 25), rnd.uniform(0.6, 1.2))
            tip = top + d * rnd.uniform(0.035, 0.06)
            stem(b, M["wort_stem"], [top - along * 0.03, tip], 0.002, 0.0015, n=3)
            star(b, M["wort_flower"], tip + V((0, 0, 0.002)), (d + V((0, 0, 0.5))).normalized(), rnd.uniform(0.026, 0.032),
                 twist=rnd.uniform(0, 1), cup=0.007)
        bead(b, M["wort_flower"], top + V((0, 0, 0.014)), 0.008)


def build_plant_wormwood(b, M):
    rnd = random.Random(23)
    for k in range(6):  # the rosette at the foot: big feathery whorls
        c = out_dir(k * 60 + rnd.uniform(-15, 15)) * 0.07 + V((0, 0, 0.03 + 0.02 * (k % 2)))
        whorl(b, M["wormwood"], c, V((0, 0, 1)) + c * 3, rnd.uniform(0.1, 0.13), rnd, leaves=7, notch=0.1, sharp=3.0, droop=0.3)
    for k in range(10):  # the stems, feathery whorls up them, the flower beads nodding along their tops
        out = out_dir(k * 36 + 20 + rnd.uniform(-12, 12))
        base = out * rnd.uniform(0.0, 0.04) - V((0, 0, SINK))
        h = rnd.uniform(0.48, 0.62)
        lean = rnd.uniform(0.06, 0.16)
        top = base + out * lean + V((0, 0, h))
        mid = base + out * lean * 0.35 + V((0, 0, h * 0.5))
        stem(b, M["wormwood"], [base, mid, top], 0.0045, 0.002)
        along = (top - base).normalized()
        for i, t in enumerate((0.3, 0.5, 0.68)):
            facing = V((0, 0, 1)) + out * 0.6 + V((rnd.uniform(-0.3, 0.3), rnd.uniform(-0.3, 0.3), 0))
            whorl(b, M["wormwood"], base + (top - base) * t, facing, 0.075 - 0.015 * i, rnd, leaves=7, notch=0.1, sharp=3.0, droop=0.3)
        for i in range(2):  # two side spikes of beads, and beads up the main top
            p = base + (top - base) * (0.76 + 0.1 * i)
            d = out_dir(k * 36 + 90 + 180 * i, 1.0)
            tip = p + d * 0.09
            stem(b, M["wormwood"], [p, tip], 0.0025, 0.0018, n=3)
            for j in range(2):
                bead(b, M["wormwood_flower"], p + (tip - p) * (0.55 + 0.4 * j) + V((0, 0, -0.007)), 0.0065, n=3)
        for j in range(2):
            bead(b, M["wormwood_flower"], top - along * (0.01 + 0.03 * j) + out_dir(j * 180) * 0.008, 0.0065, n=3)


def linden_cluster(b, M, base, d, rnd, n_flowers=6, size=1.0):
    """A blossom cluster: the long pale bract lying along d, its stalk leaving it halfway, the flowers at its end."""
    side = V((0, 0, 1)).cross(d).normalized()
    length = 0.09 * size
    leaf(b, M["bract"], base, d, V((0, 0, 1)), length, 0.024 * size, STRAP, bend=0.05, thick=0.0012)
    split = base + d * length * 0.5 + V((0, 0, 0.003))
    head = split + (d * 0.5 + side * 0.7).normalized() * 0.04 * size + V((0, 0, 0.012 * size))
    stem(b, M["twig"], [base, split, head], 0.0018, 0.0012, n=3)
    for i in range(n_flowers):
        a = 2 * math.pi * i / n_flowers + rnd.uniform(-0.3, 0.3)
        f = head + (side * math.cos(a) + d * math.sin(a)) * 0.016 * size + V((0, 0, rnd.uniform(-0.004, 0.006)))
        stem(b, M["twig"], [head, f], 0.001, 0.001, n=3)
        b.add(ellipsoid(f, (0.0075 * size,) * 3, n=6, rings=3), M["blossom"], "root", "blossom")


def build_plant_linden_blossom(b, M):
    rnd = random.Random(29)
    pts = [V((-0.3, -0.02, 0.008)), V((-0.12, 0.01, 0.01)), V((0.08, 0.0, 0.012)), V((0.3, 0.05, 0.012))]
    stem(b, M["twig"], pts, 0.009, 0.004, n=6)
    stem(b, M["twig"], [V((-0.05, 0.005, 0.01)), V((0.05, 0.1, 0.012)), V((0.12, 0.18, 0.012))], 0.005, 0.003, n=5)
    nodes = [(-0.22, 1), (-0.1, -1), (0.0, 1), (0.12, -1), (0.24, 1)]
    for k, (x, s) in enumerate(nodes):
        p = V((x, 0.004 * k, 0.012))
        d = V((0.55, 0.8 * s, 0)).normalized()
        stalk = p + d * 0.03 + V((0, 0, 0.004))
        stem(b, M["twig"], [p, stalk], 0.0018, 0.0015, n=3)
        leaf(b, M["linden_leaf"], stalk, d + V((0, 0, rnd.uniform(-0.05, 0.08))), V((0, 0, 1)), rnd.uniform(0.11, 0.14), 0.12, HEART,
             bend=0.07, droop=0.04, thick=0.0018)
        if k in (1, 2, 3):
            linden_cluster(b, M, p + V((0, 0, 0.004)), V((0.6, -0.75 * s, 0)).normalized(), rnd, n_flowers=7, size=1.3)
    leaf(b, M["linden_leaf"], V((0.12, 0.18, 0.014)), V((0.4, 0.9, 0.02)), V((0, 0, 1)), 0.11, 0.1, HEART, bend=0.06, droop=0.03, thick=0.0018)
    linden_cluster(b, M, V((0.31, 0.05, 0.016)), V((0.9, -0.3, 0)).normalized(), rnd, n_flowers=6, size=1.3)


def snowdrop_bell(b, M, tip, d, r=1.0):
    """A nodding snowdrop at the stalk's tip (the stalk arriving along d): a green bead, then a white bell of three
    petals hanging from it."""
    bead(b, M["snowdrop_leaf"], tip, 0.004 * r)
    bell = [(0.0, 0.002), (0.005, 0.0), (0.011, -0.010), (0.011, -0.024), (0.008, -0.022), (0.0, -0.008)]
    geo = revolve([(x * r, z * r) for x, z in bell], 12, lambda th: 0.55 + 0.45 * abs(math.cos(1.5 * th)))
    hang = towards(V((d.x * 0.25, d.y * 0.25, 1.0)))
    b.add(turned(geo, hang, tip - V((0, 0, 0.003 * r))), M["snowdrop"], "root", "flower")


def build_plant_snowdrop(b, M):
    rnd = random.Random(61)
    for k in range(8):
        out = out_dir(k * 45 + rnd.uniform(-15, 15))
        base = out * rnd.uniform(0.01, 0.07) - V((0, 0, SINK))
        for s in (-1, 1):  # a pair of strap leaves, leaning out
            dl = (out_dir(k * 45 + s * 25, 0.0) * 0.35 + V((0, 0, 1))).normalized()
            leaf(b, M["snowdrop_leaf"], base, dl, out, rnd.uniform(0.2, 0.27), 0.02, STRAP, bend=0.08, droop=0.25, thick=0.002)
        h = rnd.uniform(0.26, 0.34)
        top = base + out * 0.02 + V((0, 0, h))
        tip = top + out * 0.04 - V((0, 0, 0.014))
        stem(b, M["snowdrop_leaf"], [base, base + V((0, 0, h * 0.5)), top, tip], 0.003, 0.002)
        snowdrop_bell(b, M, tip, out, r=1.6)


def build_plant_nightshade(b, M):
    rnd = random.Random(67)
    for k in range(7):
        out = out_dir(k * 51 + rnd.uniform(-12, 12))
        base = out * rnd.uniform(0.0, 0.05) - V((0, 0, SINK))
        h = rnd.uniform(0.5, 0.66)
        lean = rnd.uniform(0.08, 0.18)
        mid = base + out * lean * 0.4 + V((0, 0, h * 0.5))
        top = base + out * lean + V((0, 0, h))
        stem(b, M["nightshade_leaf"], [base, mid, top], 0.007, 0.003, n=5)
        for i in range(4):  # big oval leaves, alternate, with a berry or a bell in the axil
            t = 0.3 + 0.18 * i
            p = base + (top - base) * t
            a = k * 51 + i * 140 + rnd.uniform(-20, 20)
            d = out_dir(a, 0.3)
            leaf(b, M["nightshade_leaf"], p, d, V((0, 0, 1)), 0.17 - i * 0.02, 0.1, OVAL, bend=0.06, droop=0.12, thick=0.002)
            q = p + out_dir(a + 70, -0.4) * 0.03
            stem(b, M["nightshade_leaf"], [p, q], 0.0018, 0.0015, n=3)
            if (i + k) % 3:
                nightshade_berry(b, M, q, 1.7)
            else:
                star(b, M["nightshade_flower"], q, V((0, 0, -1)), 0.022, petals=5, cup=-0.014, notch=0.6, sharp=0.5)
        whorl(b, M["nightshade_leaf"], top, V((0, 0, 1)) + out * 0.3, 0.06, rnd, leaves=4, notch=0.15, sharp=1.0, droop=0.15)


def nightshade_berry(b, M, c, r=1.0):
    """A glossy black berry on its green star of a calyx."""
    star(b, M["nightshade_leaf"], V(c) + V((0, 0, 0.005 * r)), V((0, 0, -1)), 0.009 * r, petals=5, cup=0.003 * r, notch=0.15, sharp=1.2)
    berry(b, M["nightshade"], V(c) - V((0, 0, 0.004 * r)), 0.0095 * r, n=7)


# ---------------------------------------------------------------- the items (lowest point moved to z = 0 in build)


def build_chanterelle(b, M):
    b.add(turned(chanterelle(0.09, 0.045, 3, n=18, wave=0.55), Matrix.Rotation(0.12, 3, "Y"), (-0.04, 0.03, SINK)), M["chanterelle"], "root", "cap")
    b.add(turned(chanterelle(0.07, 0.036, 4, n=18, wave=0.55), Matrix.Rotation(-0.3, 3, "Y"), (0.05, 0.0, SINK)), M["chanterelle"], "root", "cap")
    lying = Matrix.Rotation(math.radians(80), 3, "Y")  # its cap towards +x, the stem's foot towards -x
    b.add(turned(chanterelle(0.08, 0.04, 5, n=18, wave=0.55), lying, (-0.01, -0.06, 0.035)), M["chanterelle"], "root", "cap")


def build_fly_agaric(b, M):
    agaric(b, M, 0.16, 0.075, 0.04, 41, loc=(0, 0, SINK), spots=14)
    lying = Matrix.Rotation(-0.5, 3, "Z") @ Matrix.Rotation(math.radians(84), 3, "Y")  # the cap to the right, in front
    agaric(b, M, 0.1, 0.045, 0.035, 43, loc=(0.07, -0.03, 0.045), m=lying, spots=9)


def heap(b, mat, rnd, count, r_heap, h_heap, r_berry, z0=0.0):
    """A heap of berries: rings of them on a dome, each a little jittered."""
    placed = []
    for _ in range(count * 30):
        if len(placed) >= count:
            break
        a = rnd.uniform(0, 2 * math.pi)
        d = r_heap * math.sqrt(rnd.random())
        r = r_berry * rnd.uniform(0.85, 1.1)
        z = z0 + r + h_heap * (1 - (d / r_heap) ** 2)
        p = V((d * math.cos(a), d * math.sin(a), z))
        if any((p - q).length < (r + s) * 0.92 for q, s in placed):
            continue
        placed.append((p, r))
    for p, r in placed:
        berry(b, mat, p, r, rings=4)


def build_bilberry(b, M):
    rnd = random.Random(37)
    for a in (20, 150, 260):
        leaf(b, M["bilberry_leaf"], V((0, 0, 0.002)), out_dir(a, 0.05), V((0, 0, 1)), 0.075, 0.048, OVAL, bend=0.05, thick=0.002)
    heap(b, M["bilberry"], rnd, 22, 0.05, 0.022, 0.0115, z0=0.002)


def build_lingonberry(b, M):
    rnd = random.Random(43)
    stem(b, M["twig"], [V((-0.08, -0.06, 0.004)), V((-0.02, -0.01, 0.006)), V((0.03, 0.02, 0.006))], 0.003, 0.002, n=4)
    for k, (t, s) in enumerate(((0.2, 1), (0.4, -1), (0.6, 1), (0.8, -1))):
        p = V((-0.08, -0.06, 0.005)) + V((0.11, 0.08, 0.001)) * t
        leaf(b, M["lingonberry_leaf"], p, V((0.55 + 0.25 * s, 0.55 - 0.25 * s, 0.1)) if s > 0 else V((-0.3, 0.9, 0.1)), V((0, 0, 1)),
             0.04, 0.022, OVAL, bend=0.1, thick=0.002)
    heap(b, M["lingonberry"], rnd, 20, 0.048, 0.02, 0.0115, z0=0.0)


def bunch(b, M, d, stems, length, spread, flower_part, stem_mat, leaf_mat, rnd, leaves_per=3, leaf_len=0.04):
    """A bunch of stems lying along d (in x-y), tied with twine a fifth of the way up; flower_part(b, tip, d, side, k)
    dresses each stem's top."""
    d = V(d).normalized()
    side = V((0, 0, 1)).cross(d)
    origin = -d * length * 0.5
    tie = origin + d * length * 0.2
    for k in range(stems):
        f = (k / (stems - 1) - 0.5) * 2
        z = 0.008 + 0.01 * (1 - abs(f))
        start = origin + side * f * 0.008 + V((0, 0, z))
        tip = origin + d * length * rnd.uniform(0.9, 1.05) + side * f * spread + V((0, 0, z + 0.005))
        mid = tie + side * f * 0.008 + V((0, 0, z))
        stem(b, stem_mat, [start, mid, (mid + tip) / 2 + side * f * spread * 0.2, tip], 0.0035, 0.002)
        for i in range(leaves_per):
            t = 0.4 + 0.15 * i
            p = mid + (tip - mid) * t
            s = 1 if (i + k) % 2 else -1
            dl = (d * 0.6 + side * s * 0.8).normalized() + V((0, 0, 0.1))
            leaf(b, leaf_mat, p, dl, V((0, 0, 1)), leaf_len, leaf_len * 0.36, NARROW, bend=0.08, thick=0.0015)
        flower_part(b, tip, d, side * (1 if f >= 0 else -1), k)
    ring = [tie + (side * math.cos(a) * 0.014 + V((0, 0, 0.011 + math.sin(a) * 0.012))) for a in (2 * math.pi * i / 8 for i in range(8))]
    b.add(tube([(p, 0.0032, 0.0032) for p in ring], sub=2, n=5, ref=d, closed=True), M["twine"], "root", "twine")
    knot = tie + V((0, 0, 0.024))
    for s in (-1, 1):
        stem(b, M["twine"], [knot, knot + d * s * 0.02 + side * 0.012 + V((0, 0, -0.006))], 0.0025, 0.002, n=4)


def build_st_johns_wort(b, M):
    rnd = random.Random(47)

    def flowers(b, tip, d, side, k):
        for i in range(2 if k % 2 else 3):
            c = tip + d * rnd.uniform(-0.03, 0.015) + side * rnd.uniform(-0.012, 0.02) + V((0, 0, 0.008))
            stem(b, M["wort_stem"], [tip - d * 0.02, c], 0.0015, 0.0012, n=3)
            star(b, M["wort_flower"], c, (V((0, 0, 1)) + d * 0.3 + side * 0.2).normalized(), 0.021, twist=rnd.uniform(0, 1))
        bead(b, M["wort_flower"], tip + d * 0.012 + V((0, 0, 0.004)), 0.005)

    bunch(b, M, (1, 0.75, 0), 5, 0.2, 0.02, flowers, M["wort_stem"], M["wort_leaf"], rnd, leaves_per=3, leaf_len=0.035)


def build_wormwood(b, M):
    rnd = random.Random(53)

    def spikes(b, tip, d, side, k):
        for j in range(4):
            q = tip - d * (0.008 + 0.017 * j) + side * (0.006 if j % 2 else -0.006)
            bead(b, M["wormwood_flower"], q + V((0, 0, 0.004)), 0.0045)
        for i in (-1, 1):
            p = tip - d * 0.07
            e = p + (d * 0.8 + side * i * 0.6).normalized() * 0.05
            stem(b, M["wormwood"], [p, e], 0.0015, 0.001, n=3)
            for j in range(2):
                bead(b, M["wormwood_flower"], p + (e - p) * (0.55 + 0.4 * j) + V((0, 0, 0.003)), 0.0042)

    bunch(b, M, (1, 0.75, 0), 5, 0.21, 0.025, spikes, M["wormwood"], M["wormwood"], rnd, leaves_per=4, leaf_len=0.048)


def build_linden_blossom(b, M):
    rnd = random.Random(59)
    d = V((1, 0.75, 0)).normalized()
    side = V((0, 0, 1)).cross(d)
    start = -d * 0.07 + V((0, 0, 0.004))
    stem(b, M["twig"], [start, start + d * 0.05 + side * 0.004, start + d * 0.08], 0.003, 0.002, n=5)
    linden_cluster(b, M, start + d * 0.05, (d - side * 0.35).normalized(), rnd, n_flowers=7, size=1.2)
    leaf(b, M["linden_leaf"], start + d * 0.08, (d + side * 0.6).normalized(), V((0, 0, 1)), 0.055, 0.055, HEART, bend=0.06, thick=0.0018)


def build_snowdrop(b, M):
    rnd = random.Random(71)

    def bells(b, tip, d, side, k):
        snowdrop_bell(b, M, tip + V((0, 0, 0.012)), d, r=0.9)

    bunch(b, M, (1, 0.75, 0), 5, 0.17, 0.018, bells, M["snowdrop_leaf"], M["snowdrop_leaf"], rnd, leaves_per=2, leaf_len=0.06)


def build_nightshade(b, M):
    rnd = random.Random(73)
    d = V((1, 0.75, 0)).normalized()
    side = V((0, 0, 1)).cross(d)
    start = -d * 0.08 + V((0, 0, 0.004))
    stem(b, M["nightshade_leaf"], [start, start + d * 0.08 + side * 0.005, start + d * 0.16], 0.0035, 0.002, n=5)
    for i, s in enumerate((1, -1, 1)):
        p = start + d * (0.04 + 0.05 * i)
        leaf(b, M["nightshade_leaf"], p, (d * 0.5 + side * s).normalized(), V((0, 0, 1)), 0.07, 0.045, OVAL, bend=0.05, thick=0.002)
    for i in range(4):
        c = start + d * (0.05 + 0.03 * i) - side * (0.02 if i % 2 else -0.025) + V((0, 0, 0.012))
        berry(b, M["nightshade"], c + V((0, 0, rnd.uniform(0, 0.003))), 0.012, n=7)
        star(b, M["nightshade_leaf"], c + V((0, 0, 0.004)) + side * 0.009, -side, 0.01, petals=5, cup=0.003, notch=0.15, sharp=1.2)


BUILDERS = {name: globals()["build_" + name] for name in MODELS}


# ---------------------------------------------------------------- build and export


def build(bake=True, tex_dirs=None, only=None):
    """Returns {name: obj}; each obj gets obj["texture"] = image name when baked. tex_dirs = (decor, items)."""
    if bpy.context.object and bpy.context.object.mode != "OBJECT":
        bpy.ops.object.mode_set(mode="OBJECT")
    coll = common.clear_collection(COLL)
    M = materials()
    objs = {}
    for k, name in enumerate(MODELS):
        if only and name not in only:
            continue
        b = Builder()
        BUILDERS[name](b, M)
        if name in REAGENTS:  # an item lies on the ground: its lowest point at z = 0
            low = min(v.z for v in b.verts)
            b.verts = [V(v) - V((0, 0, low)) for v in b.verts]
        obj = common.finish_mesh(b, coll, name)
        obj.data.set_sharp_from_angle(angle=math.radians(70))
        obj.location = ((k % len(PLANTS)) * SPACING, 0 if name in PLANTS else -SPACING, 0)
        common.uv_unwrap(obj, b.tags)
        if bake:
            out = (tex_dirs[0] if name in PLANTS else tex_dirs[1]) if tex_dirs else (bpy.app.tempdir or "/tmp")
            tex = common.bake_texture(obj, os.path.join(out, name + ".png"), TEX_SIZE, "forage_" + name, ao_distance=0.08 if name in PLANTS else 0.03)
            common.use_baked_material(obj, tex)
            obj["texture"] = tex.name
        objs[name] = obj
    for name, obj in objs.items():
        (x0, x1), (y0, y1), (z0, z1) = trees.extents(obj)
        print("{}: {} verts, {} tris, x {:.3f}..{:.3f}, y {:.3f}..{:.3f}, z {:.3f}..{:.3f} (m)".format(
            name, len(obj.data.vertices), common.tri_count(obj), x0, x1, y0, y1, z0, z1))
    return objs


def export(objs):
    p = os.path.join(REPO, "tools", "blender", "md3_export.py")
    g = {"__file__": p, "__name__": "md3_export"}
    exec(open(p).read(), g)
    for name, obj in objs.items():
        models_dir = os.path.join(REPO, "media", "models", "decor" if name in PLANTS else "items")
        os.makedirs(models_dir, exist_ok=True)
        loc = obj.location.copy()
        obj.location = (0, 0, 0)
        bpy.context.view_layer.update()
        g["export_md3"](obj, os.path.join(models_dir, name + ".md3"), 0, 0)
        obj.location = loc
    bpy.context.view_layer.update()


def review(out_dir, objs):
    """EEVEE renders on a grass-green ground under a sun: each model close from 35 degrees up (forage_<name>.png),
    and the plants in a row as the party sees them, eye height 1.7 m, 4 m away (forage_row.png)."""
    os.makedirs(out_dir, exist_ok=True)
    scene = bpy.context.scene
    scene.render.engine = "BLENDER_EEVEE"
    scene.view_settings.view_transform = "Standard"
    if scene.world is None:
        scene.world = bpy.data.worlds.new("World")
    scene.world.use_nodes = True
    bg = scene.world.node_tree.nodes["Background"]
    bg.inputs["Color"].default_value = (0.45, 0.55, 0.7, 1)
    bg.inputs["Strength"].default_value = 0.8
    for o in list(scene.objects):
        if o.name.startswith("review_"):
            bpy.data.objects.remove(o)
    sun = bpy.data.objects.new("review_sun", bpy.data.lights.new("review_sun", "SUN"))
    sun.data.energy = 3.5
    sun.rotation_euler = (math.radians(40), 0, math.radians(-30))
    scene.collection.objects.link(sun)
    ground = bpy.data.objects.new("review_ground", bpy.data.meshes.new("review_ground"))
    ground.data.from_pydata([(-30, -30, 0), (30, -30, 0), (30, 30, 0), (-30, 30, 0)], [], [(0, 1, 2, 3)])
    mat = bpy.data.materials.get("review_grass") or bpy.data.materials.new("review_grass")
    mat.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.09, 0.16, 0.04, 1)
    mat.node_tree.nodes["Principled BSDF"].inputs["Roughness"].default_value = 1.0
    ground.data.materials.append(mat)
    scene.collection.objects.link(ground)
    cam = bpy.data.objects.new("review_cam", bpy.data.cameras.new("review_cam"))
    scene.collection.objects.link(cam)
    scene.camera = cam
    cam.data.lens = 35
    saved = {name: obj.location.copy() for name, obj in objs.items()}

    def shoot(path, target, d, dist):
        cam.location = target + d * dist
        cam.rotation_euler = (-d).to_track_quat("-Z", "Y").to_euler()
        scene.render.filepath = path
        bpy.ops.render.render(write_still=True)
        print("review ->", path)

    scene.render.resolution_x, scene.render.resolution_y = 400, 400
    for name, obj in objs.items():
        for o in objs.values():
            o.hide_render = o is not obj
        (x0, x1), (y0, y1), (z0, z1) = trees.extents(obj)
        size = max(x1 - x0, y1 - y0, z1 - z0)
        d = V((0.45, -0.75, 0.6)).normalized()
        shoot(os.path.join(out_dir, "forage_{}.png".format(name)), obj.location + V((0, 0, (z0 + z1) / 2)), d, size * 2.2)
    plants = [n for n in PLANTS if n in objs]
    if plants:
        for o in objs.values():
            o.hide_render = o.name not in plants
        for k, name in enumerate(plants):
            objs[name].location = ((k - (len(plants) - 1) / 2) * 0.75, 0.5 * (k % 2), 0)
        scene.render.resolution_x, scene.render.resolution_y = 1280, 640
        cam.data.lens = 24
        cam.location = V((0, -4.0, 1.7))
        cam.rotation_euler = (V((0, 0.2, 0.15)) - cam.location).to_track_quat("-Z", "Y").to_euler()
        scene.render.filepath = os.path.join(out_dir, "forage_row.png")
        bpy.ops.render.render(write_still=True)
        print("review ->", scene.render.filepath)
    for name, obj in objs.items():
        obj.location = saved[name]
        obj.hide_render = False


if __name__ == "__main__" and "--" in sys.argv:
    args = sys.argv[sys.argv.index("--") + 1 :]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    only = args[args.index("--only") + 1].split(",") if "--only" in args else None
    exporting = "--export" in args
    dirs = (os.path.join(REPO, "media", "textures", "decor"), os.path.join(REPO, "media", "textures", "items"))
    if exporting:
        for d in dirs:
            os.makedirs(d, exist_ok=True)
    objs = build(bake=exporting or "--bake" in args or "--review" in args, tex_dirs=dirs if exporting else None, only=only)
    if "--review" in args:
        review(args[args.index("--review") + 1], objs)
    if exporting:
        export(objs)
