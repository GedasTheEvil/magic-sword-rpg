"""The Order's red-brick castle (plan order-castle): the first stone castle, a set of pieces after the brick castles of
the Baltic crusaders. Static decor as village.py: real metres, origin on the ground at the middle of the footprint, the
front facing -Y here (+z in the game's frame), solid exteriors.

    MCP:  p = ".../tools/blender/models/order_castle.py"; g = {"__file__": p, "__name__": "order_castle"}
          exec(open(p).read(), g); g["build"](bake=False)      # then g["export"](objs)
    CLI:  tools/render.sh -b --python tools/blender/models/order_castle.py -- [--export] [--bake] [--only order_wall]
          [--review OUT_DIR [--quick]]

Common look: a fieldstone foot (sunk FOOT below the ground, so a piece may stand on uneven ground), dark red brick in
real courses, a net of burnt black headers (the diaper) on the fronts, white plaster in the blind pointed arches and
the friezes, steep red tile roofs. The brick pattern runs in the model's own metres (WALL_STEP is a whole number of
its nets), so a course and a net carry on from one wall piece into the next.

The pieces and how they join (decor.tsv has their boxes; the set: tools/map/sets/order_castle.tsv):

* order_wall: a straight stretch WALL_STEP (8 m) long, 1.6 m thick, its merlons 7.3 m high; order_wall_short: 4 m.
  Stretches stand end to end every 8 (4) m, the front out. A battlement on corbels in front, the wall walk behind it.
* order_tower: a corner tower 5.6 m square under a pointed roof. A wall's end goes JOIN (0.5 m) into its face: the wall's
  middle stands 2.8 - 0.5 + 4 = 6.3 m (a short one 4.3 m) from the tower's. Walls meet its back and its left (the
  model's -x) face, its door is on the back between them: yaw 0 the south-east corner, 90 north-east, 180 north-west,
  270 south-west.
* order_gate: the gate house, 9 m wide, a pointed passage GATE_W (3.4 m) wide through it, the leaves open against its
  walls, the portcullis up. A wall's end goes 0.5 m into its side: the wall's middle 4.5 - 0.5 + 4 = 8 m (a short one
  6 m) from the gate's.
* order_convent: the convent house, 20 x 10 m, stepped gables, four corner turrets, the commander's hall's door in the
  porch in the middle of its front: at x 0, 6.2 m in front of the middle (the porch's front face).
"""

import importlib
import math
import os
import sys

import bpy
from mathutils import Vector as V

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)
import common  # noqa: E402
import trees  # noqa: E402
import village  # noqa: E402

importlib.reload(common)
importlib.reload(village)
from common import REPO, Builder, ellipsoid, orient  # noqa: E402
from trees import colour_ramp, fresh, multiply, noise_ramp  # noqa: E402
from village import arch, extrude, log, raised, ring_frame, slab  # noqa: E402

COLL = "order_castle_new"
MODELS = ["order_wall", "order_wall_short", "order_tower", "order_gate", "order_convent"]
TEX_SIZE = {"order_wall_short": 512, "order_wall": 1024}  # default 2048: a brick course needs about 6 texels
SPACING = 26.0  # along X in the scene (bake and review only)
FOOT = 0.6  # the foundation below the ground
COURSE = 0.15  # a brick's height with its joint; half a brick is HALF long
HALF = 0.2
NET = 10  # the diaper's period, in half bricks and in courses
WALL_STEP = 8.0
WALL_TOP = 5.6  # the wall walk
GATE_W, GATE_H, GATE_RISE = 3.4, 4.6, 1.9

COL = {
    "brick": (0.235, 0.060, 0.034),
    "brick_pale": (0.325, 0.095, 0.050),
    "brick_burnt": (0.060, 0.026, 0.024),
    "joint": (0.36, 0.29, 0.23),
    "moulded": (0.17, 0.045, 0.028),
    "plaster": (0.66, 0.62, 0.53),
    "glass": (0.035, 0.045, 0.055),
    "mark": (0.030, 0.028, 0.030),
    "oak": (0.15, 0.095, 0.055),
}


# ---------------------------------------------------------------- materials


