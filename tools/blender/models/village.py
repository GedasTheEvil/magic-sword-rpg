"""Procedural village buildings and man-made decor (plan village-buildings): the old Baltic wooden village of
Laumkiemis and its hill fort. Buildings MM's way: solid exteriors, the door opens a building screen, no interiors.
Static decor, as field.py: real metres, origin on the ground at the middle of the footprint (the pier: its shore end;
the well sweep: the well).

    MCP:  p = ".../tools/blender/models/village.py"; g = {"__file__": p, "__name__": "village"}
          exec(open(p).read(), g); g["build"](bake=False)      # then g["export"](objs)
    CLI:  blender -b --python tools/blender/models/village.py -- [--export] [--bake] [--only smithy,pier] [--review OUT_DIR]

Blender space: Z up, metres; the engine draws decor at file scale. Every building faces -Y here, +z in the game's
frame (the exporter's (x, z, -y)): its door sits at x = 0 on the front face of its decor.tsv box (the map's `door`
line goes there, turned by the decor's yaw). The rest of the decor.tsv box column: "Z" is the game's, -Y here.

The building parts (log_walls, gable_roof, opening frames):

* Log walls: horizontal round logs, the courses of the side walls half a log above the front and back walls', their
  ends crossing at the corners and sticking out (saddle-notched corners). Openings are cut from the logs and framed
  by boards; doors are plank leaves, windows a dark pane, a pale frame and open shutters. The side walls carry on up
  as the gables, each log shorter, under the roof. Sill stones under the corners and along the walls.
* Gable roofs: two slabs, thatch (thick, bumpy, a round ridge) or shingles (thin, a ridge log), the eaves and the
  gable ends overhanging. The wind boards (vejalentes) along the gable edges cross above the ridge and end in carved
  horse heads (zirgeliai).

What each is, its box in decor.tsv (game frame: X across, Z out of the front, metres):

* log_house: a dwelling, 6 x 4.5 m, thatched, a door and two windows in front. Box 6.5 x 5 x 2.4.
* log_house_small: a smaller dwelling, 4.6 x 3.8 m, thatched, one window. Box 5.1 x 4.3 x 2.2.
* log_house_shingle: a dwelling, 7 x 5 m, shingled, two windows and one on each side. Box 7.5 x 5.5 x 2.5.
* log_house_elder: the elder's house, 9 x 6 m, shingled, a gabled porch (prieangis) on two posts in front of its
  door, its plank floor a step up (its own box, 0.3 m: the party steps onto it). Boxes: the house, the porch floor.
* smithy: 6 x 5 m, its front open (no front wall: the party walks in under the roof); a stone forge against the back
  wall with its fire (brazier, on the embers), bellows, an anvil on a stump, a water tub. Boxes: the three walls, the
  forge, the anvil.
* tavern: the karcema, a long house 12 x 6.5 m, shingled, a wide double door, four windows in front.
* granary: the kleti, 5 x 3.6 m, raised on stones, a gallery along its front under the long front eave (a plank floor
  on the stones, carved posts). Box: the body and the gallery.
* barn: 10 x 7 m, walls of upright planks on a post frame, plank gables, a steep thatch, a wide double plank door.
* well_sweep: the svirtis: a log crib round the well, a forked post 2.2 m to the west (-x) carrying a long pole, a
  stone tied to its short end, the bucket on a rod over the well. Boxes: the crib, the post.
* altar: the aukuras, a round mound of stacked stones, 1.8 m across and 1 m high, a flat stone on top with charred
  logs and embers, its fire (brazier) on them. Box 1.8 m wide, 1.6 m high: not jumped onto.
* pier: planks on posts, 1.6 m wide, 8 m long out of its front (+z in the game; origin at the shore end), the deck
  0.35 m above the origin, the posts reaching 2 m below it into the lake. Box: the deck, a step high.
* palisade: a straight stretch 6 m long (along x) of pointed stakes 3 m high, two rails behind (+Y, inside).
* palisade_gate: the gate: two log towers (2.4 m square, 4 m to the eaves, shingled) 3.6 m apart, a beam over the way,
  the plank gate leaves standing open inwards. 8.8 m wide (the log ends): a palisade's end meets each side. Boxes: the towers, the
  leaves.
* haystack: a stack of hay round a pole, ~2.8 m across, 3.2 m high. Box: the one round its model.

Closed, opaque meshes; textures RGB, albedo x ambient occlusion, no metal (trees.py). Wood grain, plank seams and
shingle rows are procedural, in object space, by the axis the part runs along (the `_x`, `_y`, `_z` materials).
No normal maps: the engine draws models without them (only the terrain and the indoor walls have them).

Files: media/models/decor/<name>.md3, media/textures/decor/<name>.png (1024; the small ones 512, TEX_SIZE).
"""

import importlib
import math
import os
import random
import sys

import bpy
from mathutils import Vector as V
from mathutils import noise

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import common  # noqa: E402
import field  # noqa: E402
import trees  # noqa: E402

importlib.reload(common)
importlib.reload(trees)
importlib.reload(field)
from common import REPO, Builder, ellipsoid, orient, transform, tube  # noqa: E402
from trees import colour_ramp, fresh, lumpy, multiply, noise_ramp, normal_z, revolve  # noqa: E402

COLL = "village_new"
MODELS = ["log_house", "log_house_small", "log_house_shingle", "log_house_elder", "smithy", "tavern", "granary",
          "barn", "well_sweep", "altar", "pier", "palisade", "palisade_gate", "haystack"]
TEX_SIZE = {"well_sweep": 512, "altar": 512, "pier": 512, "palisade": 512, "haystack": 512}  # default 1024
SPACING = 16.0  # spread along X in the scene (bake/review only; export is at the origin)
SINK = 0.2  # posts and stones below the ground
LOG_R = 0.13  # a wall log's radius
EXT = 0.25  # the log ends past the corners

COL = {
    "wood": (0.30, 0.25, 0.19),
    "wood_dark": (0.12, 0.10, 0.08),
    "wood_pale": (0.47, 0.42, 0.35),
    "plank": (0.36, 0.30, 0.22),
    "plank_dark": (0.15, 0.12, 0.09),
    "plank_pale": (0.52, 0.46, 0.37),
    "shingle": (0.40, 0.38, 0.35),
    "shingle_pale": (0.52, 0.50, 0.46),
    "shingle_dark": (0.10, 0.09, 0.08),
    "thatch": (0.45, 0.38, 0.25),
    "thatch_dark": (0.22, 0.18, 0.12),
    "thatch_pale": (0.60, 0.53, 0.38),
    "thatch_moss": (0.22, 0.26, 0.11),
    "hay": (0.62, 0.54, 0.30),
    "hay_dark": (0.36, 0.30, 0.15),
    "hay_pale": (0.75, 0.68, 0.42),
    "trim": (0.66, 0.68, 0.66),
    "pane": (0.05, 0.06, 0.07),
    "iron": (0.12, 0.12, 0.13),
    "leather": (0.28, 0.17, 0.10),
    "ember": (0.05, 0.04, 0.04),
    "ember_glow": (0.55, 0.16, 0.04),
    "water": (0.03, 0.05, 0.06),
}


# ---------------------------------------------------------------- materials


def wood_material(axis):
    """Weathered grey-brown wood, the grain along `axis` (the noise stretched across it)."""
    mat, nt = fresh("village_wood_" + axis)
    coord = nt.nodes.new("ShaderNodeTexCoord")
    stretch = tuple(0.8 if a == axis else 10.0 for a in "xyz")
    grain = noise_ramp(nt, coord, 2.5, 6.0, (0.4, 0.0), (0.62, 1.0), stretch=stretch, rough=0.65)
    out = colour_ramp(nt, grain.outputs["Color"], [(0.0, COL["wood_dark"]), (0.45, COL["wood"]), (1.0, COL["wood_pale"])])
    blotch = noise_ramp(nt, coord, 1.1, 3.0, (0.35, 0.78), (0.65, 1.12))
    out = multiply(nt, out, [blotch.outputs["Color"]])
    nt.links.new(out, nt.nodes["Principled BSDF"].inputs["Base Color"])
    return mat


