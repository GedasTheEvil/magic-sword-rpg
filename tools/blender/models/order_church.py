"""The Order's brick church (plan stone-church): the stone church of Ritterburg and of every later town in the Order's
lands, unlike the tarred wooden one (`village.py` `build_wooden_church`). Static decor in real metres as `village.py`,
whose parts it uses; textures and materials of its own (`order_church_*`).

    MCP:  p = ".../tools/blender/models/order_church.py"; g = {"__file__": p, "__name__": "order_church"}
          exec(open(p).read(), g); g["build"](bake=False)      # then g["export"](objs)
    CLI:  blender -b --python tools/blender/models/order_church.py -- [--export] [--bake] [--review OUT_DIR]

Blender space: Z up, metres, the front (the door, at x = 0) to -Y; the game's Z is -Y here.

* stone_church: North German brick Gothic, 22 m long, 21 m to the tower's cross. Dark red brick on a fieldstone foot:
  a massive square west tower (5.4 m) with a saddle roof between two stepped gables, tall whitewashed blind niches in
  them and up the tower, pairs of sound holes, the Order's shield (a black cross on white) over a pointed door in three
  stepped arches; the nave (8.4 m wide, the ridge at 13 m) with buttresses between tall pointed windows, stepped gables
  at both ends, a whitewashed band under the eaves; a lower chancel with a stepped gable of its own; red tile roofs.
  Boxes: the tower with the door's arches (first), the nave and the chancel, both with their buttresses.
"""

import importlib
import math
import os
import sys

import bpy
from mathutils import Vector as V

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import common  # noqa: E402
import village  # noqa: E402

importlib.reload(village)
from common import REPO, Builder  # noqa: E402
from trees import colour_ramp, fresh, multiply, noise_ramp  # noqa: E402
from village import _face, arch, box, cross, raised, ring_frame, sides_only  # noqa: E402

COLL = "order_church_new"
NAME = "stone_church"
TEX_SIZE = 2048  # a wall 22 m long: at 1024 a brick is under two texels high
UP = V((0, 0, 1))
SINK = 0.2  # the foot below the ground

village.COL.update({
    "order_church_white": (0.62, 0.57, 0.47),
    "order_church_glazed": (0.085, 0.040, 0.032),
    "order_church_oak": (0.135, 0.080, 0.045),
    "order_church_oak_dark": (0.05, 0.030, 0.018),
    "order_church_oak_pale": (0.21, 0.135, 0.08),
    "order_church_black": (0.02, 0.02, 0.022),
    "order_church_pane": (0.035, 0.055, 0.075),
    "order_church_lead": (0.20, 0.19, 0.18),
})


def brick_material():
    """Dark red brick in courses along the "pattern" uv (metres), some of them burnt nearly black, pale mortar."""
    mat, nt = fresh("order_church_brick")
    new, link = nt.nodes.new, nt.links.new
    uv = new("ShaderNodeUVMap")
    uv.uv_map = "pattern"
    brick = new("ShaderNodeTexBrick")
    brick.offset = 0.5
    for key, value in (("Scale", 1.0), ("Mortar Size", 0.012), ("Mortar Smooth", 0.2), ("Brick Width", 0.36), ("Row Height", 0.14), ("Bias", -0.1)):
        brick.inputs[key].default_value = value
    brick.inputs["Color1"].default_value = (0.20, 0.050, 0.028, 1)
    brick.inputs["Color2"].default_value = (0.33, 0.098, 0.050, 1)
    brick.inputs["Mortar"].default_value = (0.27, 0.19, 0.14, 1)
    link(uv.outputs["UV"], brick.inputs["Vector"])
    coord = new("ShaderNodeTexCoord")
    grain = noise_ramp(nt, coord, 5.0, 5.0, (0.35, 0.8), (0.65, 1.12), rough=0.6)
    stain = noise_ramp(nt, coord, 0.45, 4.0, (0.35, 0.74), (0.68, 1.1))
    sep = new("ShaderNodeSeparateXYZ")
    link(coord.outputs["Object"], sep.inputs[0])
    damp = new("ShaderNodeMapRange")  # darker towards the foot
    for key, value in (("From Min", 0.6), ("From Max", 2.6), ("To Min", 0.72), ("To Max", 1.0)):
        damp.inputs[key].default_value = value
    link(sep.outputs["Z"], damp.inputs["Value"])
    foot = colour_ramp(nt, damp.outputs["Result"], [(0.0, (0.0,) * 3), (1.0, (1.0,) * 3)])
    out = multiply(nt, brick.outputs["Color"], [grain.outputs["Color"], stain.outputs["Color"], foot])
    link(out, nt.nodes["Principled BSDF"].inputs["Base Color"])
    common.relief(nt, (common.joints(nt, brick, 0.03), 0.014), (grain.outputs["Color"], 0.008))
    return mat