def brick_material(net, name="order_brick", col=COL):
    """Brick courses along the "pattern" uv (metres), half a brick's shift from course to course; `net`: the diaper, a
    lattice of burnt headers, a step of half a brick a course; `name`, `col`: another builder's bricks (duke_castle.py)."""
    mat, nt = fresh(name + "_net" if net else name)
    new, link = nt.nodes.new, nt.links.new
    uv = new("ShaderNodeUVMap")
    uv.uv_map = "pattern"
    brick = new("ShaderNodeTexBrick")
    brick.offset = 0.5
    for key, value in (("Scale", 1.0), ("Mortar Size", 0.011), ("Mortar Smooth", 0.2), ("Brick Width", 2 * HALF), ("Row Height", COURSE), ("Bias", 0.0)):
        brick.inputs[key].default_value = value
    brick.inputs["Color1"].default_value = (*col["brick"], 1)
    brick.inputs["Color2"].default_value = (*col["brick_pale"], 1)
    brick.inputs["Mortar"].default_value = (*col["joint"], 1)
    link(uv.outputs["UV"], brick.inputs["Vector"])
    out = brick.outputs["Color"]
    if net:
        def math_node(op, a, b=None):
            n = new("ShaderNodeMath")
            n.operation = op
            for k, x in enumerate((a, b)):
                if x is None:
                    continue
                if isinstance(x, (int, float)):
                    n.inputs[k].default_value = x
                else:
                    link(x, n.inputs[k])
            return n.outputs[0]

        sep = new("ShaderNodeSeparateXYZ")
        link(uv.outputs["UV"], sep.inputs[0])
        half = math_node("FLOOR", math_node("DIVIDE", sep.outputs["X"], HALF))
        row = math_node("FLOOR", math_node("DIVIDE", sep.outputs["Y"], COURSE))
        lines = [math_node("LESS_THAN", math_node("FLOORED_MODULO", math_node(op, half, row), NET), 0.5) for op in ("ADD", "SUBTRACT")]
        burnt = math_node("MULTIPLY", math_node("MAXIMUM", *lines), math_node("SUBTRACT", 1.0, brick.outputs["Fac"]))
        mix = new("ShaderNodeMix")
        mix.data_type = "RGBA"
        link(burnt, mix.inputs["Factor"])
        link(out, mix.inputs["A"] if mix.inputs["A"].type == "RGBA" else mix.inputs[6])
        mix.inputs[7].default_value = (*col["brick_burnt"], 1)
        out = mix.outputs[2]
    coord = new("ShaderNodeTexCoord")
    grain = noise_ramp(nt, coord, 5.0, 5.0, (0.3, 0.72), (0.72, 1.14), rough=0.6)
    stain = noise_ramp(nt, coord, 0.45, 3.0, (0.35, 0.68), (0.74, 1.08))
    link(multiply(nt, out, [grain.outputs["Color"], stain.outputs["Color"]]), nt.nodes["Principled BSDF"].inputs["Base Color"])
    common.relief(nt, (common.joints(nt, brick, 0.03), 0.014), (grain.outputs["Color"], 0.008))
    common.detail(mat, "header" if net else "brick", cell=(2 * HALF, COURSE), joint=col["joint"], body=[(a + c) / 2 for a, c in zip(col["brick"], col["brick_pale"])])
    return mat


def materials():
    village.COL.update({"order_" + k: c for k, c in COL.items()})
    flat = lambda name, speckle: village.flat_material("order_" + name, "order_" + name, speckle)  # noqa: E731
    return {
        "brick": brick_material(False),
        "net": brick_material(True),
        "stone": village.fieldstone_material(),
        "tile": village.roof_tile_material(),
        "ridge": village.flat_material("ridge_tile", "tile", 0.25),
        "planks": village.planks_material("y", "timber"),
        "iron": village.flat_material("iron", "iron", 0.25),
        "moulded": flat("moulded", 0.3),
        "plaster": flat("plaster", 0.16),
        "glass": flat("glass", 0.3),
        "mark": flat("mark", 0.1),
        "oak": flat("oak", 0.35),
    }


# ---------------------------------------------------------------- parts

AXES = {"front": (V((1, 0, 0)), V((0, -1, 0))), "back": (V((-1, 0, 0)), V((0, 1, 0))), "left": (V((0, -1, 0)), V((-1, 0, 0))),
        "right": (V((0, 1, 0)), V((1, 0, 0)))}  # a face: along it (to the right as it is looked at), out of it
UP = V((0, 0, 1))


def metric(verts, faces):
    """The geometry with pattern uvs in the model's metres, by each face's direction: the courses run level all round."""
    fuv = []
    for f in faces:
        n = V()
        for k in range(len(f)):
            n += verts[f[k]].cross(verts[f[(k + 1) % len(f)]])
        a = max(range(3), key=lambda i: abs(n[i]))
        pick = {0: (1, 2), 1: (0, 2), 2: (0, 1)}[a]
        fuv.append([(verts[i][pick[0]], verts[i][pick[1]]) for i in f])
    return verts, faces, fuv


def block(b, mat, x, y, z, skip="b", front=None):
    """A box from x[0] to x[1], y, z, without the faces in `skip` (f front, k back, l left, r right, t top, b
    bottom); `front`: another material for its front face."""
    verts = [V((x[i], y[j], z[k])) for i in (0, 1) for j in (0, 1) for k in (0, 1)]
    sides = {"f": ([0, 1, 5, 4], (0, -1, 0)), "k": ([2, 3, 7, 6], (0, 1, 0)), "l": ([0, 1, 3, 2], (-1, 0, 0)), "r": ([4, 5, 7, 6], (1, 0, 0)),
             "b": ([0, 2, 6, 4], (0, 0, -1)), "t": ([1, 3, 7, 5], (0, 0, 1))}
    for wanted, material in (("f", front), ("fklrbt" if front is None else "klrbt", mat)):
        faces = [orient(verts, f, V(n)) for s, (f, n) in sides.items() if s in wanted and s not in skip]
        if material is not None and faces:
            b.add(metric(verts, faces), material, "root", "wall")