def planks_material(axis):
    """Boards side by side, their seams at steps of `axis` (x: boards on a wall along x, or a deck's along y), the grain
    up the boards; each board a little lighter or darker."""
    mat, nt = fresh("village_planks_" + axis)
    new, link = nt.nodes.new, nt.links.new
    coord = new("ShaderNodeTexCoord")
    wave = new("ShaderNodeTexWave")
    wave.wave_type = "BANDS"
    wave.bands_direction = axis.upper()
    wave.wave_profile = "SAW"
    wave.inputs["Scale"].default_value = 1.6  # boards ~0.2 m wide
    wave.inputs["Distortion"].default_value = 0.0
    link(coord.outputs["Object"], wave.inputs["Vector"])
    seam = colour_ramp(nt, wave.outputs["Fac"], [(0.0, (0.3,) * 3), (0.04, (1.0,) * 3), (0.96, (1.0,) * 3), (1.0, (0.45,) * 3)])
    stretch = (8.0, 8.0, 0.6) if axis != "z" else (8.0, 0.6, 8.0)
    grain = noise_ramp(nt, coord, 2.5, 6.0, (0.4, 0.0), (0.62, 1.0), stretch=stretch, rough=0.65)
    out = colour_ramp(nt, grain.outputs["Color"], [(0.0, COL["plank_dark"]), (0.45, COL["plank"]), (1.0, COL["plank_pale"])])
    board = noise_ramp(nt, coord, 1.0, 1.0, (0.3, 0.82), (0.7, 1.15), stretch=tuple(6.0 if a == axis else 0.05 for a in "xyz"))
    out = multiply(nt, out, [seam, board.outputs["Color"]])
    link(out, nt.nodes["Principled BSDF"].inputs["Base Color"])
    return mat


def shingle_material(axis):
    """Silver-grey aspen shingles in rows along `axis` (the ridge's), each row offset by half a shingle."""
    mat, nt = fresh("village_shingle_" + axis)
    new, link = nt.nodes.new, nt.links.new
    coord = new("ShaderNodeTexCoord")
    mp = new("ShaderNodeMapping")
    if axis == "y":
        mp.inputs["Rotation"].default_value = (0, 0, math.pi / 2)
    link(coord.outputs["Object"], mp.inputs["Vector"])
    brick = new("ShaderNodeTexBrick")
    brick.offset = 0.5
    brick.inputs["Scale"].default_value = 1.0
    brick.inputs["Mortar Size"].default_value = 0.012
    brick.inputs["Brick Width"].default_value = 0.16
    brick.inputs["Row Height"].default_value = 0.2
    brick.inputs["Bias"].default_value = 0.0
    brick.inputs["Color1"].default_value = (*COL["shingle"], 1)
    brick.inputs["Color2"].default_value = (*COL["shingle_pale"], 1)
    brick.inputs["Mortar"].default_value = (*COL["shingle_dark"], 1)
    link(mp.outputs["Vector"], brick.inputs["Vector"])
    grain = noise_ramp(nt, coord, 3.0, 5.0, (0.35, 0.75), (0.65, 1.1), stretch=(6, 6, 6), rough=0.6)
    moss = noise_ramp(nt, coord, 0.7, 3.0, (0.5, 1.0), (0.7, 0.75))
    out = multiply(nt, brick.outputs["Color"], [grain.outputs["Color"], moss.outputs["Color"]])
    link(out, nt.nodes["Principled BSDF"].inputs["Base Color"])
    return mat


def straw_material(name, col):
    """Thatch or hay: straw streaks down the slope (fine across x), darker blotches, moss on a roof's top."""
    mat, nt = fresh("village_" + name)
    coord = nt.nodes.new("ShaderNodeTexCoord")
    streak = noise_ramp(nt, coord, 2.0, 5.0, (0.32, 0.0), (0.68, 1.0), stretch=(16, 2.0, 2.0), rough=0.7)
    out = colour_ramp(nt, streak.outputs["Color"], [(0.0, COL[col + "_dark"]), (0.5, COL[col]), (1.0, COL[col + "_pale"])])
    blotch = noise_ramp(nt, coord, 0.9, 3.0, (0.35, 0.7), (0.65, 1.08))
    out = multiply(nt, out, [blotch.outputs["Color"]])
    if col == "thatch":
        moss = noise_ramp(nt, coord, 0.6, 3.0, (0.55, 0.0), (0.65, 1.0))
        mix = nt.nodes.new("ShaderNodeMix")
        mix.data_type = "RGBA"
        top = colour_ramp(nt, normal_z(nt), [(0.7, (0.0,) * 3), (0.85, (1.0,) * 3)])
        amount = multiply(nt, moss.outputs["Color"], [top])
        sep = nt.nodes.new("ShaderNodeSeparateColor")
        nt.links.new(amount, sep.inputs[0])
        nt.links.new(sep.outputs[0], mix.inputs["Factor"])
        nt.links.new(out, mix.inputs["A"])
        mix.inputs["B"].default_value = (*COL["thatch_moss"], 1)
        out = mix.outputs["Result"]
    nt.links.new(out, nt.nodes["Principled BSDF"].inputs["Base Color"])
    return mat


def flat_material(name, col, speckle=0.15, glow=None):
    """One colour with a faint noise; `glow`: a second colour in patches (the embers)."""
    mat, nt = fresh("village_" + name)
    coord = nt.nodes.new("ShaderNodeTexCoord")
    if glow:
        patch = noise_ramp(nt, coord, 6.0, 4.0, (0.5, 0.0), (0.68, 1.0))
        out = colour_ramp(nt, patch.outputs["Color"], [(0.0, COL[col]), (1.0, COL[glow])])
    else:
        spot = noise_ramp(nt, coord, 5.0, 4.0, (0.3, 1 - speckle), (0.7, 1 + speckle))
        rgb = nt.nodes.new("ShaderNodeRGB")
        rgb.outputs[0].default_value = (*COL[col], 1)
        out = multiply(nt, rgb.outputs[0], [spot.outputs["Color"]])
    nt.links.new(out, nt.nodes["Principled BSDF"].inputs["Base Color"])
    return mat


def materials():
    M = {"wood_" + a: wood_material(a) for a in "xyz"}
    M.update({"planks_" + a: planks_material(a) for a in "xyz"})
    M.update({"shingle_" + a: shingle_material(a) for a in "xy"})
    M.update({
        "thatch": straw_material("thatch", "thatch"),
        "hay": straw_material("hay", "hay"),
        "rock": field.rock_material(),
        "trim": flat_material("trim", "trim", 0.1),
        "pane": flat_material("pane", "pane", 0.3),
        "iron": flat_material("iron", "iron", 0.25),
        "leather": flat_material("leather", "leather", 0.25),
        "ember": flat_material("ember", "ember", glow="ember_glow"),
        "water": flat_material("water", "water", 0.2),
    })
    return M


# ---------------------------------------------------------------- geometry helpers


def _face(faces, fuv, verts, f, uvs, expected):
    o = orient(verts, f, expected)
    faces.append(o)
    fuv.append(uvs if o is f else uvs[::-1])