def materials():
    flat = village.flat_material
    return {
        "brick": brick_material(),
        "tile": village.roof_tile_material(),
        "ridge": flat("ridge_tile", "tile", 0.25),
        "fieldstone": village.fieldstone_material(),
        "white": flat("order_church_white", "order_church_white", 0.12),
        "glazed": flat("order_church_glazed", "order_church_glazed", 0.3),
        "black": flat("order_church_black", "order_church_black", 0.1),
        "pane": flat("order_church_pane", "order_church_pane", 0.35),
        "lead": flat("order_church_lead", "order_church_lead", 0.1),
        "iron": flat("iron", "iron", 0.25),
        "oak": village.planks_material("x", "order_church_oak"),
    }


# ---------------------------------------------------------------- parts


def quad(b, p, mat, out, tag, uvs=None):
    """A single face through four points (its uv: metres along its first edge and across it), facing `out`."""
    p = [V(q) for q in p]
    if uvs is None:
        eu = (p[1] - p[0]).normalized()
        ev = (p[3] - p[0]) - eu * (p[3] - p[0]).dot(eu)
        ev.normalize()
        uvs = [((q - p[0]).dot(eu), (q - p[0]).dot(ev)) for q in p]
    faces, fuv = [], []
    _face(faces, fuv, p, [0, 1, 2, 3], uvs, V(out))
    b.add((p, faces, fuv), mat, "root", tag)


def wall(b, M, p0, p1, z0, z1, mat="brick"):
    """An upright wall from p0 to p1 (x, y), its outside on the right hand going there; the courses level all round."""
    a, c = V((*p0, 0)), V((*p1, 0))
    lu = (c - a).length
    quad(b, [a + UP * z0, c + UP * z0, c + UP * z1, a + UP * z1], M[mat], (c - a).cross(UP), "wall",
         [(0, z0), (lu, z0), (lu, z1), (0, z1)])


def solid(b, M, points, o, eu, ev, thick, faces=(1, -1), cap="tile"):
    """The polygon `points` (u, v; anticlockwise) on the plane o + eu u + ev v, `thick` across it (centred): brick, its
    edges that look up under `cap`, those that look down left out; faces: which of its two sides show."""
    o, eu, ev = V(o), V(eu), V(ev)
    en = eu.cross(ev).normalized()
    n = len(points)
    for s in (1, -1):
        if s not in faces:
            continue
        verts = [o + eu * u + ev * v + en * (s * thick / 2) for u, v in points]
        order = list(range(n)) if s > 0 else list(range(n))[::-1]
        b.add((verts, [order], [[points[k] for k in order]]), M["brick"], "root", "wall")
    for k in range(n):
        p, q = points[k], points[(k + 1) % n]
        d = V((q[0] - p[0], q[1] - p[1], 0))
        out = eu * d.y - ev * d.x
        if out.normalized().z < -0.1 or d.length < 1e-6:
            continue
        a, c = o + eu * p[0] + ev * p[1], o + eu * q[0] + ev * q[1]
        h = en * (thick / 2)
        if out.normalized().z > 0.1:
            lift = out.normalized() * 0.05  # the cap: a course of tiles, a little proud on both sides
            h2 = en * (thick / 2 + 0.06)
            quad(b, [a - h2 + lift, a + h2 + lift, c + h2 + lift, c - h2 + lift], M[cap], out, "cap")
            for s in (1, -1):
                quad(b, [a + h2 * s + lift, c + h2 * s + lift, c + h2 * s - lift, a + h2 * s - lift], M["ridge"], en * s, "cap")
        else:
            quad(b, [a - h, a + h, c + h, c - h], M["brick"], out, "wall", [(0, p[1]), (thick, p[1]), (thick, q[1]), (0, q[1])])


