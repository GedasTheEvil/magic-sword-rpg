"""The duke's castle of stone and brick (plan duke-stone-castle): the grandest seat in the land. Static decor as
village.py: real metres, origin on the ground at the middle of the footprint, the front facing -Y here (+z in the
game's frame), solid exteriors. Its parts and its brick come from order_castle.py; the look is the duke's own.

    MCP:  p = ".../tools/blender/models/duke_castle.py"; g = {"__file__": p, "__name__": "duke_castle"}
          exec(open(p).read(), g); g["build"](bake=False)      # then g["export"](objs)
    CLI:  tools/render.sh -b --python tools/blender/models/duke_castle.py -- [--export] [--bake] [--only duke_gate]
          [--review OUT_DIR [--quick]]

Common look, unlike the Order's (dark brick, pointed arches, square towers, red roofs): a high fieldstone base, warm
red brick over it, white plastered bands and blind arches, every arch round, round towers, glazed roofs in the duke's
red and yellow, his sign (tools/textures/duke_sign.py, the gate with the sun wheel) in gold on red.

The pieces and how they join (decor.tsv has their boxes; the set: tools/map/sets/duke_castle.tsv). The ring between
them stays `palisade`, its ends inside the towers' and the gate's walls:

* duke_gate: the gate house, 8 x 5.4 m, a round-arched passage GATE_W (3.4 m) wide through it, the leaves open against
  its walls. The palisade runs into its sides at y 0.
* duke_tower: a round corner tower, 2.4 m from its middle to the wall (2.6 m at the stone), under a pointed roof. The
  palisade runs into its left and right; its door is on the back (the yard).
* duke_hall: the keep, 9 m square and 28 m high, taller than every church and kremlin tower, a wing of the hall on
  each side; the hall's door in the portal in the middle of its front: at x 0, PORTAL_Y (5.4 m) in front of the middle.
* duke_house: the small house in the yard, 5.6 x 4.8 m, its door in the middle of its front.
"""

import importlib
import math
import os
import sys

from mathutils import Vector as V

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)
import common  # noqa: E402
import order_castle  # noqa: E402
import village  # noqa: E402

importlib.reload(order_castle)  # it reloads common and village
from common import ellipsoid, orient  # noqa: E402
from order_castle import AXES, FOOT, UP, band, block, coping, corbels, foot, leaf, metric, niche, window  # noqa: E402
from trees import fresh, multiply, noise_ramp  # noqa: E402
from village import _face, arch, disc, extrude, log, octagon, raised, ring_frame, sheet, slab  # noqa: E402

COLL = "duke_castle_new"
MODELS = ["duke_gate", "duke_tower", "duke_hall", "duke_house"]
TEX_SIZE = {"duke_house": 1024}  # default 2048
GATE_W, GATE_H = 3.4, 4.5
PORTAL_Y = 5.4
SIDES = 20  # of a round tower
TILE_W, TILE_H = 0.22, 0.24
LATTICE = 9  # the glazed diamonds' period, in tiles

COL = {
    "brick": (0.290, 0.085, 0.045),
    "brick_pale": (0.385, 0.135, 0.070),
    "brick_burnt": (0.100, 0.040, 0.030),
    "joint": (0.42, 0.35, 0.28),
    "moulded": (0.230, 0.064, 0.036),
    "plaster": (0.74, 0.70, 0.61),
    "glass": (0.035, 0.045, 0.055),
    "oak": (0.15, 0.095, 0.055),
    "cloth_red": (0.42, 0.030, 0.026),
    "glazed_red": (0.240, 0.040, 0.025),
    "glazed_red_pale": (0.310, 0.062, 0.033),
    "glazed_red_dark": (0.070, 0.018, 0.012),
    "glazed_yellow": (0.520, 0.310, 0.055),
}


# ---------------------------------------------------------------- materials