def slab(c, ex, ey, ez, nu=1, nv=1, bump=None):
    """A box round c, its half-extents the vectors ex, ey, ez (any directions); its +ez face split into nu x nv quads
    and lifted along ez by bump(u, v) metres (u, v from -1 to 1)."""
    c, ex, ey, ez = V(c), V(ex), V(ey), V(ez)
    up = ez.normalized()
    verts, faces, fuv = [], [], []

    def grid(sign, lift):
        base = len(verts)
        for i in range(nu + 1):
            u = -1 + 2 * i / nu
            for j in range(nv + 1):
                v = -1 + 2 * j / nv
                p = c + ex * u + ey * v + ez * sign
                if lift and bump:
                    p = p + up * bump(u, v)
                verts.append(p)
        return base

    top, bot = grid(1, True), grid(-1, False)
    at = lambda base, i, j: base + i * (nv + 1) + j  # noqa: E731
    lu, lv = 2 * ex.length, 2 * ey.length
    for i in range(nu):
        for j in range(nv):
            q = [(i, j), (i + 1, j), (i + 1, j + 1), (i, j + 1)]
            uvs = [(a / nu * lu, b / nv * lv) for a, b in q]
            _face(faces, fuv, verts, [at(top, a, b) for a, b in q], uvs, up)
            _face(faces, fuv, verts, [at(bot, a, b) for a, b in q], uvs, -up)
    ring = [(i, 0) for i in range(nu)] + [(nu, j) for j in range(nv)] + [(i, nv) for i in range(nu, 0, -1)] + \
        [(0, j) for j in range(nv, 0, -1)]
    for k, (a, b) in enumerate(ring):
        a2, b2 = ring[(k + 1) % len(ring)]
        f = [at(top, a, b), at(top, a2, b2), at(bot, a2, b2), at(bot, a, b)]
        mid = (verts[f[2]] + verts[f[3]]) / 2 - c
        out = mid - up * mid.dot(up)
        _face(faces, fuv, verts, f, [(0, 0), (1, 0), (1, 1), (0, 1)], out)
    return verts, faces, fuv


def box(c, size):
    """An axis-aligned box: its middle and its full sizes."""
    return slab(c, (size[0] / 2, 0, 0), (0, size[1] / 2, 0), (0, 0, size[2] / 2))


def log(p0, p1, r, n=8):
    """A round log from p0 to p1, its ends cut flat."""
    d = (V(p1) - V(p0)).normalized()
    ref = V((0, 0, 1)) if abs(d.z) < 0.9 else V((1, 0, 0))
    return tube([(p0, r, r), (p1, r, r)], sub=1, n=n, ref=ref)


def extrude(points, o, eu, ev, thick):
    """A flat piece: the polygon `points` (u, v) on the plane o + eu u + ev v, `thick` across it (centred)."""
    o, eu, ev = V(o), V(eu), V(ev)
    en = eu.cross(ev).normalized()
    n = len(points)
    area = sum(points[k][0] * points[(k + 1) % n][1] - points[(k + 1) % n][0] * points[k][1] for k in range(n))
    if area < 0:
        points = points[::-1]
    verts = [o + eu * u + ev * v + en * (s * thick / 2) for s in (1, -1) for u, v in points]
    faces, fuv = [list(range(n)), list(range(2 * n - 1, n - 1, -1))], [list(points), list(points[::-1])]
    for k in range(n):
        k2 = (k + 1) % n
        e = verts[k2] - verts[k]
        _face(faces, fuv, verts, [k, k2, k2 + n, k + n], [(0, 0), (1, 0), (1, 1), (0, 1)], e.cross(en))
    return verts, faces, fuv


def turn_z(geo, deg, offset=(0, 0, 0)):
    """geo turned round Z by deg (anticlockwise from above), then moved."""
    c, s = math.cos(math.radians(deg)), math.sin(math.radians(deg))
    off = V(offset)
    return transform(geo, lambda p: V((p.x * c - p.y * s, p.x * s + p.y * c, p.z)) + off)


def stone(b, M, centre, radii, seed, amp=0.1):
    geo = ellipsoid(centre, radii, n=10, rings=6)
    b.add(lumpy(geo, centre, amp, 1.8, seed, flat=0.9), M["rock"], "root", "rock")


# ---------------------------------------------------------------- building parts

# A wall by its name: (the point at `along` metres along it, `out` metres outwards, z up; its along and outward axes).
def wall_point(wall, W, D, along, out, z):
    if wall == "front":
        return V((along, -D / 2 - out, z))
    if wall == "back":
        return V((-along, D / 2 + out, z))
    if wall == "left":
        return V((-W / 2 - out, -along, z))
    return V((W / 2 + out, along, z))


def wall_axes(wall):
    """(along, outward, the wood axis of logs along it)."""
    return {"front": (V((1, 0, 0)), V((0, -1, 0)), "x"), "back": (V((-1, 0, 0)), V((0, 1, 0)), "x"),
            "left": (V((0, -1, 0)), V((-1, 0, 0)), "y"), "right": (V((0, 1, 0)), V((1, 0, 0)), "y")}[wall]


def log_walls(b, M, W, D, h, z0=0.15, walls=("front", "back", "left", "right"), holes=None, gable=None, seed=1,
              r=LOG_R, ext=EXT):
    """Log walls round a W x D floor (the log centres on its edges) from z0 up to h; holes = {wall: [(a0, a1, z0,
    z1)]} cut from the logs (a along the wall from its middle); gable = (pitch, roof underside at the side walls' line)
    carries the side walls up as gables. Returns the top of the highest course of the front and back walls."""
    rnd = random.Random(seed)
    holes = holes or {}
    step = 2 * r * 0.9
    top = z0
    for wall in walls:
        along, _, axis = wall_axes(wall)
        half = (W if axis == "x" else D) / 2 + ext
        zc = z0 + r + (step / 2 if axis == "y" else 0.0)
        while zc + r <= h + 1e-6:
            cuts = sorted((a0, a1) for a0, a1, hz0, hz1 in holes.get(wall, ()) if zc + r * 0.5 > hz0 and zc - r * 0.5 < hz1)
            cur = -half
            for a0, a1 in cuts + [(half, half)]:
                if a0 > cur + 0.05:
                    rr = r * rnd.uniform(0.92, 1.06)
                    b.add(log(wall_point(wall, W, D, cur, 0, zc), wall_point(wall, W, D, a0, 0, zc), rr), M["wood_" + axis], "root", "log")
                cur = max(cur, a1)
            if axis == "x":
                top = max(top, zc + r)
            zc += step
    if gable:
        pitch, under = gable
        for wall in walls:
            if wall_axes(wall)[2] != "y":
                continue
            zc = z0 + r + step / 2
            while zc + r <= h + 1e-6:
                zc += step
            while True:
                half = D / 2 + r - (zc + r - under) / math.tan(pitch)
                if half < 0.15:
                    break
                b.add(log(wall_point(wall, W, D, -half, 0, zc), wall_point(wall, W, D, half, 0, zc), r * rnd.uniform(0.92, 1.04)),
                      M["wood_y"], "root", "log")
                zc += step
    return top


def sill_stones(b, M, W, D, seed, z=0.05, size=0.22):
    """Stones under the bottom logs: at the corners and every ~2 m along the walls."""
    rnd = random.Random(seed)
    k = 0
    for xs, ys, n in ((W, D, max(1, round(W / 2))), (D, W, max(1, round(D / 2)))):
        for i in range(n + 1):
            a = -xs / 2 + xs * i / n
            for side in (-1, 1):
                p = (a, side * ys / 2) if xs == W else (side * ys / 2, a)
                k += 1
                s = size * rnd.uniform(0.85, 1.2)
                stone(b, M, (p[0], p[1], z), (s * 1.3, s * 1.2, s), seed * 31 + k)