def foot(b, M, x, y, top, out=0.15):
    """The fieldstone foot under a wall block x by y, `out` wider, its upper edge bevelled back to the brick."""
    x0, x1, y0, y1 = x[0] - out, x[1] + out, y[0] - out, y[1] + out
    lo = [V(p) for p in ((x0, y0, -FOOT), (x1, y0, -FOOT), (x1, y1, -FOOT), (x0, y1, -FOOT))]
    mid = [V((p.x, p.y, top - out)) for p in lo]
    hi = [V(p) for p in ((x[0], y[0], top), (x[1], y[0], top), (x[1], y[1], top), (x[0], y[1], top))]
    verts, faces = lo + mid + hi, []
    c = V(((x0 + x1) / 2, (y0 + y1) / 2, 0))
    for k in range(4):
        k2 = (k + 1) % 4
        for base in (0, 4):
            f = [base + k, base + k2, base + k2 + 4, base + k + 4]
            m = (verts[f[0]] + verts[f[1]]) / 2 - c
            faces.append(orient(verts, f, V((m.x, m.y, 0)) if k % 2 else V((0, m.y, 0))))
    b.add(metric(verts, faces), M["stone"], "root", "foot")


def on_face(face, half, a, z, out=0.0):
    """A point on a face `half` metres from the middle line: `a` along it, z up, `out` out of it."""
    along, o = AXES[face]
    return along * a + o * (half + out) + UP * z


def niche(b, M, face, half, a, z, w, h, rise, fill="plaster", width=0.13, c=V()):
    """A pointed arch on a wall: its field (white plaster, dark glass or brick) in a proud surround of moulded brick."""
    along, out = AXES[face]
    o = on_face(face, half, a, z) + c
    verts, faces, fuv = extrude(arch(w, h, rise), o, along, UP, 0.05)
    b.add((verts, faces[:1], fuv[:1]) if along.cross(UP).dot(out) > 0 else (verts, faces[1:2], fuv[1:2]), M[fill], "root", "field")
    b.add(ring_frame(arch(w, h, rise), arch(w, h, rise, width), o + out * 0.04, along, UP, 0.12), M["moulded"], "root", "surround")
    return o, along, out


def window(b, M, face, half, a, z, w, h, rise, c=V()):
    """A tall pointed window: dark glass, a mullion and bars, a sill."""
    o, along, out = niche(b, M, face, half, a, z, w, h, rise, "glass", c=c)
    raised(b, o + out * 0.025 + UP * (h * 0.48), UP * (h * 0.48), along * 0.045, out * 0.05, M["plaster"], "bar")
    for f in (0.28, 0.56):
        raised(b, o + out * 0.025 + UP * (h * f), along * (w / 2), UP * 0.03, out * 0.03, M["plaster"], "bar")
    b.add(slab(o + out * 0.08 - UP * 0.06, along * (w / 2 + 0.18), out * 0.12, UP * 0.06), M["moulded"], "root", "sill")


def slit(b, M, face, half, a, z):
    niche(b, M, face, half, a, z, 0.22, 1.1, 0.2, "glass", 0.12)


def band(b, M, x, y, z, out=0.05, mat="plaster"):
    """A frieze all round a block."""
    block(b, M[mat], (x[0] - out, x[1] + out), (y[0] - out, y[1] + out), z, skip="")


def corbels(b, M, face, half, reach, z, out, every=0.8, w=0.3):
    """A row of brick corbels under something `out` proud of a face, over `reach` metres of it."""
    along, o = AXES[face]
    n = round(2 * reach / every)
    for k in range(n):
        a = -reach + (k + 0.5) * 2 * reach / n
        foot_, head = on_face(face, half, a, z[0]), on_face(face, half, a, z[1])
        verts = [foot_ - along * w / 2, foot_ + along * w / 2, head - along * w / 2, head + along * w / 2, head - along * w / 2 + o * out,
                 head + along * w / 2 + o * out, foot_ - along * w / 2 + o * out + UP * (z[1] - z[0]) * 0.55, foot_ + along * w / 2 + o * out + UP * (z[1] - z[0]) * 0.55]
        faces = [orient(verts, [0, 1, 7, 6], o - UP), orient(verts, [6, 7, 5, 4], o), orient(verts, [0, 6, 4, 2], -along), orient(verts, [1, 7, 5, 3], along)]
        b.add(metric(verts, faces), M["moulded"], "root", "corbel")