def glazed_material(rings):
    """Glazed roof tiles in the duke's colours along the "pattern" uv: yellow diamonds on red, or (`rings`, for a round
    roof of many narrow sides) yellow rows round it."""
    name = "glazed_rings" if rings else "glazed_diamonds"
    village.COL.update({k: c for k, c in COL.items() if k.startswith("glazed")})
    mat = village.roof_tile_material("glazed_red", name)
    nt = mat.node_tree
    new, link = nt.nodes.new, nt.links.new

    def calc(op, a, b=0.0):
        n = new("ShaderNodeMath")
        n.operation = op
        for k, x in enumerate((a, b)):
            if isinstance(x, (int, float)):
                n.inputs[k].default_value = x
            else:
                link(x, n.inputs[k])
        return n.outputs[0]

    uv = next(n for n in nt.nodes if n.type == "UVMAP")
    brick = next(n for n in nt.nodes if n.type == "TEX_BRICK")
    sep = new("ShaderNodeSeparateXYZ")
    link(uv.outputs["UV"], sep.inputs[0])
    row = calc("FLOOR", calc("DIVIDE", sep.outputs["Y"], TILE_H))
    if rings:
        mask = calc("LESS_THAN", calc("FLOORED_MODULO", row, 6), 1.5)
    else:
        # Every second row is shifted by half a tile: the column is counted from there.
        shift = calc("MULTIPLY", calc("FLOORED_MODULO", row, 2), 0.5)
        col = calc("FLOOR", calc("ADD", calc("DIVIDE", sep.outputs["X"], TILE_W), shift))
        mask = calc("MAXIMUM", *(calc("LESS_THAN", calc("FLOORED_MODULO", calc(op, col, row), LATTICE), 0.5) for op in ("ADD", "SUBTRACT")))
    mask = calc("MULTIPLY", mask, calc("SUBTRACT", 1.0, brick.outputs["Fac"]))
    mix = new("ShaderNodeMix")
    mix.data_type = "RGBA"
    targets = [k.to_socket for k in brick.outputs["Color"].links]
    link(mask, mix.inputs["Factor"])
    link(brick.outputs["Color"], mix.inputs[6])
    mix.inputs[7].default_value = (*COL["glazed_yellow"], 1)
    for socket in targets:
        link(mix.outputs[2], socket)
    return mat


def cloth_material():
    """The banners' red cloth, a little darker in its folds."""
    mat, nt = fresh("duke_cloth")
    coord = nt.nodes.new("ShaderNodeTexCoord")
    folds = noise_ramp(nt, coord, 2.2, 3.0, (0.35, 0.72), (0.65, 1.12), stretch=(3.0, 3.0, 0.35))
    rgb = nt.nodes.new("ShaderNodeRGB")
    rgb.outputs[0].default_value = (*COL["cloth_red"], 1)
    nt.links.new(multiply(nt, rgb.outputs[0], [folds.outputs["Color"]]), nt.nodes["Principled BSDF"].inputs["Base Color"])
    common.detail(mat, "cloth")
    return mat


def materials():
    village.COL.update({"duke_" + k: c for k, c in COL.items()})
    flat = lambda name, speckle: village.flat_material("duke_" + name, "duke_" + name, speckle)  # noqa: E731
    return {
        "brick": order_castle.brick_material(False, "duke_brick", COL),
        "stone": village.fieldstone_material(),
        "tile": village.roof_tile_material(),
        "diamonds": glazed_material(False),
        "rings": glazed_material(True),
        "ridge": village.flat_material("ridge_tile", "tile", 0.25),
        "planks": village.planks_material("y", "timber"),
        "boards": village.planks_material("x", "timber", "duke_boards"),
        "iron": village.flat_material("iron", "iron", 0.25),
        "gold": village.flat_material("gold", "gold", 0.1),
        "moulded": flat("moulded", 0.3),
        "plaster": flat("plaster", 0.14),
        "glass": flat("glass", 0.3),
        "oak": flat("oak", 0.35),
        "cloth": cloth_material(),
    }


# ---------------------------------------------------------------- parts


def spin(b, deg, c, part):
    """What `part()` adds to b, turned round Z by deg (anticlockwise from above) and moved by c."""
    before = len(b.verts)
    part()
    cos, sin, c = math.cos(math.radians(deg)), math.sin(math.radians(deg)), V(c)
    b.verts[before:] = [V((p.x * cos - p.y * sin, p.x * sin + p.y * cos, p.z)) + c for p in b.verts[before:]]


def drum(b, mat, rings, c=(0, 0), sides=SIDES, tag="wall"):
    """A round wall through rings [(radius, z)], open at both ends; the courses run round it, a side facing -y."""
    step = 2 * math.pi / sides
    angles = [-math.pi / 2 + (k - 0.5) * step for k in range(sides + 1)]
    wide = 2 * max(r for r, _ in rings) * math.sin(step / 2)
    verts = [V((c[0] + r * math.cos(a), c[1] + r * math.sin(a), z)) for r, z in rings for a in angles[:-1]]
    faces, fuv = [], []
    for i in range(len(rings) - 1):
        for k in range(sides):
            k2 = (k + 1) % sides
            a = (angles[k] + angles[k + 1]) / 2
            _face(faces, fuv, verts, [i * sides + k, i * sides + k2, (i + 1) * sides + k2, (i + 1) * sides + k],
                  [(k * wide, rings[i][1]), ((k + 1) * wide, rings[i][1]), ((k + 1) * wide, rings[i + 1][1]), (k * wide, rings[i + 1][1])],
                  V((math.cos(a), math.sin(a), 0.01)))
    b.add((verts, faces, fuv), mat, "root", tag)