def door(b, M, wall, W, D, a0, a1, z0, z1, r=LOG_R, leaves=1):
    """A plank door filling the opening (a0..a1, z0..z1) of a log wall, framed by boards."""
    along, out, axis = wall_axes(wall)
    pk = M["planks_" + axis]
    wood = M["wood_z"]
    mid = (a0 + a1) / 2
    width = (a1 - a0) / leaves
    for k in range(leaves):
        c = wall_point(wall, W, D, a0 + width * (k + 0.5), -0.02, (z0 + z1) / 2)
        b.add(slab(c, along * (width / 2 - 0.01), out * 0.03, V((0, 0, (z1 - z0) / 2))), pk, "root", "door")
        # A brace across the leaf, outside.
        for zz in (z0 + 0.3, z1 - 0.3):
            cb = wall_point(wall, W, D, a0 + width * (k + 0.5), 0.03, zz)
            b.add(slab(cb, along * (width / 2 - 0.05), out * 0.025, V((0, 0, 0.06))), M["wood_" + axis], "root", "door")
    frame(b, M, wall, W, D, a0, a1, z0, z1, r, wood, sill=False)
    return mid


def frame(b, M, wall, W, D, a0, a1, z0, z1, r, wood, sill=True, trim=None):
    """Boards round an opening: jambs, a lintel, a sill; through the wall's depth."""
    along, out, axis = wall_axes(wall)
    depth = r + 0.05
    m = trim or wood
    for a in (a0 - 0.05, a1 + 0.05):
        c = wall_point(wall, W, D, a, 0, (z0 + z1) / 2 + 0.03)
        b.add(slab(c, along * 0.05, out * depth, V((0, 0, (z1 - z0) / 2 + 0.09))), m, "root", "frame")
    c = wall_point(wall, W, D, (a0 + a1) / 2, 0, z1 + 0.06)
    b.add(slab(c, along * ((a1 - a0) / 2 + 0.12), out * depth, V((0, 0, 0.06))), trim or M["wood_" + axis], "root", "frame")
    if sill:
        c = wall_point(wall, W, D, (a0 + a1) / 2, 0.04, z0 - 0.04)
        b.add(slab(c, along * ((a1 - a0) / 2 + 0.12), out * (depth + 0.04), V((0, 0, 0.04))), trim or M["wood_" + axis], "root", "frame")


def window(b, M, wall, W, D, a, z0, w=0.6, hgt=0.6, r=LOG_R):
    """A small window at `a` along a log wall: a dark pane, a pale frame with a cross bar, open plank shutters."""
    along, out, axis = wall_axes(wall)
    a0, a1, z1 = a - w / 2, a + w / 2, z0 + hgt
    c = wall_point(wall, W, D, a, -0.02, (z0 + z1) / 2)
    b.add(slab(c, along * (w / 2), out * 0.03, V((0, 0, hgt / 2))), M["pane"], "root", "pane")
    frame(b, M, wall, W, D, a0, a1, z0, z1, r, M["wood_z"], trim=M["trim"])
    for cc, ea, ez in ((wall_point(wall, W, D, a, 0.02, (z0 + z1) / 2), along * 0.025, V((0, 0, hgt / 2))),
                       (wall_point(wall, W, D, a, 0.02, (z0 + z1) / 2), along * (w / 2), V((0, 0, 0.025)))):
        b.add(slab(cc, ea, out * 0.02, ez), M["trim"], "root", "frame")
    for side in (-1, 1):
        c = wall_point(wall, W, D, a + side * (w / 2 + 0.1 + w / 4), r + 0.04, (z0 + z1) / 2)
        b.add(slab(c, along * (w / 4), out * 0.02, V((0, 0, hgt / 2 + 0.04))), M["planks_" + axis], "root", "shutter")
    return a0, a1, z0, z1


HORSE = [(0.0, -0.13), (0.3, -0.13), (0.31, -0.26), (0.34, -0.4), (0.4, -0.5), (0.47, -0.48), (0.5, -0.36),
         (0.52, -0.18), (0.56, -0.04), (0.66, 0.1), (0.54, 0.1), (0.46, 0.14), (0.3, 0.13), (0.0, 0.13)]
# A horse head carved at a wind board's end: (along it, across it) metres, the neck going on from the board, the head
# bowed outwards (-across: away from the roof), an ear up.


def gable_roof(b, M, length, half_d, z_eave, pitch, kind, ov_front=0.5, ov_back=0.5, ends=(-1, 1), heads=True, mat_axis="x",
               place=None):
    """A gable roof, its ridge along x over y = 0, `length` long; its underside at z_eave above the lines y = +-half_d,
    rising at `pitch` (radians) to the ridge, the eaves overhanging by ov_front (-y) and ov_back (+y). kind: thatch or
    shingle. Wind boards (and horse heads) at the gable ends x = +-length/2 in `ends`. place(geo) moves the parts
    (a roof turned round Z). Returns the ridge's top z."""
    place = place or (lambda g: g)
    t = 0.4 if kind == "thatch" else 0.1
    tp, cp, sp = math.tan(pitch), math.cos(pitch), math.sin(pitch)
    z_r = z_eave + half_d * tp
    mat = M["thatch"] if kind == "thatch" else M["shingle_" + mat_axis]
    for side, ov in ((-1, ov_front), (1, ov_back)):
        s = V((0, side * cp, -sp))  # down the slope
        n = V((0, side * sp, cp))  # outwards
        start = -t * sp  # past the ridge, under the other slab
        ls = (half_d + ov) / cp - start
        c = V((0, 0, z_r)) + s * (start + ls / 2) + n * (t / 2)
        nu, nv = (max(2, round(length / 0.5)), max(2, round(ls / 0.5))) if kind == "thatch" else (1, 1)
        seed = V((side * 5.3, 1.7, 0.0))

        def bump(u, v, seed=seed, ls=ls):
            p = V((u * length * 0.6, v * ls * 0.6, 0)) + seed
            edge = 1 - min(1.0, (1 - abs(u)) * length * 2, (1 - v) * ls * 2)  # thinner at the edges, the eave's lip
            return 0.07 * noise.noise(p) + 0.03 * noise.noise(p * 3.1) - 0.06 * max(0.0, edge)

        b.add(place(slab(c, V((length / 2, 0, 0)), s * (ls / 2), n * (t / 2), nu, nv, bump if kind == "thatch" else None)),
              mat, "root", "roof")
    top = z_r + t / cp
    if kind == "thatch":
        b.add(place(tube([((-length / 2 - 0.05, 0, top - 0.12), 0.24, 0.2), ((length / 2 + 0.05, 0, top - 0.12), 0.24, 0.2)],
                         sub=1, n=10, ref=V((0, 0, 1)))), M["thatch"], "root", "roof")
        top += 0.08
    else:
        b.add(place(log((-length / 2 - 0.1, 0, top - 0.02), (length / 2 + 0.1, 0, top - 0.02), 0.1)), M["wood_" + mat_axis], "root", "roof")
        top += 0.08
    if not heads:
        return top
    wb_w = t + 0.18  # wind board width (across the slope)
    for end in ends:
        x = end * (length / 2 + 0.03)
        for side, ov in ((-1, ov_front), (1, ov_back)):
            s = V((0, side * cp, -sp))
            n = V((0, side * sp, cp))
            ls = (half_d + ov) / cp
            up = V((0, 0, z_r)) + n * (t / 2 + 0.04)  # the board's middle line at the ridge
            past = 0.42  # past the ridge, crossing the other board
            xx = x + side * 0.025
            c = up + s * ((ls - past) / 2) + V((xx, 0, 0))
            b.add(place(slab(c, s * ((ls + past) / 2), n * (wb_w / 2), V((0.022, 0, 0)))), M["wood_" + ("y" if mat_axis == "x" else "x")],
                  "root", "board")
            tip = up - s * past + V((xx, 0, 0))
            k = wb_w / 0.26
            pts = [(a * k, v * k) for a, v in HORSE]
            b.add(place(extrude(pts, tip, -s, n, 0.044)), M["wood_z"], "root", "horse")
    return top