def niche(b, M, o, along, w, h, rise, mat="white"):
    """A blind niche on a wall, its foot's middle at o: a whitewashed pointed panel in a frame of glazed brick."""
    o, along = V(o), V(along)
    out = along.cross(UP)
    pts = arch(w, h, rise)
    panel = [o + out * 0.02 + along * u + UP * v for u, v in pts]
    order = list(range(len(pts)))
    faces, fuv = [], []
    _face(faces, fuv, panel, order, pts, out)
    b.add((panel, faces, fuv), M[mat], "root", "niche")
    b.add(ring_frame(pts, arch(w, h, rise, 0.1), o + out * 0.04, along, UP, 0.08), M["brick"], "root", "frame")


def window(b, M, o, along, w, h, rise):
    """A tall pointed window: dark leaded glass behind a pale mullion that forks into two lancets, a frame in two steps
    (glazed, brick), a sloping sill."""
    o, along = V(o), V(along)
    out = along.cross(UP)
    niche(b, M, o, along, w, h, rise, "pane")
    b.add(ring_frame(arch(w, h, rise, 0.1), arch(w, h, rise, 0.24), o + out * 0.06, along, UP, 0.14), M["glazed"], "root", "frame")
    b.add(village.slab(o + out * 0.1 - UP * 0.07, along * (w / 2 + 0.3), out * 0.13, UP * 0.07), M["white"], "root", "frame")
    face = o + out * 0.02
    fork = h - rise * 1.05
    raised(b, face + UP * (fork / 2), UP * (fork / 2), along * 0.055, out * 0.05, M["white"], "bar")
    for s in (-1, 1):  # the lancets' heads
        c = face + along * (s * w / 4) + UP * (fork - 0.25)
        lancet = arch(w / 2 - 0.1, 0.25 + rise * 0.62, rise * 0.55)
        b.add(ring_frame(lancet, arch(w / 2 - 0.1, 0.25 + rise * 0.62, rise * 0.55, 0.075), c + out * 0.025, along, UP, 0.05), M["white"], "root", "bar")
    n = max(2, round(fork / 0.62))
    for k in range(1, n):
        raised(b, face + UP * (fork * k / n), along * (w / 2), UP * 0.022, out * 0.025, M["lead"], "bar")


def sound_hole(b, M, o, along, w, h, rise):
    o, along = V(o), V(along)
    out = along.cross(UP)
    niche(b, M, o, along, w, h, rise, "black")
    n = 7
    for k in range(n):
        raised(b, o + out * 0.02 + UP * ((h - rise * 0.6) * (k + 0.5) / n), along * (w / 2), UP * 0.075, out * 0.06, M["oak"], "slat")


def stepped_gable(b, M, y, out, hw, z, pitch, steps, faces=(1, -1), niches=True, thick=0.5):
    """A gable climbing in steps above its roof (half hw wide at z), its outer face at y, looking to `out` (-1 the
    front, 1 the back); in each step a tall whitewashed niche. Returns its top."""
    w = hw / (steps + 0.5)
    tp = math.tan(pitch)
    top = lambda k: z + min((k + 1) * w, hw) * tp + (0.45 if k < steps else 0.75)  # noqa: E731
    right = []
    for k in range(steps + 1):
        x = hw - k * w
        right += [(x, z if k == 0 else top(k - 1)), (x, top(k))]
    pts = right + [(-u, v) for u, v in reversed(right)]
    pts = [p for k, p in enumerate(pts) if p != pts[k - 1]]
    along = V((-out, 0, 0))
    solid(b, M, pts, (0, y - out * thick / 2, 0), along, UP, thick, faces)
    if niches:
        for k in range(steps + 1):
            for s in ((-1, 1) if k < steps else (0,)):
                x = s * (hw - (k + 0.5) * w)
                foot = z + 0.25
                height = top(k) - foot - 0.32
                if height > 0.6:
                    niche(b, M, (x, y, foot), along, w * 0.52, height, w * 0.42)
    return top(steps)