def coping(b, M, x, y, z):
    """A tile coping on a merlon or a step: a small saddle, a little wider than what it covers."""
    x0, x1, y0, y1 = x[0] - 0.05, x[1] + 0.05, y[0] - 0.05, y[1] + 0.05
    ym, xm = (y0 + y1) / 2, (x0 + x1) / 2
    along_x = x1 - x0 >= y1 - y0
    ridge = [V((x0, ym, z + 0.24)), V((x1, ym, z + 0.24))] if along_x else [V((xm, y0, z + 0.24)), V((xm, y1, z + 0.24))]
    verts = [V((x0, y0, z)), V((x1, y0, z)), V((x1, y1, z)), V((x0, y1, z))] + ridge
    if along_x:
        want = [([0, 1, 5, 4], (0, -1, 1)), ([3, 2, 5, 4], (0, 1, 1)), ([0, 3, 4], (-1, 0, 0)), ([1, 2, 5], (1, 0, 0))]
    else:
        want = [([0, 3, 5, 4], (-1, 0, 1)), ([1, 2, 5, 4], (1, 0, 1)), ([0, 1, 4], (0, -1, 0)), ([3, 2, 5], (0, 1, 0))]
    want.append(([0, 1, 2, 3], (0, 0, -1)))
    b.add(metric(verts, [orient(verts, f, V(n)) for f, n in want]), M["ridge"], "root", "coping")


def pyramid(b, M, c, half, z0, z1, eave=0.35):
    """A square pointed tile roof over c, a ball and a spike on it."""
    r = half + eave
    apex = V((c[0], c[1], z1))
    for face, (along, out) in AXES.items():
        e = V((c[0], c[1], z0)) + out * r
        verts = [e - along * r, e + along * r, apex]
        length = (apex - e).length
        f = [0, 1, 2]
        o = orient(verts, f, out + UP * 0.3)
        uv = [(-r, length), (r, length), (0.0, 0.0)]
        b.add((verts, [o], [uv if o == f else uv[::-1]]), M["tile"], "root", "roof")
    block(b, M["oak"], (c[0] - r, c[0] + r), (c[1] - r, c[1] + r), (z0 - 0.12, z0), skip="t")
    b.add(log((c[0], c[1], z1 - 0.3), (c[0], c[1], z1 + 0.9), 0.04, n=6), M["iron"], "root", "spike")
    b.add(ellipsoid((c[0], c[1], z1 + 0.15), (0.13, 0.13, 0.13), n=8, rings=5), M["iron"], "root", "spike")


def saddle_roof(b, M, half_l, half_d, z, rise, eave=0.35):
    """Two tile slopes, the ridge along x, between the gables at +-half_l."""
    slope = math.atan2(rise, half_d)
    ridge = V((0, 0, z + rise))
    for s in (-1, 1):
        down = V((0, s * math.cos(slope), -math.sin(slope)))
        length = half_d / math.cos(slope) + eave
        n = V((0, s * math.sin(slope), math.cos(slope)))
        b.add(slab(ridge + down * (length / 2) + n * 0.06, (half_l, 0, 0), down * (length / 2), n * 0.06), M["tile"], "root", "roof")
    b.add(log((-half_l, 0, z + rise + 0.1), (half_l, 0, z + rise + 0.1), 0.16, n=8), M["ridge"], "root", "ridge")


def stepped_gable(b, M, s, x, half_d, z, rise, steps, niches):
    """A crow-stepped gable at x (its outer face; s the side it looks to), 0.7 m thick, over the roof's slope: steps
    pairs of steps and the middle one, white blind arches in it (`niches`: (y, w, z, h))."""
    x0, x1 = (x, x + 0.7) if s < 0 else (x - 0.7, x)
    run = half_d / (steps + 0.5)
    for k in range(-steps, steps + 1):
        y0, y1 = (abs(k) - 0.5) * run, (abs(k) + 0.5) * run
        top = z + rise * (1 - (abs(k) - 0.5) * run / half_d if k else 1) + 0.75
        ys = (-run / 2, run / 2) if k == 0 else (y0, y1) if k > 0 else (-y1, -y0)
        block(b, M["brick"], (x0, x1), ys, (z, top), skip="b")
        coping(b, M, (x0, x1), ys, top)
    for y, w, z0, h in niches:
        niche(b, M, "left" if s < 0 else "right", abs(x), y, z0, w, h, w * 0.75)


def shield(b, M, o, h):
    """The Order's mark (design.md, Looks of the peoples: an upright cross, its foot longer, in a ring, dark on white)
    on a white shield, on a front at o (its middle)."""
    o = V(o)
    x, out = V((1, 0, 0)), V((0, -1, 0))
    w = h * 0.42
    outline = [(-w, h * 0.5), (w, h * 0.5), (w, -h * 0.05), (w * 0.78, -h * 0.28), (w * 0.4, -h * 0.43), (0, -h * 0.52), (-w * 0.4, -h * 0.43),
               (-w * 0.78, -h * 0.28), (-w, -h * 0.05)]
    grow = [(u * 1.12, v * 1.1) for u, v in outline]
    b.add(extrude(grow, o + out * 0.05, x, UP, 0.1), M["moulded"], "root", "shield")
    b.add(extrude(outline, o + out * 0.09, x, UP, 0.1), M["plaster"], "root", "shield")
    face = o + out * 0.145 + UP * h * 0.04
    r = h * 0.33
    circle = lambda q: [(q * math.cos(2 * math.pi * k / 20), q * math.sin(2 * math.pi * k / 20)) for k in range(20)]  # noqa: E731
    b.add(ring_frame(circle(r * 0.84), circle(r), face, x, UP, 0.03), M["mark"], "root", "mark")
    t = h * 0.035
    raised(b, face - UP * r * 0.05, UP * r * 0.72, x * t, out * 0.02, M["mark"], "mark")
    raised(b, face + UP * r * 0.2, x * r * 0.5, UP * t, out * 0.022, M["mark"], "mark")