def log_house(b, M, W, D, h, pitch, kind, doors=((0.0, 0.9, 1.75),), windows=(), seed=1, ov=(0.6, 0.6, 0.5),
              z0=0.15, heads=True):
    """A log house: walls W x D up to h, a gable roof (ridge along x), doors (a, width, height) and windows
    ((wall, a, z0)) in its walls. Returns (wall top, ridge top)."""
    holes = {}
    for a, w, hg in doors:
        holes.setdefault("front", []).append((a - w / 2, a + w / 2, z0 - 0.1, z0 + hg))
    for wall, a, wz in windows:
        holes.setdefault(wall, []).append((a - 0.3, a + 0.3, wz, wz + 0.6))
    top = log_walls(b, M, W, D, h, z0=z0, holes=holes, gable=(pitch, h), seed=seed)
    for a, w, hg in doors:
        door(b, M, "front", W, D, a - w / 2, a + w / 2, z0, z0 + hg, leaves=2 if w > 1.3 else 1)
    for wall, a, wz in windows:
        window(b, M, wall, W, D, a, wz)
    sill_stones(b, M, W, D, seed)
    ridge = gable_roof(b, M, W + 2 * EXT + 2 * ov[2], D / 2 + LOG_R, top, pitch, kind, ov[0], ov[1], heads=heads)
    return top, ridge


# ---------------------------------------------------------------- the models


def build_log_house(b, M):
    log_house(b, M, 6.0, 4.5, 2.4, math.radians(45), "thatch", windows=(("front", -1.8, 1.0), ("front", 1.8, 1.0),
                                                                          ("left", 0.0, 1.0)), seed=1)


def build_log_house_small(b, M):
    log_house(b, M, 4.6, 3.8, 2.2, math.radians(47), "thatch", doors=((0.0, 0.85, 1.7),), windows=(("front", 1.4, 0.95),),
              seed=2)


def build_log_house_shingle(b, M):
    log_house(b, M, 7.0, 5.0, 2.5, math.radians(42), "shingle", doors=((0.0, 0.9, 1.75),),
              windows=(("front", -2.0, 1.0), ("front", 2.0, 1.0), ("left", 0.0, 1.0), ("right", 0.0, 1.0)), seed=3)


def build_log_house_elder(b, M):
    W, D = 9.0, 6.0
    log_house(b, M, W, D, 2.7, math.radians(42), "shingle", doors=((0.0, 1.0, 1.85),),
              windows=(("front", -2.6, 1.05), ("front", 2.6, 1.05), ("left", -1.0, 1.05), ("left", 1.2, 1.05),
                       ("right", 0.0, 1.05), ("back", -2.0, 1.05), ("back", 2.0, 1.05)), seed=4, ov=(0.7, 0.7, 0.5))
    # The porch (prieangis): a plank floor a step up, two posts at its front, its own gable roof turned to face out.
    pw, pd = 2.6, 2.0
    y0, y1 = -D / 2 - LOG_R, -D / 2 - LOG_R - pd
    b.add(box((0, (y0 + y1) / 2, 0.3 - 0.15 - SINK / 2), (pw + 0.2, pd, 0.3 + SINK)), M["planks_y"], "root", "deck")
    post_h = 2.25
    for x in (-pw / 2, pw / 2):
        b.add(log((x, y1 + 0.12, 0.3), (x, y1 + 0.12, post_h + 0.1), 0.09), M["wood_z"], "root", "post")
        b.add(log((x, y0 - 0.1, 0.3), (x, y0 - 0.1, post_h + 0.1), 0.09), M["wood_z"], "root", "post")
        b.add(log((x, y0, post_h + 0.05), (x, y1 - 0.1, post_h + 0.05), 0.08), M["wood_y"], "root", "beam")
    b.add(log((-pw / 2 - 0.1, y1 + 0.12, post_h + 0.05), (pw / 2 + 0.1, y1 + 0.12, post_h + 0.05), 0.08), M["wood_x"], "root", "beam")
    # A low rail along the porch's sides.
    for x in (-pw / 2, pw / 2):
        b.add(log((x, y0, 0.95), (x, y1 + 0.12, 0.95), 0.05), M["wood_y"], "root", "rail")
    # Its roof: built along x, turned to run along y out of the front wall.
    length = pd + 0.9

    def place(geo):
        return turn_z(geo, 90, (0, y0 - length / 2 + 0.45, 0))

    gable_roof(b, M, length, pw / 2 + 0.1, post_h + 0.13, math.radians(45), "shingle", 0.35, 0.35, ends=(-1,), mat_axis="y",
               place=place)


def build_smithy(b, M):
    W, D, h = 6.0, 5.0, 2.5
    pitch = math.radians(40)
    top = log_walls(b, M, W, D, h, walls=("back", "left", "right"), gable=(pitch, h), seed=5)
    # The front: a beam on two posts carries the roof.
    for x in (-W / 2 + 0.05, W / 2 - 0.05):
        b.add(log((x, -D / 2, -SINK), (x, -D / 2, top), 0.12), M["wood_z"], "root", "post")
    b.add(log((-W / 2 - EXT, -D / 2, top - 0.12), (W / 2 + EXT, -D / 2, top - 0.12), 0.13), M["wood_x"], "root", "beam")
    sill_stones(b, M, W, D, 5)
    gable_roof(b, M, W + 2 * EXT + 1.0, D / 2 + LOG_R, top, pitch, "shingle", 0.9, 0.5)
    # The forge: a stone hearth against the back wall, embers on it, a few stones round its rim.
    fx, fy = -1.2, D / 2 - 0.85
    b.add(slab((fx, fy, 0.4 - SINK / 2), (0.7, 0, 0), (0, 0.55, 0), (0, 0, 0.4 + SINK / 2)), M["rock"], "root", "forge")
    for k in range(9):
        a = 2 * math.pi * k / 9
        stone(b, M, (fx + 0.6 * math.cos(a), fy + 0.45 * math.sin(a), 0.82), (0.14, 0.12, 0.09), 60 + k, amp=0.15)
    b.add(slab((fx, fy, 0.82), (0.5, 0, 0), (0, 0.36, 0), (0, 0, 0.04), 4, 4,
               lambda u, v: 0.05 * max(0.0, noise.noise(V((u * 3, v * 3, 2.0))))), M["ember"], "root", "embers")
    # The bellows: two boards and the leather between, by the hearth's side.
    bx = fx - 1.15
    for zz in (0.55, 0.85):
        b.add(slab((bx, fy, zz), (0.28, 0, 0), (0, 0.42, 0), (0, 0, 0.02)), M["planks_y"], "root", "bellows")
    b.add(slab((bx, fy + 0.05, 0.7), (0.25, 0, 0), (0, 0.35, 0), (0, 0, 0.13)), M["leather"], "root", "bellows")
    for x in (bx - 0.2, bx + 0.2):
        b.add(log((x, fy - 0.3, -SINK), (x, fy - 0.3, 0.55), 0.04), M["wood_z"], "root", "bellows")
        b.add(log((x, fy + 0.3, -SINK), (x, fy + 0.3, 0.55), 0.04), M["wood_z"], "root", "bellows")
    # The anvil on a stump, a water tub by it.
    ax, ay = 0.8, 0.2
    b.add(tube([((ax, ay, -SINK), 0.3, 0.3), ((ax, ay, 0.5), 0.27, 0.27)], sub=1, n=10, ref=V((1, 0, 0))), M["wood_z"], "root", "stump")
    b.add(box((ax, ay, 0.58), (0.36, 0.2, 0.16)), M["iron"], "root", "anvil")
    b.add(box((ax, ay, 0.71), (0.5, 0.24, 0.1)), M["iron"], "root", "anvil")
    b.add(tube([((ax + 0.25, ay, 0.71), 0.08, 0.05), ((ax + 0.52, ay, 0.73), 0.01, 0.01)], sub=1, n=8, ref=V((0, 0, 1))),
          M["iron"], "root", "anvil")
    tx, ty = 2.0, 0.9
    b.add(tube([((tx, ty, -SINK), 0.36, 0.36), ((tx, ty, 0.55), 0.38, 0.38)], sub=1, n=12, ref=V((1, 0, 0)), caps=(True, False)),
          M["planks_x"], "root", "tub")
    b.add(tube([((tx, ty, 0.5), 0.35, 0.35), ((tx, ty, 0.5), 0.35, 0.35)], sub=1, n=12, ref=V((1, 0, 0))), M["water"], "root", "tub")
    b.add(ellipsoid((tx, ty, 0.48), (0.35, 0.35, 0.02), n=12, rings=3), M["water"], "root", "tub")