def saddle_roof(b, M, y0, y1, hw, z, pitch, over=0.32):
    """The roof between two gables: the ridge from y0 to y1, tiles, the eaves `over` out of the walls."""
    tp = math.tan(pitch)
    ridge = z + hw * tp + 0.1
    for s in (-1, 1):
        eave = V((s * (hw + over), 0, z + 0.1 - over * tp))
        r0, r1 = V((0, y0, ridge)), V((0, y1, ridge))
        e0, e1 = V((eave.x, y0, eave.z)), V((eave.x, y1, eave.z))
        quad(b, [r0, r1, e1, e0], M["tile"], (s, 0, 0.5), "roof")
        d = V((0, 0, -0.13))
        quad(b, [e0, e1, e1 + d, e0 + d], M["ridge"], (s, 0, 0), "eave")
        w0, w1 = V((s * hw, y0, eave.z - 0.13)), V((s * hw, y1, eave.z - 0.13))
        quad(b, [e0 + d, e1 + d, w1, w0], M["ridge"], (0, 0, -1), "eave")
    b.add(village.log((0, y0, ridge), (0, y1, ridge), 0.12), M["ridge"], "root", "roof")


def buttress(b, M, foot, out, height, deep=0.95, wide=0.75):
    """A brick buttress in two stages, each with a tiled slope, from its foot's middle (x, y) on the wall."""
    out = V((*out, 0))
    z1 = height * 0.55
    pts = [(0, 0.5), (deep, 0.5), (deep, z1), (deep * 0.55, z1 + 0.5), (deep * 0.55, height - 0.6), (0, height)]
    solid(b, M, pts, V((*foot, 0)), out, UP, wide)
    c = V((*foot, 0)) + out * (deep / 2)
    size = (deep + 0.14, wide + 0.28) if abs(out.x) > 0.5 else (wide + 0.28, deep + 0.14)
    village.plinth(b, M, c + out * 0.07 + UP * ((0.7 - SINK) / 2), (*size, 0.7 + SINK))