def spike(b, M, x, y, z, size=1.0):
    """A gilt ball and a rod on a roof's point."""
    b.add(log((x, y, z - 0.3), (x, y, z + 0.95 * size), 0.04 * size, n=6), M["iron"], "root", "spike")
    b.add(ellipsoid((x, y, z + 0.16 * size), (0.15 * size,) * 3, n=10, rings=6), M["gold"], "root", "spike")


def cone(b, M, c, r, z0, z1, sides=SIDES, size=1.0):
    """A round pointed roof in rows of red and yellow tiles, its eaves a little flared."""
    geo = octagon([(r, z0), (r * 0.86, z0 + (z1 - z0) * 0.1), (0.05, z1)], sides)
    verts = [p + V((c[0], c[1], 0)) for p in geo[0]]
    b.add((verts, geo[1][:-2], geo[2][:-2]), M["rings"], "root", "roof")
    b.add((verts[:sides], geo[1][-2:-1], geo[2][-2:-1]), M["oak"], "root", "eaves")
    spike(b, M, c[0], c[1], z1, size)


def hip_roof(b, mat, half_x, half_y, z0, z1, ridge=0.0):
    """A hipped roof, its ridge `ridge` to either side of the middle along x (0: a pyramid)."""
    ends = [V((-ridge, 0, z1)), V((ridge, 0, z1))]
    for face, (along, out) in AXES.items():
        long = face in ("front", "back")
        half, reach = (half_x, half_y) if long else (half_y, half_x)
        e = out * reach + UP * z0
        top = [ends[1], ends[0]] if face == "front" else [ends[0], ends[1]] if face == "back" else [ends[0] if face == "left" else ends[1]]
        if long and ridge == 0:
            top = top[:1]
        length = math.hypot(reach - (0 if long else ridge), z1 - z0)
        verts = [e - along * half, e + along * half] + top
        uvs = [(-half, length), (half, length)] + [(p.dot(along), 0.0) for p in top]
        faces, fuv = [], []
        _face(faces, fuv, verts, list(range(len(verts))), uvs, out + UP * 0.3)
        b.add((verts, faces, fuv), mat, "root", "roof")


def slopes(b, M, mat, x0, x1, half_d, z, rise, eave=0.4):
    """Two tile slopes, the ridge along x from x0 to x1."""
    tilt = math.atan2(rise, half_d)
    mid = V(((x0 + x1) / 2, 0, z + rise))
    for s in (-1, 1):
        down = V((0, s * math.cos(tilt), -math.sin(tilt)))
        n = V((0, s * math.sin(tilt), math.cos(tilt)))
        length = half_d / math.cos(tilt) + eave
        b.add(slab(mid + down * (length / 2) + n * 0.06, ((x1 - x0) / 2, 0, 0), down * (length / 2), n * 0.06), mat, "root", "roof")
    b.add(log((x0, 0, z + rise + 0.1), (x1, 0, z + rise + 0.1), 0.15, n=8), M["ridge"], "root", "ridge")


def gable(b, M, s, x, half_d, z, rise, niches):
    """A plain brick gable, its outer face at x (the side s), over the roof's slope, a white coping on it; `niches`:
    (y, width, z, height) round white ones."""
    top, hd = z + rise + 0.45, half_d + 0.12
    b.add(extrude([(-hd, z - 0.1), (hd, z - 0.1), (hd, z + 0.35), (0, top), (-hd, z + 0.35)], (x - s * 0.25, 0, 0), (0, 1, 0), UP, 0.5),
          M["brick"], "root", "gable")
    for d in (-1, 1):
        a, e = V((x - s * 0.25, d * (hd + 0.08), z + 0.35)), V((x - s * 0.25, 0, top + 0.06))
        run = e - a
        n = V((0, -run.z * d, abs(run.y)))
        n = V((0, abs(n.y) * d, abs(n.z))).normalized()
        b.add(slab((a + e) / 2 + n * 0.05, (0.33, 0, 0), run / 2, n * 0.06), M["plaster"], "root", "coping")
    for y, w, z0, h in niches:
        niche(b, M, "left" if s < 0 else "right", abs(x), y, z0, w, h, w / 2)