def build_tavern(b, M):
    log_house(b, M, 12.0, 6.5, 2.7, math.radians(40), "shingle", doors=((0.0, 1.7, 1.9),),
              windows=(("front", -4.0, 1.05), ("front", -2.2, 1.05), ("front", 2.2, 1.05), ("front", 4.0, 1.05),
                       ("back", -3.0, 1.05), ("back", 3.0, 1.05), ("left", 0.0, 1.05), ("right", 1.0, 1.05)),
              seed=6, ov=(0.8, 0.7, 0.5))
    # A bench either side of the door.
    for x in (-1.5, 1.5):
        y = -6.5 / 2 - LOG_R - 0.3
        b.add(box((x, y, 0.45), (1.1, 0.3, 0.06)), M["planks_y"], "root", "bench")
        for dx in (-0.45, 0.45):
            b.add(box((x + dx, y, 0.2 - SINK / 2), (0.08, 0.24, 0.45 + SINK)), M["wood_z"], "root", "bench")


def build_granary(b, M):
    W, D, z0, h = 5.0, 3.6, 0.5, 2.8
    pitch = math.radians(35)
    # The stones it stands on.
    rnd = random.Random(7)
    for x in (-W / 2, 0.0, W / 2):
        for y in (-D / 2, D / 2):
            stone(b, M, (x, y, 0.12), (0.35, 0.3, 0.38 * rnd.uniform(0.95, 1.05)), 70 + int(x * 3 + y * 7))
    door_w, door_h = 0.9, 1.55
    holes = {"front": [(-door_w / 2, door_w / 2, z0 - 0.1, z0 + door_h)]}
    top = log_walls(b, M, W, D, h, z0=z0, holes=holes, gable=(pitch, h), seed=7)
    door(b, M, "front", W, D, -door_w / 2, door_w / 2, z0, z0 + door_h)
    # The gallery: a plank floor on stones in front, carved posts under the long eave, a low rail.
    gd = 1.4
    y0, y1 = -D / 2 - LOG_R, -D / 2 - LOG_R - gd
    b.add(box((0, (y0 + y1) / 2, z0 - 0.06), (W + 2 * EXT, gd, 0.12)), M["planks_y"], "root", "deck")
    for x in (-W / 2, -W / 6, W / 6, W / 2):
        stone(b, M, (x, y1 + 0.15, 0.12), (0.22, 0.2, 0.35), 80 + int(x * 10))
        zt = top - (y0 - (y1 + 0.15)) * math.tan(pitch) - 0.05
        b.add(tube([((x, y1 + 0.15, z0), 0.09, 0.09), ((x, y1 + 0.15, (z0 + zt) / 2), 0.065, 0.065), ((x, y1 + 0.15, zt - 0.2), 0.09, 0.09),
                    ((x, y1 + 0.15, zt), 0.07, 0.07)], sub=3, n=8, ref=V((1, 0, 0))), M["wood_z"], "root", "post")
    b.add(log((-W / 2 - EXT, y1 + 0.15, z0 + 0.75), (W / 2 + EXT, y1 + 0.15, z0 + 0.75), 0.05), M["wood_x"], "root", "rail")
    zt = top - (y0 - (y1 + 0.15)) * math.tan(pitch)
    b.add(log((-W / 2 - EXT - 0.3, y1 + 0.15, zt - 0.05), (W / 2 + EXT + 0.3, y1 + 0.15, zt - 0.05), 0.09), M["wood_x"], "root", "beam")
    gable_roof(b, M, W + 2 * EXT + 1.0, D / 2 + LOG_R, top, pitch, "shingle", gd + 0.5, 0.5)


def build_barn(b, M):
    W, D, h = 10.0, 7.0, 3.2
    pitch = math.radians(48)
    t = 0.06
    # The frame: corner and middle posts, sill and top beams.
    for x in (-W / 2, -W / 4, 0.0, W / 4, W / 2):
        for y in (-D / 2, D / 2):
            if x == 0.0 and y < 0:
                continue  # the door
            b.add(box((x, y, (h - SINK) / 2), (0.2, 0.2, h + SINK)), M["wood_z"], "root", "post")
    for y in (-D / 2, 0.0, D / 2):
        for x in (-W / 2, W / 2):
            b.add(box((x, y, (h - SINK) / 2), (0.2, 0.2, h + SINK)), M["wood_z"], "root", "post")
    for y in (-D / 2, D / 2):
        b.add(log((-W / 2 - 0.2, y, h - 0.1), (W / 2 + 0.2, y, h - 0.1), 0.13), M["wood_x"], "root", "beam")
    for x in (-W / 2, W / 2):
        b.add(log((x, -D / 2 - 0.2, h - 0.1), (x, D / 2 + 0.2, h - 0.1), 0.13), M["wood_y"], "root", "beam")
        b.add(log((x, -D / 2 - 0.1, 0.12), (x, D / 2 + 0.1, 0.12), 0.12), M["wood_y"], "root", "sill")
    # The plank walls; the front split round the door.
    dw, dh = 3.2, 2.8
    for y in (-D / 2 - 0.13, D / 2 + 0.13):
        spans = [(-W / 2, W / 2)] if y > 0 else [(-W / 2, -dw / 2), (dw / 2, W / 2)]
        for a0, a1 in spans:
            b.add(box(((a0 + a1) / 2, y, (h - 0.05 - SINK) / 2), (a1 - a0 + 0.2, t, h - 0.05 + SINK)), M["planks_x"], "root", "wall")
        b.add(log((-W / 2 - 0.2, y, 0.12), (W / 2 + 0.2, y, 0.12), 0.12), M["wood_x"], "root", "sill")
    b.add(box((0, -D / 2 - 0.13, (h + dh) / 2), (dw + 0.2, t, h - dh)), M["planks_x"], "root", "wall")
    for x in (-W / 2 - 0.13, W / 2 + 0.13):
        b.add(box((x, 0, (h - 0.05 - SINK) / 2), (t, D + 0.2, h - 0.05 + SINK)), M["planks_y"], "root", "wall")
        # The plank gable: a triangle under the roof.
        rise = (D / 2 + 0.2) * math.tan(pitch)
        pts = [(-(D / 2 + 0.2), 0.0), (D / 2 + 0.2, 0.0), (0.0, rise)]
        b.add(extrude(pts, (x, 0, h), (0, 1, 0), (0, 0, 1), t), M["planks_y"], "root", "gable")
    # The doors: two plank leaves, a Z of boards on each, the frame round them.
    for k in (-1, 1):
        cx = k * dw / 4
        b.add(box((cx, -D / 2 - 0.12, dh / 2), (dw / 2 - 0.02, t, dh)), M["planks_x"], "root", "door")
        for zz in (0.35, dh - 0.35):
            b.add(box((cx, -D / 2 - 0.17, zz), (dw / 2 - 0.1, 0.04, 0.14)), M["wood_x"], "root", "door")
        ang = math.atan2(dh - 0.7, dw / 2 - 0.2)
        b.add(slab((cx, -D / 2 - 0.17, dh / 2), V((math.cos(ang), 0, math.sin(ang) * k)) * ((dh - 0.7) / math.sin(ang) / 2),
                   V((0, 0.02, 0)), V((-math.sin(ang) * k, 0, math.cos(ang))) * 0.07), M["wood_x"], "root", "door")
    for x in (-dw / 2 - 0.08, dw / 2 + 0.08):
        b.add(box((x, -D / 2 - 0.13, dh / 2), (0.16, 0.24, dh + 0.1)), M["wood_z"], "root", "frame")
    b.add(box((0, -D / 2 - 0.13, dh + 0.08), (dw + 0.4, 0.24, 0.16)), M["wood_x"], "root", "frame")
    gable_roof(b, M, W + 1.2, D / 2 + 0.2, h + 0.02, pitch, "thatch", 0.7, 0.7)