def leaf(b, M, x, y, z, side_out):
    """A plank gate leaf standing along y against a wall, iron straps on the side the way runs past (side_out +-1)."""
    block(b, M["planks"], (x - 0.06, x + 0.06), y, z, skip="")
    for zz in (0.2, 0.55, 0.85):
        h = z[0] + (z[1] - z[0]) * zz
        block(b, M["iron"], (x + side_out * 0.06 - 0.02, x + side_out * 0.06 + 0.02), (y[0] + 0.05, y[1] - 0.05), (h - 0.07, h + 0.07), skip="")


# ---------------------------------------------------------------- the pieces


def wall(b, M, length):
    hl, t = length / 2, 0.8
    foot(b, M, (-hl, hl), (-t, t), 1.05)
    # The foot's `out` would run past the ends into the next stretch: cut back to the piece's length.
    for v in b.verts:
        v.x = max(-hl, min(hl, v.x))
    block(b, M["brick"], (-hl, hl), (-t, t), (1.05, WALL_TOP), skip="b", front=M["net"])
    corbels(b, M, "front", t, hl, (WALL_TOP - 0.75, WALL_TOP - 0.1), 0.3)
    block(b, M["brick"], (-hl, hl), (-t - 0.3, -t + 0.25), (WALL_TOP - 0.1, WALL_TOP + 0.9), skip="")
    block(b, M["plaster"], (-hl, hl), (-t - 0.33, -t - 0.2), (WALL_TOP + 0.1, WALL_TOP + 0.5), skip="kb")
    n = round(length / 1.6)
    if length < WALL_STEP:
        n = 2
    pitch = length / n
    for k in range(n):
        c = -hl + (k + 0.5) * pitch
        w = 0.5 * pitch / 1.6
        block(b, M["brick"], (c - w, c + w), (-t - 0.3, -t + 0.25), (WALL_TOP + 0.9, WALL_TOP + 1.65), skip="b")
        coping(b, M, (c - w, c + w), (-t - 0.3, -t + 0.25), WALL_TOP + 1.65)
    # The yard's side: relieving arches in the brick.
    for k in range(round(length / 4)):
        niche(b, M, "back", t, -hl + 2 + 4 * k, 1.1, 2.7, 3.4, 1.5, "brick", 0.3)


def build_order_wall(b, M):
    wall(b, M, WALL_STEP)


def build_order_wall_short(b, M):
    wall(b, M, WALL_STEP / 2)


def build_order_tower(b, M):
    r, head = 2.8, 3.1
    foot(b, M, (-r, r), (-r, r), 1.5, 0.25)
    block(b, M["net"], (-r, r), (-r, r), (1.5, 8.6), skip="bt")
    for face in AXES:
        corbels(b, M, face, r, head, (7.9, 8.6), head - r, 0.75)
    block(b, M["brick"], (-head, head), (-head, head), (8.6, 12.2), skip="t")
    band(b, M, (-head, head), (-head, head), (8.75, 9.05))
    band(b, M, (-head, head), (-head, head), (11.7, 12.0))
    for face in AXES:
        for a in (-2.0, 0.0, 2.0):
            if a:
                niche(b, M, face, head, a, 9.4, 1.0, 2.0, 0.8)
            else:
                window(b, M, face, head, a, 9.4, 1.0, 2.0, 0.8)
    for face in ("front", "right"):
        slit(b, M, face, r, 0.0, 2.6)
        slit(b, M, face, r, 0.0, 5.4)
    # The door into the yard, on the back between the two walls.
    o, along, out = niche(b, M, "back", r, 1.9, 0.0, 0.95, 2.1, 0.6, "oak", 0.14, c=V((0, 0.25, 0)))
    for z in (0.5, 1.3):
        raised(b, o + out * 0.025 + UP * z, along * 0.42, UP * 0.05, out * 0.03, M["iron"], "strap")
    pyramid(b, M, (0, 0), head, 12.2, 18.2)