def light(b, M, face, half, a, z, w, h, c=V()):
    """A round-headed window in a white surround."""
    window(b, {**M, "moulded": M["plaster"]}, face, half, a, z, w, h, w / 2, c)


def sign(b, M, o, r):
    """The duke's sign on a front at o: a red disc of radius r in a gold rim, the gate and the sun wheel on it
    (duke_sign.py's `_gate`, its bars one by one)."""
    o, x, out = V(o), V((1, 0, 0)), V((0, -1, 0))
    b.add(extrude(disc(r, 32), o + out * 0.04, x, UP, 0.12), M["cloth"], "root", "sign")
    b.add(ring_frame(disc(r * 0.93, 32), disc(r * 1.05, 32), o + out * 0.07, x, UP, 0.14), M["gold"], "root", "sign")
    s = r * 0.78
    face = o + out * 0.1

    def bar(p, q, w):
        p, q = V((p[0], 0, p[1])) * s, V((q[0], 0, q[1])) * s
        d = (q - p).normalized()
        raised(b, face + (p + q) / 2, (q - p) / 2, V((-d.z, 0, d.x)) * (w * s / 2), out * 0.06, M["gold"], "sign")

    bar((-0.86, -0.86), (0.86, -0.86), 0.18)  # the step
    for m in (-1, 1):
        bar((m * 0.6, -0.77), (m * 0.6, 0.23), 0.2)
        bar((m * 0.43, 0.3), (m * 0.77, 0.3), 0.14)
        bar((m * 0.9, 0.4), (0, 0.84), 0.18)  # the sky's angle
    wheel = face - UP * 0.12 * s
    b.add(ring_frame(disc(0.175 * s, 24), disc(0.305 * s, 24), wheel + out * 0.03, x, UP, 0.07), M["gold"], "root", "sign")
    bar((-0.2, -0.12), (0.2, -0.12), 0.09)
    bar((0, -0.32), (0, 0.08), 0.09)


def banner(b, M, x, y, z, w, h):
    """A red banner with the gold sign, hung from a rod on a front at y, its rod at z."""
    wave = lambda u, v: 0.05 * v * math.sin(2 * math.pi * (1.5 * u + 0.15))  # noqa: E731
    b.add(sheet(lambda u, v: (x + w * (u - 0.5), y - 0.13 - wave(u, v), z - h * v), 8, 5, 0.03), M["cloth"], "root", "cloth")
    b.add(log((x - w / 2 - 0.15, y - 0.13, z), (x + w / 2 + 0.15, y - 0.13, z), 0.045, n=8), M["oak"], "root", "rod")
    for s in (-1, 1):
        b.add(ellipsoid((x + s * (w / 2 + 0.17), y - 0.13, z), (0.07, 0.07, 0.07), n=8, rings=5), M["gold"], "root", "rod")
        b.add(log((x + s * w * 0.35, y + 0.05, z), (x + s * w * 0.35, y - 0.13, z), 0.03, n=6), M["iron"], "root", "rod")
    o, s = V((x, y - 0.2, z - h * 0.45)), w * 0.38
    for p, q, t in (((-0.86, -0.86), (0.86, -0.86), 0.2), ((-0.6, -0.77), (-0.6, 0.3), 0.2), ((0.6, -0.77), (0.6, 0.3), 0.2), ((-0.9, 0.4), (0, 0.84), 0.2),
                    ((0.9, 0.4), (0, 0.84), 0.2)):
        p, q = V((p[0], 0, p[1])) * s, V((q[0], 0, q[1])) * s
        d = (q - p).normalized()
        raised(b, o + (p + q) / 2, (q - p) / 2, V((-d.z, 0, d.x)) * (t * s / 2), V((0, -0.03, 0)), M["gold"], "sign")
    b.add(ring_frame(disc(0.15 * s, 16), disc(0.33 * s, 16), o + V((0, -0.01, -0.12 * s)), (1, 0, 0), UP, 0.05), M["gold"], "root", "sign")
    raised(b, V((x, y - 0.17, z - h - 0.02)), V((w / 2, 0, 0)), UP * 0.07, V((0, -0.05, 0)), M["gold"], "sign")