def build_well_sweep(b, M):
    rnd = random.Random(9)
    # The crib: a square of logs, the ends crossing.
    s, r = 0.55, 0.09
    for k in range(4):
        z = r + k * 2 * r * 0.9
        for d in (-s, s):
            b.add(log((-s - 0.15, d, z), (s + 0.15, d, z), r * rnd.uniform(0.95, 1.05)), M["wood_x"], "root", "crib")
            b.add(log((d, -s - 0.15, z + r * 0.9), (d, s + 0.15, z + r * 0.9), r * rnd.uniform(0.95, 1.05)), M["wood_y"], "root", "crib")
    b.add(box((0, 0, 0.25), (2 * s - 0.1, 2 * s - 0.1, 0.1)), M["water"], "root", "water")
    # The post with its fork, the sweep pole pivoting in it.
    px = -2.2
    b.add(tube([((px, 0, -SINK), 0.17, 0.17), ((px, 0, 2.6), 0.13, 0.13)], sub=1, n=8, ref=V((1, 0, 0))), M["wood_z"], "root", "post")
    for d in (-1, 1):
        b.add(tube([((px, 0, 2.55), 0.08, 0.08), ((px, d * 0.14, 3.0), 0.06, 0.06), ((px, d * 0.17, 3.25), 0.05, 0.05)], sub=2, n=6,
                   ref=V((1, 0, 0))), M["wood_z"], "root", "fork")
    pivot = V((px, 0, 3.1))
    end = V((0, 0, 4.6))
    tail = pivot + (pivot - end) * 0.55
    b.add(tube([(tail, 0.08, 0.08), (pivot, 0.07, 0.07), (end, 0.045, 0.045)], sub=2, n=7, ref=V((0, 1, 0))), M["wood_x"], "root", "pole")
    b.add(log((px, -0.2, 3.1), (px, 0.2, 3.1), 0.03), M["wood_y"], "root", "pin")
    stone(b, M, (tail.x + 0.1, 0, tail.z - 0.18), (0.22, 0.2, 0.2), 90)
    # The rod hanging from the pole's end, the bucket on it.
    b.add(log(end, (0, 0, 1.25), 0.025, n=6), M["wood_z"], "root", "rod")
    b.add(tube([((0, 0, 0.92), 0.13, 0.13), ((0, 0, 1.2), 0.16, 0.16)], sub=1, n=10, ref=V((1, 0, 0))), M["planks_x"], "root", "bucket")
    b.add(tube([((0, 0, 1.2), 0.16, 0.16), ((0, 0, 1.3), 0.01, 0.01)], sub=1, n=10, ref=V((1, 0, 0)), caps=(False, False)),
          M["iron"], "root", "bucket")


def build_altar(b, M):
    rnd = random.Random(10)
    # Stacked stones: three tiers, each ring smaller.
    k = 0
    for tier, (rad, z, n, sz) in enumerate(((0.75, 0.15, 10, 0.3), (0.55, 0.48, 8, 0.27), (0.3, 0.78, 5, 0.22))):
        for i in range(n):
            a = 2 * math.pi * (i + 0.5 * tier) / n
            k += 1
            s = sz * rnd.uniform(0.85, 1.15)
            stone(b, M, (rad * math.cos(a), rad * math.sin(a), z), (s * 1.2, s, s * 0.85), 100 + k, amp=0.14)
    stone(b, M, (0, 0, 0.55), (0.6, 0.6, 0.45), 120, amp=0.08)
    stone(b, M, (0, 0, 0.92), (0.48, 0.45, 0.1), 121, amp=0.05)
    # Charred logs in a cross, embers between.
    for a in (20, 110, 65):
        d = V((math.cos(math.radians(a)), math.sin(math.radians(a)), 0)) * 0.32
        b.add(log(V((0, 0, 1.06)) - d, V((0, 0, 1.06)) + d, 0.055, n=7), M["ember"], "root", "log")
    b.add(ellipsoid((0, 0, 1.0), (0.3, 0.3, 0.06), n=10, rings=4), M["ember"], "root", "embers")


def build_pier(b, M):
    L, w, deck = 8.0, 1.6, 0.35
    rnd = random.Random(11)
    # Posts in pairs every 2 m, from the deck down into the lake bed.
    for i in range(5):
        y = -0.3 - i * (L - 0.6) / 4
        for x in (-w / 2 + 0.08, w / 2 - 0.08):
            b.add(log((x, y, -2.0), (x + rnd.uniform(-0.03, 0.03), y, deck + 0.12), 0.1 * rnd.uniform(0.9, 1.1), n=8), M["wood_z"], "root",
                  "post")
        b.add(log((-w / 2 - 0.05, y, deck - 0.16), (w / 2 + 0.05, y, deck - 0.16), 0.08), M["wood_x"], "root", "beam")
    for x in (-w / 2 + 0.2, w / 2 - 0.2):
        b.add(log((x, 0.1, deck - 0.09), (x, -L, deck - 0.09), 0.07), M["wood_y"], "root", "beam")
    # The deck: planks across, each a little apart and uneven.
    n = int(L / 0.24)
    for i in range(n):
        y = -0.1 - i * L / n
        b.add(box((rnd.uniform(-0.04, 0.04), y, deck - 0.025 + rnd.uniform(-0.01, 0.01)),
                  (w * rnd.uniform(0.96, 1.04), L / n - 0.02, 0.05)), M["planks_y"], "root", "deck")


def build_palisade(b, M):
    rnd = random.Random(12)
    n, L = 24, 6.0
    for i in range(n):
        x = -L / 2 + (i + 0.5) * L / n
        r = 0.125 * rnd.uniform(0.9, 1.08)
        top = 3.0 + rnd.uniform(-0.15, 0.15)
        y = rnd.uniform(-0.02, 0.02)
        b.add(tube([((x, y, -0.3), r, r), ((x, y, top - 0.35), r * 0.97, r * 0.97), ((x, y, top), 0.02, 0.02)], sub=1, n=8,
                   ref=V((1, 0, 0))), M["wood_z"], "root", "stake")
    for z in (0.9, 2.2):
        b.add(log((-L / 2, 0.2, z), (L / 2, 0.2, z), 0.08), M["wood_x"], "root", "rail")