def build_order_gate(b, M):
    hx, hy, up, top = 4.5, 3.2, 6.0, 9.6
    w2 = GATE_W / 2
    curve = arch(GATE_W, GATE_H, GATE_RISE)  # from the left foot by the right one, over the point back to the left
    for s in (-1, 1):
        x = (s * w2, s * hx) if s > 0 else (-hx, -w2)
        foot(b, M, x, (-hy, hy), 1.05)
    # The foot keeps out of the way.
    for v in b.verts:
        if abs(v.x) < w2:
            v.x = math.copysign(w2, v.x)
    # The piers' faces and the wall over the arch, front and back; the passage's walls and vault.
    shoulder = GATE_H - GATE_RISE
    over = curve[1:]
    for y, out, mat in ((-hy, -1, M["net"]), (hy, 1, M["brick"])):
        verts, faces = [], []

        def quad(pts):
            base = len(verts)
            verts.extend(V((px, y, pz)) for px, pz in pts)
            faces.append(orient(verts, list(range(base, base + len(pts))), V((0, out, 0))))

        for s in (-1, 1):
            quad([(s * w2, 1.05), (s * hx, 1.05), (s * hx, shoulder), (s * w2, shoulder)])
            quad([(s * w2, shoulder), (s * hx, shoulder), (s * hx, top), (s * w2, top)])
        for (u0, v0), (u1, v1) in zip(over, over[1:]):
            if v0 < shoulder - 1e-6 or v1 < shoulder - 1e-6 or abs(u0 - u1) < 1e-6:
                continue
            quad([(u0, v0), (u0, top), (u1, top), (u1, v1)])
        b.add(metric(verts, faces), mat, "root", "wall")
        verts, faces, fuv = ring_frame(curve, arch(GATE_W, GATE_H, GATE_RISE, 0.32), (0, y + out * 0.04, 0), (1, 0, 0) if out < 0 else (-1, 0, 0), UP, 0.2)
        b.add((verts, faces[3:], fuv[3:]), M["moulded"], "root", "surround")  # the first three close it from foot to foot: a bar over the way
    verts, faces = [], []
    for (u0, v0), (u1, v1) in zip(over, over[1:]):
        base = len(verts)
        verts.extend(V(p) for p in ((u0, -hy, v0), (u1, -hy, v1), (u1, hy, v1), (u0, hy, v0)))
        inward = V((-(u0 + u1) / 2, 0, -0.6 if (v0 + v1) / 2 > shoulder else 0))
        faces.append(orient(verts, list(range(base, base + 4)), inward))
    for s in (-1, 1):
        base = len(verts)
        verts.extend(V(p) for p in ((s * w2, -hy, 0 - FOOT), (s * w2, hy, 0 - FOOT), (s * w2, hy, shoulder), (s * w2, -hy, shoulder)))
        faces.append(orient(verts, list(range(base, base + 4)), V((-s, 0, 0))))
    b.add(metric(verts, faces), M["brick"], "root", "passage")
    for s in (-1, 1):
        verts = [V(p) for p in ((s * hx, -hy, 1.05), (s * hx, hy, 1.05), (s * hx, hy, top), (s * hx, -hy, top))]
        b.add(metric(verts, [orient(verts, [0, 1, 2, 3], V((s, 0, 0)))]), M["brick"], "root", "wall")
    # Two buttress towers either side of the way in front.
    for s in (-1, 1):
        x = (2.6, 4.5) if s > 0 else (-4.5, -2.6)
        foot(b, M, x, (-hy - 0.9, -hy + 0.1), 1.05, 0.12)
        block(b, M["net"], x, (-hy - 0.9, -hy + 0.1), (1.05, 10.4), skip="b")
        cx = s * 3.55
        niche(b, M, "front", hy + 0.9, cx, 6.3, 0.9, 2.9, 0.7)
        slit(b, M, "front", hy + 0.9, cx, 2.4)
        block(b, M["plaster"], (x[0] - 0.04, x[1] + 0.04), (-hy - 0.94, -hy + 0.1), (9.6, 9.95), skip="")
        pyramid(b, M, (cx, -hy - 0.35), 0.95, 10.4, 13.2, 0.18)
    # The chamber over the way: the shield, windows, friezes, a corbelled machicolation.
    block(b, M["plaster"], (-hx - 0.04, hx + 0.04), (-hy - 0.05, hy + 0.05), (9.0, 9.35), skip="")
    block(b, M["moulded"], (-2.6, 2.6), (-hy - 0.12, -hy + 0.05), (5.35, 5.5), skip="")
    shield(b, M, (0, -hy, 7.25), 1.9)
    for a in (-1.75, 1.75):
        window(b, M, "front", hy, a, 6.1, 0.7, 2.1, 0.6)
    for a in (-2.6, 0.0, 2.6):
        window(b, M, "back", hy, a, 6.1, 0.9, 2.1, 0.7)
    rise = 4.6
    saddle_roof(b, M, hx - 0.65, hy, top, rise)
    for s in (-1, 1):
        stepped_gable(b, M, s, s * hx, hy, top, rise, 3, [(y, 0.62, top + 0.5, h) for y, h in ((-1.85, 1.6), (-0.92, 2.9), (0.0, 4.1), (0.92, 2.9), (1.85, 1.6))])
    # The leaves, open inwards against the passage's walls, and the portcullis' teeth in the vault.
    for s in (-1, 1):
        leaf(b, M, s * (w2 - 0.09), (-1.2, 0.45), (0.06, 2.75), -s)
    bars = [-1.35 + 0.45 * k for k in range(7)]
    for x in bars:
        block(b, M["oak"], (x - 0.05, x + 0.05), (-2.35, -2.25), (3.35, GATE_H), skip="t")
        tip = V((x, -2.3, 3.1))
        verts = [V((x - 0.05, -2.35, 3.35)), V((x + 0.05, -2.35, 3.35)), V((x + 0.05, -2.25, 3.35)), V((x - 0.05, -2.25, 3.35)), tip]
        b.add(metric(verts, [orient(verts, [k, (k + 1) % 4, 4], (verts[k] + verts[(k + 1) % 4]) / 2 - V((x, -2.3, 3.35))) for k in range(4)]),
              M["iron"], "root", "portcullis")
    for z in (3.55, 3.95):
        block(b, M["oak"], (-1.55, 1.55) if z < 3.6 else (-1.2, 1.2), (-2.4, -2.2), (z - 0.05, z + 0.05), skip="")