def merlons(b, M, half_x, half_y, z, count_x, count_y, h=0.95, thick=0.45, skip=0):
    """A battlement all round a block: a low wall, merlons on it under white copings; `skip` merlons left out at each corner."""
    for face, (along, out) in AXES.items():
        half, reach, n = (half_x, half_y, count_x) if face in ("front", "back") else (half_y, half_x, count_y)
        pitch = 2 * half / n
        for k in range(skip, n - skip):
            a = -half + (k + 0.5) * pitch
            p = along * a + out * (reach - thick / 2)
            size = (pitch * 0.29, thick / 2) if face in ("front", "back") else (thick / 2, pitch * 0.29)
            xs, ys = (p.x - size[0], p.x + size[0]), (p.y - size[1], p.y + size[1])
            block(b, M["brick"], xs, ys, (z + 0.4, z + h), skip="b")
            coping(b, {"ridge": M["plaster"]}, xs, ys, z + h)
        lo, hi = along * -half + out * reach, along * half + out * (reach - thick)
        block(b, M["brick"], tuple(sorted((lo.x, hi.x))), tuple(sorted((lo.y, hi.y))), (z, z + 0.4), skip="b")


def door(b, M, y, w, h, z=0.12):
    """A double plank door in a round arch on a front at y, iron straps and rings on it."""
    niche(b, {**M, "moulded": M["plaster"]}, "front", -y, 0.0, z, w, h, w / 2, "glass", 0.3)
    shape = arch(w - 0.1, h - 0.08, w / 2 - 0.05)
    for s in (-1, 1):
        half = [p for p in shape if p[0] * s > 1e-3]
        half.sort(key=lambda p: p[1])
        b.add(extrude([(s * 0.012, 0.0), *half, (s * 0.012, h - 0.09)], (0, y - 0.05, z), (1, 0, 0), UP, 0.06), M["boards"], "root", "door")
        for zz in (0.2, 0.55):
            raised(b, V((s * w * 0.24, y - 0.08, z + h * zz)), V((w * 0.2, 0, 0)), UP * 0.05, V((0, -0.03, 0)), M["iron"], "strap")
        b.add(ellipsoid((s * 0.13, y - 0.12, z + h * 0.38), (0.05, 0.04, 0.05), n=8, rings=5), M["iron"], "root", "knob")


# ---------------------------------------------------------------- the pieces