def build_palisade_gate(b, M):
    gap, tw, th = 3.6, 2.4, 4.0
    for k, side in enumerate((-1, 1)):
        cx = side * (gap / 2 + tw / 2)

        before = len(b.verts)
        holes = {"front": [(-0.12, 0.12, 2.6, 3.1)]}
        top = log_walls(b, M, tw, tw, th, z0=0.1, holes=holes, seed=13 + k, ext=0.2)
        frame(b, M, "front", tw, tw, -0.12, 0.12, 2.6, 3.1, LOG_R, M["wood_z"])
        b.verts[before:] = [p + V((cx, 0, 0)) for p in b.verts[before:]]
        # A short gable roof, its ridge along y (front to back), the horse heads over the front and the back.
        gable_roof(b, M, tw + 0.9, tw / 2 + LOG_R, top, math.radians(45), "shingle", 0.4, 0.4, ends=(-1, 1), mat_axis="y",
                   place=lambda g, cx=cx: turn_z(g, 90, (cx, 0, 0)))
    # The beam over the way, a plank walk on it.
    zb = th - 0.6
    b.add(log((-gap / 2 - 0.3, -0.5, zb), (gap / 2 + 0.3, -0.5, zb), 0.16), M["wood_x"], "root", "beam")
    b.add(log((-gap / 2 - 0.3, 0.5, zb), (gap / 2 + 0.3, 0.5, zb), 0.16), M["wood_x"], "root", "beam")
    b.add(box((0, 0, zb + 0.2), (gap + 0.4, 1.4, 0.08)), M["planks_y"], "root", "walk")
    # Pointed stakes along the walk's front: a parapet.
    for i in range(14):
        x = -gap / 2 + (i + 0.5) * gap / 14
        b.add(tube([((x, -0.75, zb - 0.3), 0.1, 0.1), ((x, -0.75, zb + 1.0), 0.1, 0.1), ((x, -0.75, zb + 1.25), 0.02, 0.02)], sub=1, n=7,
                   ref=V((1, 0, 0))), M["wood_z"], "root", "stake")
    # The gate leaves, swung open inwards (+y) against the towers.
    lw, lh = gap / 2 - 0.05, 3.0
    for side in (-1, 1):
        x = side * (gap / 2 - 0.1)
        b.add(box((x, lw / 2 + 0.05, lh / 2 + 0.05), (0.08, lw, lh)), M["planks_y"], "root", "leaf")
        for zz in (0.5, lh - 0.4):
            b.add(box((x - side * 0.06, lw / 2 + 0.05, zz), (0.04, lw - 0.1, 0.14)), M["wood_y"], "root", "leaf")


def build_haystack(b, M):
    prof = [(0.0, 3.3), (0.25, 3.15), (0.7, 2.5), (1.1, 1.7), (1.4, 0.9), (1.55, 0.35), (1.45, 0.0), (1.4, -SINK), (0.0, -SINK)]
    geo = revolve(prof, 18)  # clockwise: the top down the outside, back up the middle
    b.add(lumpy(geo, (0, 0, 1.2), 0.1, 1.8, 14, flat=1.0), M["hay"], "root", "hay")
    b.add(tube([((0, 0, -SINK), 0.06, 0.06), ((0.02, 0, 3.7), 0.04, 0.04)], sub=1, n=6, ref=V((1, 0, 0))), M["wood_z"], "root", "pole")


BUILDERS = {
    "log_house": build_log_house,
    "log_house_small": build_log_house_small,
    "log_house_shingle": build_log_house_shingle,
    "log_house_elder": build_log_house_elder,
    "smithy": build_smithy,
    "tavern": build_tavern,
    "granary": build_granary,
    "barn": build_barn,
    "well_sweep": build_well_sweep,
    "altar": build_altar,
    "pier": build_pier,
    "palisade": build_palisade,
    "palisade_gate": build_palisade_gate,
    "haystack": build_haystack,
}


# ---------------------------------------------------------------- build and export


def build(bake=True, tex_dir=None, only=None):
    """Returns {name: obj}; each obj gets obj["texture"] = image name when baked."""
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
        obj = common.finish_mesh(b, coll, name)
        obj.data.set_sharp_from_angle(angle=math.radians(60))
        obj.location = (k * SPACING, 0, 0)
        common.uv_unwrap(obj, b.tags)
        if bake:
            out = tex_dir or bpy.app.tempdir or "/tmp"
            tex = common.bake_texture(obj, os.path.join(out, "%s.png" % name), TEX_SIZE.get(name, 1024), name, ao_distance=0.6)
            common.use_baked_material(obj, tex)
            obj["texture"] = tex.name
        objs[name] = obj
    for name, obj in objs.items():
        (x0, x1), (y0, y1), (z0, z1) = trees.extents(obj)
        print("{}: {} verts, {} tris, x {:.2f}..{:.2f}, y {:.2f}..{:.2f}, z {:.2f}..{:.2f} (m)".format(
            name, len(obj.data.vertices), common.tri_count(obj), x0, x1, y0, y1, z0, z1))
    return objs


def export(objs, models_dir=None):
    models_dir = models_dir or os.path.join(REPO, "media", "models", "decor")
    os.makedirs(models_dir, exist_ok=True)
    p = os.path.join(REPO, "tools", "blender", "md3_export.py")
    g = {"__file__": p, "__name__": "md3_export"}
    exec(open(p).read(), g)
    for name, obj in objs.items():
        loc = obj.location.copy()
        obj.location = (0, 0, 0)
        bpy.context.view_layer.update()
        g["export_md3"](obj, os.path.join(models_dir, "%s.md3" % name), 0, 0)
        obj.location = loc
    bpy.context.view_layer.update()


def review(out_dir, objs):
    """Workbench renders of each from the front-left, low (eye height) and from above, framed on its size."""
    os.makedirs(out_dir, exist_ok=True)
    scene = bpy.context.scene
    scene.render.engine = "BLENDER_WORKBENCH"
    scene.display.shading.light = "STUDIO"
    scene.display.shading.color_type = "TEXTURE"
    scene.render.resolution_x, scene.render.resolution_y = 640, 480
    cam = bpy.data.objects.get("village_cam") or bpy.data.objects.new("village_cam", bpy.data.cameras.new("village_cam"))
    if cam.name not in scene.collection.objects:
        scene.collection.objects.link(cam)
    scene.camera = cam
    cam.data.lens = 35
    for name, obj in objs.items():
        (x0, x1), (y0, y1), (z0, z1) = trees.extents(obj)
        size = max(x1 - x0, y1 - y0, z1 - z0)
        target = obj.location + V(((x0 + x1) / 2, (y0 + y1) / 2, max(0.5, (z0 + z1) / 2 * 0.8)))
        for yaw, elev in ((25, 8), (-40, 35), (160, 20)):
            d = V((math.sin(math.radians(yaw)) * math.cos(math.radians(elev)), -math.cos(math.radians(yaw)) * math.cos(math.radians(elev)),
                   math.sin(math.radians(elev))))
            cam.location = target + d * (size * 1.35 + 1.0)
            cam.rotation_euler = (-d).to_track_quat("-Z", "Y").to_euler()
            for o in objs.values():
                o.hide_render = o is not obj
            scene.render.filepath = os.path.join(out_dir, "{}_{}_{}.png".format(name, yaw, elev))
            bpy.ops.render.render(write_still=True)
            print("review ->", scene.render.filepath)
    for o in objs.values():
        o.hide_render = False


if __name__ == "__main__" and "--" in sys.argv:
    args = sys.argv[sys.argv.index("--") + 1 :]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    only = args[args.index("--only") + 1].split(",") if "--only" in args else None
    exporting = "--export" in args
    tex_dir = os.path.join(REPO, "media", "textures", "decor")
    if exporting:
        os.makedirs(tex_dir, exist_ok=True)
    objs = build(bake=exporting or "--bake" in args or "--review" in args, tex_dir=tex_dir if exporting else None, only=only)
    if "--review" in args:
        review(args[args.index("--review") + 1], objs)
    if exporting:
        export(objs)