def build_order_convent(b, M):
    hx, hy, top, rise = 10.0, 5.0, 9.9, 6.8
    foot(b, M, (-hx, hx), (-hy, hy), 1.2, 0.2)
    block(b, M["brick"], (-hx, hx), (-hy, hy), (1.2, top), skip="bt", front=M["net"])
    band(b, M, (-hx, hx), (-hy, hy), (4.35, 4.6), 0.06, "moulded")
    band(b, M, (-hx, hx), (-hy, hy), (9.2, 9.6), 0.05)
    for face in ("front", "back"):
        corbels(b, M, face, hy, hx, (8.85, 9.2), 0.14, 0.8, 0.25)
        for a in (-7.0, -4.2, 0.0, 4.2, 7.0):
            if a or face == "back":
                window(b, M, face, hy, a, 5.2, 1.3, 3.5, 1.1)
                window(b, M, face, hy, a, 1.9, 0.9, 1.7, 0.6)
    for face in ("left", "right"):
        for a in (-1.9, 1.9):
            window(b, M, face, hx, a, 5.2, 1.2, 3.4, 1.0)
        window(b, M, face, hx, 0.0, 1.9, 0.9, 1.7, 0.6)
    saddle_roof(b, M, hx - 0.65, hy, top, rise, 0.45)
    for s in (-1, 1):
        stepped_gable(b, M, s, s * hx, hy, top, rise, 4,
                      [(y, 0.7, top + 0.6, h) for y, h in ((-3.33, 1.6), (-2.22, 3.1), (-1.11, 4.6), (0.0, 6.1), (1.11, 4.6), (2.22, 3.1), (3.33, 1.6))])
    # A turret on each corner.
    for sx in (-1, 1):
        for sy in (-1, 1):
            cx, cy, r = sx * hx, sy * hy, 1.15
            foot(b, M, (cx - r, cx + r), (cy - r, cy + r), 1.2, 0.2)
            block(b, M["net"], (cx - r, cx + r), (cy - r, cy + r), (1.2, 12.6), skip="bt")
            band(b, M, (cx - r, cx + r), (cy - r, cy + r), (9.2, 9.6), 0.05)
            band(b, M, (cx - r, cx + r), (cy - r, cy + r), (12.1, 12.4), 0.05)
            c = V((cx, cy, 0))
            for face in ("front" if sy < 0 else "back", "left" if sx < 0 else "right"):
                niche(b, M, face, r, 0.0, 10.0, 0.9, 1.9, 0.7, c=c)
                niche(b, M, face, r, 0.0, 5.4, 0.35, 1.6, 0.3, "glass", 0.12, c=c)
            for face in ("back" if sy < 0 else "front", "right" if sx < 0 else "left"):
                niche(b, M, face, r, 0.0, 10.0, 0.9, 1.9, 0.7, c=c)
            pyramid(b, M, (cx, cy), r, 12.6, 16.4, 0.22)
    # The porch: a gabled block with the hall's double door, a step before it, the shield over it.
    pw, py = 2.2, 6.2
    foot(b, M, (-pw, pw), (-py, -hy + 0.1), 1.05, 0.0)
    block(b, M["brick"], (-pw, pw), (-py, -hy + 0.1), (1.05, 5.4), skip="bt")
    niche(b, M, "front", py, 0.0, 0.12, 2.0, 3.0, 1.2, "glass", 0.34)  # dark between the leaves
    for s in (-1, 1):
        door = [(u, v) for u, v in arch(1.9, 2.85, 1.1) if u * s >= -1e-6]
        door = [(s * 0.012, 0.0)] + [p for p in door if abs(p[0]) > 1e-3] + [(s * 0.012, 2.82)]
        door.sort(key=lambda p: math.atan2(p[1] - 1.2, (p[0] - s * 0.5)))
        b.add(extrude(door, (0, -py - 0.05, 0.12), (1, 0, 0), UP, 0.06), M["planks"], "root", "door")
        for z in (0.55, 1.65):
            raised(b, V((s * 0.45, -py - 0.08, z + 0.12)), V((0.36, 0, 0)), UP * 0.05, V((0, -0.03, 0)), M["iron"], "strap")
        b.add(ellipsoid((s * 0.12, -py - 0.12, 1.2), (0.05, 0.04, 0.05), n=8, rings=5), M["iron"], "root", "knob")
    block(b, M["stone"], (-1.7, 1.7), (-py - 0.9, -py), (-FOOT, 0.12), skip="b")
    shield(b, M, (0, -py, 4.45), 1.35)
    ridge_z = 7.3
    for s in (-1, 1):  # its roof runs into the house's front
        run = V((s * (pw + 0.25), 0, 5.4 - 0.2 - ridge_z))
        n = V((-run.z * s, 0, abs(run.x))).normalized()
        n = V((abs(n.x) * s, 0, n.z))
        mid = V((0, (-py - 0.25 - hy) / 2, ridge_z)) + run / 2 + n * 0.05
        b.add(slab(mid, (0, (py + 0.25 - hy) / 2, 0), run / 2, n * 0.05), M["tile"], "root", "roof")
    verts = [V((-pw, -py, 5.4)), V((pw, -py, 5.4)), V((0, -py, ridge_z - 0.02))]
    b.add(metric(verts, [orient(verts, [0, 1, 2], V((0, -1, 0)))]), M["net"], "root", "gable")
    niche(b, M, "front", py, 0.0, 5.5, 0.5, 0.95, 0.4)
    # Two chimneys through the back slope.
    for x in (-4.5, 4.5):
        block(b, M["brick"], (x - 0.45, x + 0.45), (1.6, 2.5), (top + 2.5, top + rise + 0.6), skip="b")
        band(b, M, (x - 0.45, x + 0.45), (1.6, 2.5), (top + rise + 0.35, top + rise + 0.6), 0.08, "moulded")