def build_duke_gate(b, M):
    hx, hy, stone, top, head = 4.0, 2.7, 2.75, 8.6, 0.3
    w2 = GATE_W / 2
    spring = GATE_H - w2  # where the arch starts
    curve = arch(GATE_W, GATE_H, w2, n=8)
    over = curve[1:]
    for s in (-1, 1):
        foot(b, M, (w2, hx) if s > 0 else (-hx, -w2), (-hy, hy), stone, 0.18)
    for v in b.verts:  # the foot keeps out of the way
        if abs(v.x) < w2:
            v.x = math.copysign(w2, v.x)
    for y, out in ((-hy, -1), (hy, 1)):
        verts, faces = [], []

        def quad(pts):
            base = len(verts)
            verts.extend(V((px, y, pz)) for px, pz in pts)
            faces.append(orient(verts, list(range(base, base + len(pts))), V((0, out, 0))))

        for s in (-1, 1):
            quad([(s * w2, stone), (s * hx, stone), (s * hx, top), (s * w2, top)])
        for (u0, v0), (u1, v1) in zip(over, over[1:]):
            if min(v0, v1) > spring - 1e-6 and abs(u0 - u1) > 1e-6:
                quad([(u0, v0), (u0, top), (u1, top), (u1, v1)])
        b.add(metric(verts, faces), M["brick"], "root", "wall")
        verts, faces, fuv = ring_frame(curve, arch(GATE_W, GATE_H, w2, 0.38, n=8), (0, y + out * 0.05, 0), (1, 0, 0) if out < 0 else (-1, 0, 0), UP, 0.24)
        b.add((verts, faces[3:], fuv[3:]), M["plaster"], "root", "surround")  # the first three: a bar over the way
    # The passage: fieldstone up to the spring of its vault, brick over it.
    verts, faces = [], []
    for (u0, v0), (u1, v1) in zip(over, over[1:]):
        if min(v0, v1) < spring - 1e-6:
            continue
        base = len(verts)
        verts.extend(V(p) for p in ((u0, -hy, v0), (u1, -hy, v1), (u1, hy, v1), (u0, hy, v0)))
        faces.append(orient(verts, list(range(base, base + 4)), V((-(u0 + u1) / 2, 0, spring - (v0 + v1) / 2))))
    b.add(metric(verts, faces), M["brick"], "root", "passage")
    for s in (-1, 1):
        verts = [V(p) for p in ((s * w2, -hy - 0.1, -FOOT), (s * w2, hy + 0.1, -FOOT), (s * w2, hy + 0.1, spring), (s * w2, -hy - 0.1, spring))]
        b.add(metric(verts, [orient(verts, [0, 1, 2, 3], V((-s, 0, 0)))]), M["stone"], "root", "passage")
        verts = [V(p) for p in ((s * hx, -hy, stone), (s * hx, hy, stone), (s * hx, hy, top), (s * hx, -hy, top))]
        b.add(metric(verts, [orient(verts, [0, 1, 2, 3], V((s, 0, 0)))]), M["brick"], "root", "wall")
    # Over the way: the sign between two windows, a white band, the battlement on corbels, the roof behind it.
    sign(b, M, (0, -hy, 6.35), 1.05)
    for s in (-1, 1):
        light(b, M, "front", hy, s * 2.5, 5.5, 0.75, 1.7)
        light(b, M, "back", hy, s * 2.2, 5.5, 0.75, 1.7)
        light(b, M, "left" if s < 0 else "right", hx, 0.0, 5.5, 0.75, 1.7)
        banner(b, M, s * 2.95, -hy - 0.1, 4.95, 1.1, 2.9)
    light(b, M, "back", hy, 0.0, 5.5, 0.75, 1.7)
    for face in AXES:
        corbels(b, M, face, hy if face in ("front", "back") else hx, hx if face in ("front", "back") else hy, (top - 0.75, top), head, 0.7, 0.28)
    bx, by = hx + head, hy + head
    block(b, M["brick"], (-bx, bx), (-by, by), (top, top + 1.3), skip="t")
    band(b, M, (-bx, bx), (-by, by), (top + 0.35, top + 0.85))
    merlons(b, M, bx, by, top + 1.3, 7, 5)
    block(b, M["stone"], (-bx + 0.4, bx - 0.4), (-by + 0.4, by - 0.4), (top + 1.3, top + 1.35), skip="bfklr")
    block(b, M["brick"], (-bx + 0.9, bx - 0.9), (-by + 0.9, by - 0.9), (top + 1.3, top + 2.2), skip="bt")
    hip_roof(b, M["diamonds"], bx - 0.6, by - 0.6, top + 2.1, top + 6.6, 1.3)
    b.add(log((-1.35, 0, top + 6.6), (1.35, 0, top + 6.6), 0.13, n=8), M["ridge"], "root", "ridge")
    for s in (-1, 1):
        spike(b, M, s * 1.3, 0, top + 6.65, 0.9)
        leaf(b, M, s * (w2 - 0.09), (-1.2, 0.45), (0.06, 2.75), -s)