def band(b, M, x0, x1, y0, y1, z0, z1, mat, proud=0.05):
    b.add(sides_only(box(((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2), (x1 - x0 + 2 * proud, y1 - y0 + 2 * proud, z1 - z0))), M[mat], "root", "band")


def portal(b, M, y):
    """The door: two plank leaves under a pointed arch in three brick steps, each further out, the middle one glazed."""
    w, h, rise = 1.7, 3.1, 1.45
    o = V((0, y, 0.0))
    front = V((0, -1, 0))
    door = [o + front * 0.03 + V((u, 0, v)) for u, v in arch(w, h, rise)]
    faces, fuv = [], []
    _face(faces, fuv, door, list(range(len(door))), arch(w, h, rise), front)
    b.add((door, faces, fuv), M["oak"], "root", "door")
    for k, (mat, proud) in enumerate((("brick", 0.18), ("glazed", 0.30), ("brick", 0.42))):
        b.add(ring_frame(arch(w, h, rise, 0.24 * k), arch(w, h, rise, 0.24 * (k + 1)), o + front * (proud / 2), (1, 0, 0), UP, proud), M[mat], "root", "arch")
    raised(b, o + front * 0.03 + UP * 1.45, UP * 1.45, (0.02, 0, 0), front * 0.02, M["black"], "bar")
    for x in (-1, 1):
        for z in (0.55, 1.35, 2.0):
            raised(b, o + V((x * 0.45, -0.03, z)), (0.34, 0, 0), (0, 0, 0.05), (0, -0.03, 0), M["iron"], "bar")
        b.add(box(o + V((x * 0.13, -0.07, 1.1)), (0.05, 0.08, 0.2)), M["iron"], "root", "bar")


def shield(b, M, o, size):
    """The Order's shield on the front: white, a black cross to its edges, a dark rim."""
    pts = [(-0.5, 0.6), (-0.5, 0.0), (-0.42, -0.25), (-0.24, -0.47), (0.0, -0.65), (0.24, -0.47), (0.42, -0.25), (0.5, 0.0), (0.5, 0.6)]
    pts = [(u * size, v * size) for u, v in pts]
    o = V(o)
    village.carved(b, [(u * 1.12, v * 1.1) for u, v in pts], o + V((0, -0.05, 0)), (1, 0, 0), UP, 0.1, M["black"], "shield")
    village.carved(b, pts, o + V((0, -0.08, 0)), (1, 0, 0), UP, 0.1, M["white"], "shield")
    raised(b, o + V((0, -0.13, -0.02 * size)), (0, 0, 0.58 * size), (0.09 * size, 0, 0), (0, -0.02, 0), M["black"], "shield")
    raised(b, o + V((0, -0.13, 0.17 * size)), (0.47 * size, 0, 0), (0, 0, 0.09 * size), (0, -0.025, 0), M["black"], "shield")


# ---------------------------------------------------------------- the church


def build_stone_church(b, M):
    T, N, C = 2.7, 4.2, 2.9  # half widths: the tower, the nave, the chancel
    y0, y1, y2, y3 = -11.0, -5.6, 6.2, 11.0  # the tower's front, the nave's, the chancel's start, its end
    zt, zn, zc = 14.2, 7.0, 5.4  # the walls' tops
    pt, pn, pc = math.radians(56), math.radians(54), math.radians(54)
    foot = 0.7
    for hw, a, c in ((T, y0 + 0.12, y1), (N, y1, y2), (C, y2, y3)):  # the tower's flush in front: the door is before it
        village.plinth(b, M, (0, (a + c) / 2, (foot - SINK) / 2), (2 * hw + 0.24, c - a + 0.24, foot + SINK))
    # The walls, without what another part hides.
    wall(b, M, (-T, y0), (T, y0), foot, zt)
    wall(b, M, (T, y0), (T, y1), foot, zt)
    wall(b, M, (T, y1), (-T, y1), zn + 1.5, zt)
    wall(b, M, (-T, y1), (-T, y0), foot, zt)
    wall(b, M, (N, y1), (N, y2), foot, zn)
    wall(b, M, (-N, y2), (-N, y1), foot, zn)
    for s in (-1, 1):
        ends = [(s * T, y1), (s * N, y1)], [(s * C, y2), (s * N, y2)]
        wall(b, M, *(ends[0] if s > 0 else ends[0][::-1]), foot, zn)
        wall(b, M, *(ends[1][::-1] if s > 0 else ends[1]), foot, zn)
    wall(b, M, (C, y2), (C, y3), foot, zc)
    wall(b, M, (C, y3), (-C, y3), foot, zc)
    wall(b, M, (-C, y3), (-C, y2), foot, zc)
    # The roofs between their stepped gables.
    saddle_roof(b, M, y0 + 0.5, y1 - 0.5, T, zt, pt)
    saddle_roof(b, M, y1 + 0.5, y2 - 0.5, N, zn, pn)
    saddle_roof(b, M, y2, y3 - 0.5, C, zc, pc)
    top = stepped_gable(b, M, y0, -1, T, zt, pt, 3)
    stepped_gable(b, M, y1, 1, T, zt, pt, 3)
    stepped_gable(b, M, y1, -1, N, zn, pn, 5, niches=False)
    stepped_gable(b, M, y2, 1, N, zn, pn, 5)
    stepped_gable(b, M, y3, 1, C, zc, pc, 4)
    cross(b, M, (0, y0 + 0.25, top), 1.5, 0.06)
    # Whitewashed bands under the eaves, glazed courses under them and between the tower's storeys.
    for hw, a, c, z in ((T, y0, y1, zt), (N, y1, y2, zn), (C, y2, y3, zc)):
        band(b, M, -hw, hw, a, c, z - 0.75, z - 0.3, "white", 0.03)
        band(b, M, -hw, hw, a, c, z - 0.9, z - 0.75, "glazed", 0.07)
        band(b, M, -hw, hw, a, c, z - 0.3, z, "brick", 0.08)
    for z in (5.4, 9.7):
        band(b, M, -T, T, y0, y1, z, z + 0.16, "glazed", 0.08)
    # The tower: the door, the shield, a window over it, blind niches either side; the sound holes on four sides.
    portal(b, M, y0)
    shield(b, M, (0, y0, 4.62), 0.85)
    window(b, M, (0, y0, 6.0), (1, 0, 0), 1.1, 3.1, 1.0)
    ym = (y0 + y1) / 2
    sides = ((V((0, y0, 0)), V((1, 0, 0))), (V((T, ym, 0)), V((0, 1, 0))), (V((0, y1, 0)), V((-1, 0, 0))), (V((-T, ym, 0)), V((0, -1, 0))))
    for k, (o, along) in enumerate(sides):
        for a in (-0.85, 0.85):
            sound_hole(b, M, o + along * a + UP * 10.35, along, 0.95, 2.6, 0.9)
        if k == 2:
            continue
        for a in (-1.72, 1.72) if k == 0 else (-1.5, 0.0, 1.5):
            niche(b, M, o + along * a + UP * 6.0, along, 0.72, 3.1, 0.7)
        if k:
            niche(b, M, o + along * 0 + UP * 1.6, along, 0.72, 3.2, 0.7, "pane")
    for s in (-1, 1):
        buttress(b, M, (s * (T - 0.4), y0), (0, -1), 5.0, 0.4 + 0.02, 0.8)
        buttress(b, M, (s * T, y0 + 0.4), (s, 0), 5.0, 0.8, 0.8)
    # The nave's bays: a buttress, a window, a buttress; the chancel's likewise.
    bays = 3
    step = (y2 - y1 - 0.8) / bays
    for s in (-1, 1):
        along = V((0, s, 0))
        for k in range(bays + 1):
            buttress(b, M, (s * N, y1 + 0.4 + step * k), (s, 0), zn - 1.1)
        for k in range(bays):
            window(b, M, (s * N, y1 + 0.4 + step * (k + 0.5), 1.7), along, 1.5, 4.0, 1.35)
        buttress(b, M, (s * C, y3 - 0.4), (s, 0), zc - 1.0, 0.8)
        buttress(b, M, (s * (C - 0.4), y3), (0, 1), zc - 1.0, 0.8)
        window(b, M, (s * C, (y2 + y3) / 2 - 0.2, 1.5), along, 1.2, 2.9, 1.1)
    window(b, M, (0, y3, 1.5), (-1, 0, 0), 1.6, 2.9, 1.3)


# ---------------------------------------------------------------- build and export


def build(bake=True, tex_dir=None):
    """Returns {name: obj}; obj["texture"] = image name when baked."""
    coll = common.clear_collection(COLL)
    b = Builder()
    build_stone_church(b, materials())
    obj = common.finish_mesh(b, coll, NAME)
    obj.data.set_sharp_from_angle(angle=math.radians(35))
    placed = village.press_flat(obj, b)
    common.uv_unwrap(obj, b.tags, {"bar": ((0, 0, 0), 1.5), "shield": ((0, 0, 0), 1.8), "door": ((0, 0, 0), 1.6)})
    for v, co in zip(obj.data.vertices, placed):
        v.co = co
    if bake:
        out = tex_dir or bpy.app.tempdir or "/tmp"
        tex = common.bake_texture(obj, os.path.join(out, NAME + ".png"), TEX_SIZE, NAME, ao_distance=0.8)
        common.use_baked_material(obj, tex)
        obj["texture"] = tex.name
    (x0, x1), (a0, a1), (z0, z1) = village.trees.extents(obj)
    print("{}: {} verts, {} tris, x {:.2f}..{:.2f}, y {:.2f}..{:.2f}, z {:.2f}..{:.2f} (m)".format(
        NAME, len(obj.data.vertices), common.tri_count(obj), x0, x1, a0, a1, z0, z1))
    return {NAME: obj}


def export(objs, models_dir=None):
    village.export(objs, models_dir or os.path.join(REPO, "media", "models", "decor", "buildings"))


if __name__ == "__main__" and "--" in sys.argv:
    args = sys.argv[sys.argv.index("--") + 1 :]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    exporting = "--export" in args
    textures = os.path.join(REPO, "media", "textures", "decor", "buildings")
    objs = build(bake=exporting or "--bake" in args or "--review" in args, tex_dir=textures if exporting else None)
    if "--review" in args:
        village.review(args[args.index("--review") + 1], objs)
    if exporting:
        export(objs)