BUILDERS = {
    "order_wall": build_order_wall,
    "order_wall_short": build_order_wall_short,
    "order_tower": build_order_tower,
    "order_gate": build_order_gate,
    "order_convent": build_order_convent,
}


# ---------------------------------------------------------------- build


def build_kit(coll, models, builders, M, bake=True, tex_dir=None, only=None, scale=1.0, sizes=TEX_SIZE):
    """Builds a castle's pieces into the collection: {name: obj}; each obj gets obj["texture"] = image name when baked,
    `scale` times its size in `sizes` (a quick look: 0.5)."""
    coll = common.clear_collection(coll)
    objs = {}
    for k, name in enumerate(models):
        if only and name not in only:
            continue
        b = Builder()
        builders[name](b, M)
        obj = common.finish_mesh(b, coll, name)
        obj.data.set_sharp_from_angle(angle=math.radians(35))
        obj.location = (k * SPACING, 0, 0)
        flat = village.press_flat(obj, b)
        common.uv_unwrap(obj, b.tags, {tag: ((0, 0, 0), 1.6) for tag in ("bar", "strap", "mark", "spike")})
        for v, co in zip(obj.data.vertices, flat):
            v.co = co
        if bake:
            out = tex_dir or bpy.app.tempdir or "/tmp"
            tex = common.bake_texture(obj, os.path.join(out, "%s.png" % name), int(sizes.get(name, 2048) * scale), name, ao_distance=0.8)
            common.use_baked_material(obj, tex)
            obj["texture"] = tex.name
        objs[name] = obj
        (x0, x1), (y0, y1), (z0, z1) = trees.extents(obj)
        print("{}: {} verts, {} tris, x {:.2f}..{:.2f}, y {:.2f}..{:.2f}, z {:.2f}..{:.2f} (m)".format(
            name, len(obj.data.vertices), common.tri_count(obj), x0, x1, y0, y1, z0, z1))
    return objs


def build(bake=True, tex_dir=None, only=None, scale=1.0):
    return build_kit(COLL, MODELS, BUILDERS, materials(), bake, tex_dir, only, scale)


export = village.export


def command_line(args, build):
    """The CLI of a castle's script (the docstring's line): `build` its own."""
    bpy.ops.wm.read_factory_settings(use_empty=True)
    chosen = args[args.index("--only") + 1].split(",") if "--only" in args else None
    exporting = "--export" in args
    tex_dir = os.path.join(REPO, "media", "textures", "decor")
    made = build(bake=exporting or "--bake" in args or "--review" in args, tex_dir=tex_dir if exporting else None, only=chosen,
                 scale=0.5 if "--quick" in args else 1.0)
    if "--review" in args:
        village.review(args[args.index("--review") + 1], made)
    if exporting:
        export(made)


if __name__ == "__main__" and "--" in sys.argv:
    command_line(sys.argv[sys.argv.index("--") + 1 :], build)