def build_duke_tower(b, M):
    r, stone, top, head = 2.4, 3.4, 8.3, 2.85
    drum(b, M["stone"], [(r + 0.2, -FOOT), (r + 0.2, stone - 0.2), (r, stone)], tag="foot")
    drum(b, M["brick"], [(r, stone), (r, top)])
    drum(b, M["plaster"], [(r, 6.75), (r + 0.06, 6.8), (r + 0.06, 7.2), (r, 7.25)], tag="band")
    drum(b, M["moulded"], [(r, top - 0.05), (head, top)], tag="band")
    drum(b, M["brick"], [(head, top), (head, 11.3)])
    for z0, z1 in ((top + 0.15, top + 0.45), (10.85, 11.15)):
        drum(b, M["plaster"], [(head, z0), (head + 0.06, z0 + 0.04), (head + 0.06, z1 - 0.04), (head, z1)], tag="band")
    for k in range(SIDES):
        spin(b, 360 / SIDES * k, (0, 0, 0), lambda: corbels(b, M, "front", r * math.cos(math.pi / SIDES) - 0.02, 0.2, (top - 0.75, top), head - r, 0.4, 0.3))
    flat = head * math.cos(math.pi / SIDES)
    for k in range(SIDES // 2):
        part = (lambda: light(b, M, "front", flat, 0.0, 9.0, 0.62, 1.5)) if k % 2 == 0 else (lambda: niche(b, M, "front", flat, 0.0, 9.0, 0.62, 1.5, 0.31))
        spin(b, 720 / SIDES * k, (0, 0, 0), part)
    cone(b, M, (0, 0), head + 0.4, 11.25, 17.4)
    wall = r * math.cos(math.pi / SIDES)
    banner(b, M, 0.0, -wall - 0.12, 6.55, 1.25, 3.1)
    for deg in (54, -54):
        spin(b, deg, (0, 0, 0), lambda: niche(b, {**M, "moulded": M["plaster"]}, "front", wall, 0.0, 4.6, 0.26, 1.2, 0.13, "glass", 0.14))
    # The door into the yard, on the back.
    spin(b, 180, (0, 0, 0), lambda: niche(b, {**M, "moulded": M["plaster"]}, "front", wall + 0.17, 0.0, 0.0, 1.0, 2.15, 0.5, "oak", 0.2))
    spin(b, 180, (0, 0, 0), lambda: light(b, M, "front", wall, 0.0, 4.6, 0.6, 1.4))


def build_duke_hall(b, M):
    k, stone, top, head = 4.5, 4.6, 18.4, 5.0
    # The keep.
    foot(b, M, (-k, k), (-k, k), stone, 0.35)
    block(b, M["brick"], (-k, k), (-k, k), (stone, top), skip="bt")
    for sx in (-1, 1):
        for sy in (-1, 1):  # a flat buttress up each corner
            xs, ys = sorted((sx * (k + 0.16), sx * (k - 0.95))), sorted((sy * (k + 0.16), sy * (k - 0.95)))
            block(b, M["brick"], tuple(xs), tuple(ys), (stone - 0.1, top - 0.8), skip="bt")
    for z in ((5.2, 5.5), (10.2, 10.65), (16.6, 17.05)):
        band(b, M, (-k - 0.16, k + 0.16), (-k - 0.16, k + 0.16), z)
    for face in AXES:
        corbels(b, M, face, k, head, (top - 0.9, top), head - k, 0.75, 0.32)
        for a in (-2.35, 0.0, 2.35):
            if face == "back" or (face == "front" and a):  # the portal's roof stands before the middle one
                light(b, M, face, k, a, 6.3, 1.15, 3.1)
            if a or face != "front":
                niche(b, M, face, k, a, 11.3, 1.75, 4.7, 0.875)
                light(b, {**M, "plaster": M["moulded"]}, face, k + 0.03, a, 12.0, 0.9, 3.0)
    sign(b, M, (0, -k, 13.65), 1.3)
    block(b, M["brick"], (-head, head), (-head, head), (top, 21.4), skip="t")
    band(b, M, (-head, head), (-head, head), (top + 0.15, top + 0.5))
    band(b, M, (-head, head), (-head, head), (20.9, 21.2))
    for face in AXES:
        for i in range(-3, 4):
            if i % 2:
                light(b, M, face, head, i * 1.15, 19.1, 0.7, 1.55)
            else:
                niche(b, M, face, head, i * 1.15, 19.1, 0.7, 1.55, 0.35)
    merlons(b, M, head, head, 21.4, 9, 9, skip=1)
    block(b, M["stone"], (-head + 0.4, head - 0.4), (-head + 0.4, head - 0.4), (21.4, 21.45), skip="bfklr")
    block(b, M["brick"], (-head + 1.0, head - 1.0), (-head + 1.0, head - 1.0), (21.4, 22.5), skip="bt")
    hip_roof(b, M["diamonds"], head - 0.7, head - 0.7, 22.4, 28.0)
    spike(b, M, 0, 0, 28.0, 1.5)
    # A round turret hung on each corner of its gallery.
    for sx in (-1, 1):
        for sy in (-1, 1):
            c, r = (sx * (head - 0.1), sy * (head - 0.1)), 1.0
            drum(b, M["moulded"], [(0.15, 16.0), (0.55, 16.9), (r, 17.9)], c, 12, "corbel")
            drum(b, M["brick"], [(r, 17.9), (r, 23.2)], c, 12)
            for z in (18.55, 22.65):
                drum(b, M["plaster"], [(r, z), (r + 0.05, z + 0.04), (r + 0.05, z + 0.31), (r, z + 0.35)], c, 12, "band")
            turn = math.degrees(math.atan2(sx, -sy))
            for d in (-60, 0, 60):
                spin(b, turn + d + (15 if turn % 60 else 0), (*c, 0), lambda: niche(b, {**M, "moulded": M["plaster"]}, "front", r * math.cos(math.pi / 12), 0.0, 20.6, 0.3, 1.3, 0.15, "glass", 0.1))
            cone(b, M, c, r + 0.25, 23.15, 26.6, 12, 0.7)
    # The hall's wings.
    far, hy, low, eaves, rise = 10.3, 3.7, 2.6, 8.3, 4.6
    for s in (-1, 1):
        xs = (k - 0.1, far) if s > 0 else (-far, -k + 0.1)
        foot(b, M, xs, (-hy, hy), low, 0.25)
        block(b, M["brick"], xs, (-hy, hy), (low, eaves), skip="btl" if s > 0 else "btr")
        band(b, M, xs, (-hy, hy), (7.55, 7.95))
        for face in ("front", "back"):
            for a in (6.15, 8.75):
                light(b, M, face, hy, a * s * (1 if face == "front" else -1), 3.5, 1.35, 3.5)
        side = "left" if s < 0 else "right"
        for a in (-1.7, 1.7):
            light(b, M, side, far, a, 3.5, 1.35, 3.5)
        slopes(b, M, M["diamonds"], *sorted((s * (k - 0.1), s * (far - 0.4))), hy, eaves, rise)
        gable(b, M, s, s * far, hy, eaves, rise, [(-1.5, 0.75, eaves + 0.6, 1.5), (0.0, 0.85, eaves + 0.6, 3.0), (1.5, 0.75, eaves + 0.6, 1.5)])
        cx = s * 7.4
        block(b, M["brick"], (cx - 0.5, cx + 0.5), (1.2, 2.1), (eaves + 1.5, eaves + rise + 1.0), skip="b")
        band(b, M, (cx - 0.5, cx + 0.5), (1.2, 2.1), (eaves + rise + 0.6, eaves + rise + 0.85), 0.07)
    # The portal: a gabled block of stone, the hall's double door, the sign over it, a step before it.
    pw, py, wall = 2.3, PORTAL_Y, 4.3
    block(b, M["stone"], (-pw, pw), (-py, -k + 0.1), (-FOOT, wall), skip="bt")
    door(b, M, -py, 2.3, 3.3)
    block(b, M["stone"], (-1.8, 1.8), (-py - 0.8, -py), (-FOOT, 0.12), skip="b")
    peak = wall + 2.3
    b.add(extrude([(-pw, wall), (pw, wall), (0, peak)], (0, -py + 0.25, 0), (1, 0, 0), UP, 0.5), M["brick"], "root", "gable")
    for s in (-1, 1):
        run = V((s * (pw + 0.2), 0, wall - 0.2 - peak))
        n = V((abs(run.z) * s, 0, abs(run.x))).normalized()
        mid = V((0, (-py - 0.2 - k) / 2, peak + 0.02)) + run / 2 + n * 0.06
        b.add(slab(mid, (0, (py + 0.2 - k) / 2, 0), run / 2, n * 0.06), M["tile"], "root", "roof")
    sign(b, M, (0, -py, 4.95), 0.68)
    for s in (-1, 1):
        banner(b, M, s * 3.5, -k - 0.38, 4.5, 1.15, 3.0)


def build_duke_house(b, M):
    hx, hy, stone, eaves, rise = 2.8, 2.4, 1.1, 3.1, 2.7
    foot(b, M, (-hx, hx), (-hy, hy), stone, 0.12)
    block(b, M["brick"], (-hx, hx), (-hy, hy), (stone, eaves), skip="bt")
    band(b, M, (-hx, hx), (-hy, hy), (2.75, 2.95), 0.04)
    for s in (-1, 1):
        light(b, M, "front", hy, s * 1.8, 1.25, 0.7, 1.2)
        light(b, M, "back", hy, s * 1.4, 1.25, 0.7, 1.2)
        gable(b, M, s, s * hx, hy, eaves, rise, [(-0.65, 0.5, eaves + 0.35, 0.9), (0.65, 0.5, eaves + 0.35, 0.9)])
    slopes(b, M, M["tile"], -hx + 0.4, hx - 0.4, hy, eaves, rise, 0.35)
    door(b, M, -hy - 0.13, 1.15, 2.15, 0.05)
    block(b, M["stone"], (-0.9, 0.9), (-hy - 0.65, -hy), (-FOOT, 0.05), skip="b")
    block(b, M["brick"], (1.1, 1.8), (0.5, 1.2), (eaves + 1.0, eaves + rise + 0.8), skip="b")
    band(b, M, (1.1, 1.8), (0.5, 1.2), (eaves + rise + 0.5, eaves + rise + 0.7), 0.06)


BUILDERS = {
    "duke_gate": build_duke_gate,
    "duke_tower": build_duke_tower,
    "duke_hall": build_duke_hall,
    "duke_house": build_duke_house,
}


def build(bake=True, tex_dir=None, only=None, scale=1.0):
    return order_castle.build_kit(COLL, MODELS, BUILDERS, materials(), bake, tex_dir, only, scale, TEX_SIZE)


export = village.export

if __name__ == "__main__" and "--" in sys.argv:
    order_castle.command_line(sys.argv[sys.argv.index("--") + 1 :], build)
