"""The outbuildings and second house shapes of the Germanic and the Slavic towns (plan peoples-outbuildings; design.md,
Buildings of the peoples). Static decor as village.py, whose materials, building parts, bake and export it uses (the
brick ones order_church.py's too): real metres, origin on the ground, the front to -Y here (+z in the game's frame), the
door at x = 0. The front of each stands where the building has it that it takes the place of, so a map swaps the id
and keeps its `door` line.

    CLI:  tools/render.sh -b --python tools/blender/models/outbuildings.py -- [--export] [--bake] [--only ambar] [--review OUT_DIR]

Germanic: dark timber frames with lime-white infill, red tiles, the Order's brick:

* stable_germanic (for `stable`): 10 x 5 m, its eaves to the street, a bay 4.6 m wide open in the middle: two stalls with
  straw, hay racks and a partition, bars across them. The hitching rail stands where the Baltic stable has it.
* barn_germanic (for `barn`): the Order's tithe barn, 10.2 x 7.2 m, 9 m high: a brick foot 1 m high, one double door 3.2 m
  wide, over it the Order's shield and a dormer with the hay hatch.
* storehouse_germanic (for `granary`): a brick store 5.2 x 3.9 m under stepped gables, an arched door, a loft door over it
  with a hoist beam, rope and hook, barred windows.
* timber_frame_cottage (for `timber_frame_house`): one storey, 7.6 x 5.6 m, its eaves to the street, green shutters, a
  dormer. Its front is the house's (y -3.8), so its middle lies 1 m before the origin.
* merchant_house (for `timber_frame_house`): narrow (5.6 m) and three storeys high, 12 m: the ground floor of brick with an
  arched door between two shop windows, their counters let down; each storey juts out 0.3 m; a loft door in the gable, the
  hoist over it, a sack on its rope.

Slavic: honey-coloured logs, board roofs, white carved boards, blue paint:

* stable_slavic (for `stable`): 10 x 4.5 m, the same open bay under a cross gable, blue with a white sun; the rail.
* ambar (for `granary`): the storehouse, 5 x 3.6 m, its gable to the front, raised on posts under flat caps (mice), a small gallery with a
  white rail along the front, steps up.
* izba_long (for `izba`): the izba 2 m deeper, its front where the izba has it, and on its right a covered yard gate 3 m
  wide, shut.
"""

import math
import os
import sys

import bpy
from mathutils import Vector as V
from mathutils import noise

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import common  # noqa: E402
import order_castle  # noqa: E402
import order_church  # noqa: E402
import village  # noqa: E402

# village.py is not reloaded here: order_church.py did, then gave it its colours.
from village import (_face, arch, barge, box, carved, carved_window, door, frame, frame_wall, gable_roof, log, log_walls,  # noqa: E402
                     plinth, raised, rect_frame, ring_frame, sides_only, slab, stone, timber, turn_part, turn_z, wall_axes, wall_point)
from common import REPO, ellipsoid, transform, tube  # noqa: E402
from order_church import quad  # noqa: E402
from trees import lumpy  # noqa: E402

UP = V((0, 0, 1))
X = V((1, 0, 0))
SINK = village.SINK
SUN = [(math.cos(math.radians(t)) * (1.0 if k % 2 else 0.72), math.sin(math.radians(t)) * (1.0 if k % 2 else 0.72)) for k, t in enumerate(range(0, 360, 20))]

village.COL.update({"paint_green": (0.085, 0.16, 0.075), "cloth_sack": (0.40, 0.31, 0.19)})

village_materials = village.materials


def materials():
    M = village_materials()
    flat = village.flat_material
    M.update({
        "cloth_sack": flat("cloth_sack", "cloth_sack", 0.2),
        "paint_green": flat("paint_green", "paint_green", 0.2),
        "brick": order_church.brick_material(),
        "tile": M["roof_tile"],
        "ridge": M["ridge_tile"],
        "white": flat("order_church_white", "order_church_white", 0.12),
        "glazed": flat("order_church_glazed", "order_church_glazed", 0.3),
        "black": flat("order_church_black", "order_church_black", 0.1),
    })
    return M


# ---------------------------------------------------------------- parts


def moved(b, v0, offset):
    """What was added to b since vertex v0, moved."""
    for i in range(v0, len(b.verts)):
        b.verts[i] = b.verts[i] + V(offset)


def panel(b, M, mat, wall, W, D, a0, a1, z0, z1):
    """A flat piece of a wall's face, a0 to a1 along it, z0 to z1 high; nothing behind it."""
    at = lambda a, z: wall_point(wall, W, D, a, 0, z)  # noqa: E731
    quad(b, [at(a0, z0), at(a1, z0), at(a1, z1), at(a0, z1)], M[mat], wall_axes(wall)[1], "wall", [(a0, z0), (a1, z0), (a1, z1), (a0, z1)])


def polygon(b, mat, points, out, tag="gable"):
    """One face through `points`, its uv metres along the ground and up."""
    points = [V(p) for p in points]
    along = UP.cross(V(out)).normalized()
    faces, fuv = [], []
    _face(faces, fuv, points, list(range(len(points))), [(p.dot(along), p.z) for p in points], V(out))
    b.add((points, faces, fuv), mat, "root", tag)


def corner_posts(b, M, W, D, z0, z1):
    for x in (-1, 1):
        for y in (-1, 1):
            b.add(sides_only(box((x * (W / 2 - 0.03), y * (D / 2 - 0.03), (z0 + z1) / 2), (0.24, 0.24, z1 - z0))), M["timber_z"], "root", "post")


def gable(b, M, wall, W, D, z, pitch, split=0.45, middle=True):
    """The plastered gable of `wall` from z up and its timbers: rafters, a tie beam, a collar at `split` of its height, two
    posts under it, struts; a king post over it unless something else sits there (middle False). Returns its height."""
    along, out, axis = wall_axes(wall)
    e = (W if axis == "x" else D) / 2
    rise = e * math.tan(pitch)
    at = lambda v: e - v / math.tan(pitch)  # noqa: E731  half the gable's width v over its foot
    polygon(b, M["lime"], [wall_point(wall, W, D, a, 0, z + v) for a, v in ((-e, 0), (e, 0), (0, rise))], out)
    c = rise * split
    nx, nz = math.sin(pitch) * 0.1, math.cos(pitch) * 0.1
    for s in (-1, 1):
        timber(b, M, wall, W, D, (s * (e - nx), z - nz), (0.0, z + rise - 0.17), 0.2, 0.06)
        timber(b, M, wall, W, D, (s * at(c) * 0.5, z), (s * at(c) * 0.5, z + c), 0.15, 0.045)
        timber(b, M, wall, W, D, (s * (at(c) * 0.5 + 0.08), z + 0.1), (s * (at(c) - 0.1), z + c), 0.13, 0.03)
    timber(b, M, wall, W, D, (-at(0.08), z + 0.08), (at(0.08), z + 0.08), 0.18, 0.052)
    timber(b, M, wall, W, D, (-at(c) + 0.05, z + c), (at(c) - 0.05, z + c), 0.16, 0.05)
    if middle:
        timber(b, M, wall, W, D, (0, z + c), (0, z + rise - 0.3), 0.15, 0.07)
    return rise


def end_boards(b, mat, length, z_r, pitch, ls, v1, v0, **teeth):
    """barge() at both ends of a roof whose ridge runs along x."""
    for e in (-1, 1):
        for s in (-1, 1):
            first = len(b.verts)
            barge(b, mat, s, e * (length / 2 + 0.03), z_r, pitch, ls, v1, v0, **teeth)
            b.verts[first:] = turn_z((b.verts[first:], [], []), 90)[0]


def cross_gable(b, M, RM, x, y, w, z, dh, z_eave, y_eave, main, pitch, front, over=0.3, side=0.18):
    """A gable across a roof whose eave line (y_eave, z_eave) looks to the front, rising at `main`: `w` wide round x, its
    front at y, its own eaves dh over z; front(mat's polygon) fills its face. Returns its ridge's underside."""
    tp = math.tan(pitch)
    z_r = z + dh + w / 2 * tp
    back = y_eave + (z_r + 0.15 - z_eave) / math.tan(main) + 0.1
    polygon(b, front, [(x - w / 2, y, z), (x + w / 2, y, z), (x + w / 2, y, z + dh), (x, y, z_r), (x - w / 2, y, z + dh)] if dh else
            [(x - w / 2, y, z), (x + w / 2, y, z), (x, y, z_r)], (0, -1, 0))
    if dh:  # its cheeks, down to the roof
        for s in (-1, 1):
            deep = y_eave + (z + dh - z_eave) / math.tan(main)
            polygon(b, front, [(x + s * w / 2, y, z), (x + s * w / 2, y, z + dh), (x + s * w / 2, deep, z + dh)], (s, 0, 0))
    length = back - y + over
    gable_roof(b, RM, length, w / 2, z + dh, pitch, "shingle", side, side, heads=False, mat_axis="y",
               place=lambda g: turn_z(g, 90, (x, y - over + length / 2, 0)))
    return z_r


def stalls(b, M, wood, hw, y0, y1, top, seed):
    """Inside a bay open to the front, from -hw to hw between the wall's face y0 and its back y1, `top` high: board walls, a
    ceiling, straw, a partition, a hay rack in each stall, two bars across each (the way in is shut)."""
    quad(b, [(-hw, y1, 0), (hw, y1, 0), (hw, y1, top), (-hw, y1, top)], M["smoked_planks_x"], (0, -1, 0), "inside")
    for s in (-1, 1):
        quad(b, [(s * hw, y0, 0), (s * hw, y1, 0), (s * hw, y1, top), (s * hw, y0, top)], M["smoked_planks_y"], (-s, 0, 0), "inside")
    quad(b, [(-hw, y0, top), (hw, y0, top), (hw, y1, top), (-hw, y1, top)], M["smoked_planks_x"], (0, 0, -1), "inside")
    straw(b, M, -hw, hw, y0 + 0.02, y1, seed)
    b.add(box((0, (y0 + y1) / 2 + 0.15, 0.68), (0.07, y1 - y0 - 0.3, 1.3)), M["smoked_planks_y"], "root", "partition")
    b.add(log((0, y0 + 0.13, 0), (0, y0 + 0.13, top), 0.1), wood["wood_z"], "root", "post")
    for s in (-1, 1):
        x, w = s * hw / 2, hw - 0.5
        for z in (0.62, 1.12):
            b.add(log((s * 0.05, y0 + 0.13, z), (s * hw, y0 + 0.13, z), 0.05, n=6), wood["wood_x"], "root", "bar_across")
        for yr, z in ((y1 - 0.45, 1.65), (y1 - 0.06, 0.92)):
            b.add(log((x - w / 2, yr, z), (x + w / 2, yr, z), 0.04, n=6), wood["wood_x"], "root", "rack")
        for k in range(8):
            xk = x - w / 2 + 0.05 + (w - 0.1) * k / 7
            b.add(log((xk, y1 - 0.08, 0.92), (xk, y1 - 0.45, 1.65), 0.024, n=5), wood["wood_z"], "root", "rack")
        pile = [(-w / 2 + 0.03, 1.5, 0.12), (-w / 4, 1.58, 0.21), (0.0, 1.6, 0.17), (w / 4, 1.56, 0.22), (w / 2 - 0.03, 1.48, 0.12)]
        geo = tube([((x + d, y1 - 0.17, z), q, q * 1.45) for d, z, q in pile], sub=1, n=8, ref=UP)
        b.add(lumpy(geo, V((x, y1 - 0.17, 1.55)), 0.12, 3.0, seed + s), M["hay"], "root", "hay")
    c = V((-hw + 0.55, y1 - 0.75, 0.05))
    b.add(lumpy(ellipsoid(c, (0.55, 0.6, 0.5), n=10, rings=5), c, 0.12, 2.5, seed + 5), M["hay"], "root", "hay")
    b.add(tube([((hw - 0.4, y0 + 0.65, 0.04), 0.13, 0.13), ((hw - 0.4, y0 + 0.65, 0.34), 0.16, 0.16)], sub=1, n=10, ref=X), M["planks_x"], "root", "tub")


def straw(b, M, x0, x1, y0, y1, seed):
    """Straw on a floor, uneven."""
    bump = lambda u, v: 0.05 * noise.noise(V((u * (x1 - x0), v * (y1 - y0), seed * 1.7)))  # noqa: E731
    geo = slab(((x0 + x1) / 2, (y0 + y1) / 2, 0.02), ((x1 - x0) / 2, 0, 0), (0, (y1 - y0) / 2, 0), (0, 0, 0.05), 7, 5, bump)
    b.add(geo, M["hay"], "root", "straw")


def rail(b, wood):
    """The hitching rail, where the Baltic stable has it."""
    for x in (1.8, 4.6):
        b.add(log((x, -4.38, -SINK), (x, -4.38, 1.08), 0.08), wood["wood_z"], "root", "rail")
    b.add(log((1.6, -4.38, 0.98), (4.8, -4.38, 0.98), 0.055), wood["wood_x"], "root", "rail")


def hinge(b, M, c, w):
    raised(b, c, (w / 2, 0, 0), (0, 0, 0.04), (0, -0.025, 0), M["iron"], "iron")


def house_door(b, M, W, D, zp):
    """The timber-framed house's door in the front wall, over a plinth zp high, a stone step before it."""
    yf = -D / 2
    b.add(box((0, yf, zp + 1.05), (1.08, 0.08, 2.0)), M["tarred_planks_x"], "root", "door")
    for z in (zp + 0.45, zp + 1.6):
        hinge(b, M, (0.06, yf - 0.04, z), 0.9)
    b.add(box((-0.38, yf - 0.06, zp + 1.0), (0.05, 0.05, 0.2)), M["iron"], "root", "iron")
    b.add(box((0, yf - 0.4, (0.18 - SINK) / 2), (1.5, 0.6, 0.18 + SINK)), M["fieldstone"], "root", "step")


def hoist(b, M, y, z, reach, drop, load=None):
    """A hoist beam out of a gable at y, its rope and hook `drop` metres down; load: a sack on it."""
    b.add(box((0, y - reach / 2 + 0.1, z), (0.17, reach + 0.2, 0.2)), M["timber_y"], "root", "hoist")
    b.add(slab((0, y - reach * 0.32, z - 0.33), (0.055, 0, 0), V((0, -1, 1)) * (reach * 0.3), V((0, 1, 1)) * 0.035), M["timber_z"], "root", "hoist")
    yr = y - reach + 0.12
    wheel = [(0.12 * math.cos(math.radians(t)), 0.12 * math.sin(math.radians(t))) for t in range(0, 360, 36)]
    b.add(village.extrude(wheel, (0, yr, z - 0.17), (0, 1, 0), UP, 0.06), M["timber_y"], "root", "hoist")
    b.add(log((0, yr - 0.12, z - 0.17), (0, yr - 0.12, z - drop), 0.022, n=5), M["linen"], "root", "rope")
    if load:
        keys = [(-0.02, 0.05), (0.07, 0.11), (0.13, 0.05), (0.24, 0.16), (0.45, 0.25), (0.66, 0.26), (0.78, 0.17)]  # tied at the neck, sagging
        c = V((0, yr - 0.12, z - drop - 0.4))
        geo = tube([((0, yr - 0.12, z - drop - d), q, q * 0.9) for d, q in keys], sub=1, n=10, ref=X)
        b.add(lumpy(geo, c, 0.1, 2.5, load), M["cloth_sack"], "root", "sack")
    else:
        b.add(box((0, yr - 0.12, z - drop - 0.05), (0.06, 0.1, 0.12)), M["iron"], "root", "iron")


def loft_door(b, M, y, z, w, h):
    """A shut plank door high in a wall at y, its foot at z, in a frame of beams."""
    b.add(box((0, y, z + h / 2), (w, 0.08, h)), M["tarred_planks_x"], "root", "door")
    for zz in (z + 0.3, z + h - 0.3):
        hinge(b, M, (0.05, y - 0.04, zz), w * 0.8)
    for s in (-1, 1):
        b.add(box((s * (w / 2 + 0.07), y, z + h / 2), (0.14, 0.16, h + 0.02)), M["timber_z"], "root", "frame")
    for zz in (z - 0.07, z + h + 0.07):
        b.add(box((0, y - 0.02, zz), (w + 0.36, 0.2, 0.14)), M["timber_x"], "root", "frame")


def tiled(M):
    """M with a roof of red tiles."""
    return {**M, "shingle_x": M["roof_tile"], "shingle_y": M["roof_tile"], "wood_x": M["ridge_tile"], "wood_y": M["ridge_tile"]}


def chimney(b, M, x, y, top, size=0.66, deep=2.6):
    b.add(sides_only(box((x, y, top - deep / 2), (size, size, deep))), M["fieldstone"], "root", "chimney")
    b.add(box((x, y, top + 0.05), (size + 0.18, size + 0.18, 0.12)), M["rock"], "root", "chimney")
    b.add(box((x, y, top + 0.13), (size - 0.22, size - 0.22, 0.06)), M["pane"], "root", "chimney")


# ---------------------------------------------------------------- the Germanic ones


def build_stable_germanic(b, M):
    W, D, h, zp, hw, top = 10.0, 5.0, 2.8, 0.35, 2.3, 2.35
    pitch, e = math.radians(50), W / 2
    T = {"wood_" + a: M["timber_" + a] for a in "xyz"}
    for s in (-1, 1):
        plinth(b, M, (s * (hw + e + 0.1) / 2, 0, (zp - SINK) / 2), (e + 0.1 - hw, D + 0.2, zp + SINK))
    plinth(b, M, (0, D / 2 - 0.1, (zp - SINK) / 2), (2 * hw, 0.4, zp + SINK))
    for a0, a1, z0 in ((-e, -hw, zp), (hw, e, zp), (-hw, hw, top)):
        panel(b, M, "lime", "front", W, D, a0, a1, z0, h)
    for wall, a in (("back", e), ("left", D / 2), ("right", D / 2)):
        panel(b, M, "lime", wall, W, D, -a, a, zp, h)
    corner_posts(b, M, W, D, zp, h)
    win = (1.4, 2.15)
    frame_wall(b, M, "front", W, D, zp, h, [(-e, -3.75, "\\"), (-3.75, -hw, "wx")], 1.5, win, span=(-e, -hw))
    frame_wall(b, M, "front", W, D, zp, h, [(hw, 3.75, "wx"), (3.75, e, "/")], 1.5, win, span=(hw, e))
    timber(b, M, "front", W, D, (-hw, h - 0.1), (hw, h - 0.1), 0.2, 0.055)
    frame_wall(b, M, "back", W, D, zp, h, [(-e, -3.4, "\\"), (-3.4, -1.2, ""), (-1.2, 0, "w"), (0, 1.2, ""), (1.2, 3.4, ""), (3.4, e, "/")], 1.5, win)
    for wall in ("left", "right"):
        frame_wall(b, M, wall, W, D, zp, h, [(-2.5, -1.25, "\\"), (-1.25, 0, ""), (0, 1.25, ""), (1.25, 2.5, "/")], 1.5, win)
        gable(b, M, wall, W, D, h, pitch)
    # The bay: heavy posts, a lintel with two braces, the stalls behind.
    for s in (-1, 1):
        b.add(box((s * hw, -D / 2 + 0.06, (top - SINK) / 2), (0.24, 0.28, top + SINK)), M["timber_z"], "root", "post")
        b.add(slab((s * (hw - 0.4), -D / 2 + 0.02, top - 0.32), V((s, 0, 1)) * 0.36, (0, 0.06, 0), V((-s, 0, 1)) * 0.05), M["timber_z"], "root", "brace")
    b.add(box((0, -D / 2 + 0.05, top + 0.1), (2 * hw + 0.5, 0.3, 0.24)), M["timber_x"], "root", "lintel")
    stalls(b, M, T, hw - 0.1, -D / 2 + 0.05, D / 2 - 1.2, top, 31)
    length = W + 0.9
    gable_roof(b, tiled(M), length, D / 2, h, pitch, "shingle", 0.5, 0.45, heads=False)
    end_boards(b, M["timber_y"], length, h + D / 2 * math.tan(pitch), pitch, (D / 2 + 0.45) / math.cos(pitch), 0.14, -0.14)
    rail(b, T)


def brick_foot(b, M, W, D, z, dw):
    """A brick wall's foot round W x D, z high, a tiled ledge on it, a gap dw wide in the front's middle."""
    t = 0.12  # how far it stands out of the wall over it
    w, d = W / 2 + t, D / 2 + t
    for p0, p1 in (((-w, -d), (-dw / 2, -d)), ((dw / 2, -d), (w, -d)), ((w, -d), (w, d)), ((w, d), (-w, d)), ((-w, d), (-w, -d)),
                   ((-dw / 2, -d), (-dw / 2, -d + 0.4)), ((dw / 2, -d + 0.4), (dw / 2, -d))):
        order_church.wall(b, M, p0, p1, -SINK, z)
        a, c = V((*p0, 0)), V((*p1, 0))
        n = (c - a).cross(UP).normalized()
        if (c - a).length > 0.5:
            quad(b, [a + UP * z, c + UP * z, c - n * t + UP * (z + 0.1), a - n * t + UP * (z + 0.1)], M["glazed"], n + UP, "cap")


def build_barn_germanic(b, M):
    W, D, h, zf, dw, dh = 10.2, 7.2, 3.7, 1.0, 3.2, 3.05
    pitch, e = math.radians(54), W / 2
    brick_foot(b, M, W, D, zf, dw + 0.3)
    for a0, a1, z0 in ((-e, -dw / 2, zf), (dw / 2, e, zf), (-dw / 2, dw / 2, dh)):
        panel(b, M, "lime", "front", W, D, a0, a1, z0, h)
    for wall, a in (("back", e), ("left", D / 2), ("right", D / 2)):
        panel(b, M, "lime", wall, W, D, -a, a, zf, h)
    corner_posts(b, M, W, D, zf, h)
    p = dw / 2 + 0.12
    frame_wall(b, M, "front", W, D, zf, h, [(-e, -3.95, "\\"), (-3.95, -2.8, "x"), (-2.8, -p, "")], 2.35, None, span=(-e, -p))
    frame_wall(b, M, "front", W, D, zf, h, [(p, 2.8, ""), (2.8, 3.95, "x"), (3.95, e, "/")], 2.35, None, span=(p, e))
    frame_wall(b, M, "back", W, D, zf, h, [(-e, -3.4, "\\"), (-3.4, -1.7, ""), (-1.7, 0, "x"), (0, 1.7, "x"), (1.7, 3.4, ""), (3.4, e, "/")], 2.35, None)
    for wall in ("left", "right"):
        frame_wall(b, M, wall, W, D, zf, h, [(-3.6, -1.8, "\\"), (-1.8, 0, "x"), (0, 1.8, "x"), (1.8, 3.6, "/")], 2.35, None)
        gable(b, M, wall, W, D, h, pitch, 0.4)
    # The double door: planks, a board along each edge, a long hinge at the top and the bottom.
    y = -D / 2
    for s in (-1, 1):
        c = s * dw / 4
        b.add(box((c, y - 0.02, dh / 2), (dw / 2 - 0.03, 0.08, dh)), M["tarred_planks_x"], "root", "door")
        for z in (0.45, dh - 0.45):
            hinge(b, M, (c + s * 0.06, y - 0.06, z), dw / 2 - 0.25)
        ang = math.atan2(dh - 1.2, dw / 2 - 0.3)
        raised(b, (c, y - 0.06, dh / 2), V((math.cos(ang) * s, 0, math.sin(ang))) * ((dh - 1.2) / math.sin(ang) / 2),
               V((-math.sin(ang) * s, 0, math.cos(ang))) * 0.07, (0, -0.035, 0), M["timber_x"], "timber")
        b.add(box((s * 0.12, y - 0.09, 1.25), (0.05, 0.06, 0.24)), M["iron"], "root", "iron")
        b.add(box((s * p, y - 0.02, (h - 0.2 - SINK) / 2), (0.26, 0.3, h - 0.2 + SINK)), M["timber_z"], "root", "post")
    b.add(box((0, y - 0.04, dh + 0.13), (dw + 0.7, 0.34, 0.26)), M["timber_x"], "root", "lintel")
    timber(b, M, "front", W, D, (-p, h - 0.1), (p, h - 0.1), 0.2, 0.055)
    length = W + 0.9
    RM = tiled(M)
    gable_roof(b, RM, length, D / 2, h, pitch, "shingle", 0.5, 0.45, heads=False)
    end_boards(b, M["timber_y"], length, h + D / 2 * math.tan(pitch), pitch, (D / 2 + 0.45) / math.cos(pitch), 0.14, -0.14)
    # The dormer over the door: the hay hatch, the Order's shield in its gable.
    w, dd, dp = 2.5, 1.75, math.radians(50)
    z_r = cross_gable(b, M, RM, 0, y - 0.05, w, h, dd, h, y, pitch, dp, M["lime"])
    for s in (-1, 1):
        raised(b, (s * (w / 2 - 0.09), y - 0.05, h + dd / 2), (0.09, 0, 0), (0, 0, dd / 2), (0, -0.05, 0), M["timber_z"], "timber")
        barge(b, M["timber_z"], s, y - 0.38, z_r, dp, (w / 2 + 0.18) / math.cos(dp), 0.12, -0.1)
    raised(b, (0, y - 0.05, h + dd), (w / 2 - 0.05, 0, 0), (0, 0, 0.08), (0, -0.05, 0), M["timber_x"], "timber")
    loft_door(b, M, y - 0.06, h + 0.38, 1.05, 1.15)
    order_castle.shield(b, {"moulded": M["glazed"], "plaster": M["white"], "mark": M["black"]}, (0, y - 0.05, h + dd + 0.12), 0.72)


def build_storehouse_germanic(b, M):
    W, D, zn, zp = 5.2, 3.9, 3.5, 0.3
    pitch, hw, y0, y1 = math.radians(52), W / 2, -D / 2, D / 2
    plinth(b, M, (0, 0, (zp - SINK) / 2), (W + 0.2, D + 0.2, zp + SINK))
    for p0, p1 in (((-hw, y0), (hw, y0)), ((hw, y0), (hw, y1)), ((hw, y1), (-hw, y1)), ((-hw, y1), (-hw, y0))):
        order_church.wall(b, M, p0, p1, zp, zn)
    t = 0.4
    order_church.saddle_roof(b, M, y0 + t, y1 - t, hw, zn, pitch)
    top = order_church.stepped_gable(b, M, y0, -1, hw, zn, pitch, 3, niches=False, thick=t)
    order_church.stepped_gable(b, M, y1, 1, hw, zn, pitch, 3, niches=False, thick=t)
    order_church.band(b, M, -hw, hw, y0, y1, zn - 0.32, zn - 0.14, "glazed", 0.05)
    w = hw / 3.5
    for y, along in ((y0, (1, 0, 0)), (y1, (-1, 0, 0))):  # whitewashed blind niches in the steps
        for k in (0, 1):
            for s in (-1, 1):
                x, foot = s * (hw - (k + 0.5) * w), zn + 0.2
                height = min((k + 1) * w, hw) * math.tan(pitch) + 0.45 - 0.55
                order_church.niche(b, M, (x, y, foot), along, w * 0.52, height, w * 0.42)
    # The door under its arch, the loft door and the hoist over it, the barred windows.
    dw, dh, o = 1.25, 2.15, V((0, y0, zp))
    pts = arch(dw, dh, 0.62)
    polygon(b, M["tarred_planks_x"], [o + V((u, -0.02, v)) for u, v in pts], (0, -1, 0), "door")
    b.add(ring_frame(pts, arch(dw, dh, 0.62, 0.16), o + V((0, -0.06, 0)), X, UP, 0.12), M["glazed"], "root", "frame")
    for z in (0.45, 1.35):
        hinge(b, M, o + V((0, -0.02, z)), 1.1)
    b.add(box(o + V((-0.42, -0.06, 0.95)), (0.05, 0.08, 0.18)), M["iron"], "root", "iron")
    b.add(box((0, y0 - 0.4, (0.16 - SINK) / 2), (1.7, 0.6, 0.16 + SINK)), M["fieldstone"], "root", "step")
    loft_door(b, M, y0 - 0.02, zn + 0.35, 0.95, 1.4)
    hoist(b, M, y0, min(top - 0.75, zn + 2.65), 0.95, 1.0)
    for wall, a, z in (("front", -1.75, 1.35), ("front", 1.75, 1.35), ("left", 0.0, 1.6), ("right", 0.0, 1.6), ("back", 0.0, 1.6)):
        barred(b, M, wall, W, D, a, z)


def barred(b, M, wall, W, D, a, z, w=0.5, h=0.7):
    """A small window in a brick wall: dark behind iron bars, a pale stone surround."""
    along, out, _ = wall_axes(wall)
    c = wall_point(wall, W, D, a, 0.015, z + h / 2)
    b.add(slab(c, along * (w / 2), out * 0.01, UP * (h / 2)), M["pane"], "root", "pane")
    b.add(rect_frame(w, h, 0.12, c + out * 0.02, along, UP, 0.08), M["white"], "root", "frame")
    for k in (-1, 0, 1):
        raised(b, c + along * (k * w / 4) + out * 0.01, UP * (h / 2), along * 0.02, out * 0.03, M["iron"], "bar")


def build_timber_frame_cottage(b, M):
    v0 = len(b.verts)
    W, D, zp, h = 7.6, 5.6, 0.3, 2.75
    pitch, e = math.radians(51), W / 2
    plinth(b, M, (0, 0, (zp - SINK) / 2), (W + 0.22, D + 0.22, zp + SINK))
    b.add(sides_only(box((0, 0, (zp + h) / 2), (W, D, h - zp))), M["lime"], "root", "wall")
    corner_posts(b, M, W, D, zp, h)
    low = (1.25, 2.15)
    frame_wall(b, M, "front", W, D, zp, h, [(-e, -2.85, "\\"), (-2.85, -1.6, "wx"), (-1.6, -0.62, ""), (-0.62, 0.62, "door"), (0.62, 1.6, ""),
                                            (1.6, 2.85, "wx"), (2.85, e, "/")], 1.45, low)
    frame_wall(b, M, "back", W, D, zp, h, [(-e, -2.4, "\\"), (-2.4, -1.1, "w"), (-1.1, 1.1, ""), (1.1, 2.4, "w"), (2.4, e, "/")], 1.45, low)
    for wall in ("left", "right"):
        frame_wall(b, M, wall, W, D, zp, h, [(-2.8, -1.7, "\\"), (-1.7, -0.6, ""), (-0.6, 0.6, "wx"), (0.6, 1.7, ""), (1.7, 2.8, "/")], 1.45, low)
        gable(b, M, wall, W, D, h, pitch)
    house_door(b, M, W, D, zp)
    # Green shutters open beside the front windows.
    for x in (-2.225, 2.225):
        for s in (-1, 1):
            b.add(box((x + s * 0.88, -D / 2 - 0.095, (low[0] + low[1]) / 2), (0.42, 0.04, 0.92)), M["paint_green"], "root", "shutter")
            for z in (low[0] + 0.12, low[1] - 0.12):
                raised(b, (x + s * 0.88, -D / 2 - 0.115, z), (0.19, 0, 0), (0, 0, 0.035), (0, -0.02, 0), M["timber_x"], "bar")
    length = W + 0.8
    RM = tiled(M)
    gable_roof(b, RM, length, D / 2, h, pitch, "shingle", 0.45, 0.45, heads=False)
    end_boards(b, M["timber_y"], length, h + D / 2 * math.tan(pitch), pitch, (D / 2 + 0.45) / math.cos(pitch), 0.14, -0.14)
    # The dormer over the door.
    y, w, z, dd, dp = -D / 2 + 0.55, 1.7, h + 0.62, 0.95, math.radians(48)
    z_r = cross_gable(b, M, RM, 0, y, w, z, dd, h, -D / 2, pitch, dp, M["lime"], over=0.22)
    for s in (-1, 1):
        raised(b, (s * (w / 2 - 0.08), y, z + dd / 2), (0.08, 0, 0), (0, 0, dd / 2), (0, -0.05, 0), M["timber_z"], "timber")
        barge(b, M["timber_z"], s, y - 0.25, z_r, dp, (w / 2 + 0.18) / math.cos(dp), 0.12, -0.08)
    raised(b, (0, y, z + dd), (w / 2 - 0.05, 0, 0), (0, 0, 0.07), (0, -0.05, 0), M["timber_x"], "timber")
    c = V((0, y, z + 0.56))
    b.add(slab(c, (0.52, 0, 0), (0, 0.012, 0), (0, 0, 0.34)), M["pane"], "root", "pane")
    village.casement(b, M, c, X, V((0, -1, 0)), 0.52, 0.34)
    raised(b, (0, y, z + 0.14), (0.68, 0, 0), (0, 0, 0.07), (0, -0.08, 0), M["timber_x"], "timber")
    chimney(b, M, -2.1, 0.35, h + D / 2 * math.tan(pitch) + 0.7)
    moved(b, v0, (0, -1.0, 0))


def build_merchant_house(b, M):
    W, D, zp, jetty = 5.6, 7.6, 0.35, 0.3
    z1, z2, z3 = 3.05, 5.35, 7.45  # the upper floors, the eaves
    pitch, e = math.radians(58), W / 2
    plinth(b, M, (0, 0, (zp - SINK) / 2), (W + 0.24, D + 0.24, zp + SINK))
    y0, y1 = -D / 2, D / 2
    for p0, p1 in (((-e, y0), (e, y0)), ((e, y0), (e, y1)), ((e, y1), (-e, y1)), ((-e, y1), (-e, y0))):
        order_church.wall(b, M, p0, p1, zp, z1)
    # The door under a brick arch, a shop window each side: its shutter let down as a counter, wares' dark behind it.
    dw, dh, o = 1.2, 2.3, V((0, y0, zp - 0.02))
    pts = arch(dw, dh, 0.6)
    polygon(b, M["tarred_planks_x"], [o + V((u, -0.02, v)) for u, v in pts], (0, -1, 0), "door")
    b.add(ring_frame(pts, arch(dw, dh, 0.6, 0.18), o + V((0, -0.07, 0)), X, UP, 0.14), M["glazed"], "root", "frame")
    for z in (0.45, 1.45):
        hinge(b, M, o + V((0, -0.02, z)), 1.05)
    b.add(box(o + V((-0.4, -0.06, 1.0)), (0.05, 0.08, 0.2)), M["iron"], "root", "iron")
    b.add(box((0, y0 - 0.4, (0.18 - SINK) / 2), (1.6, 0.6, 0.18 + SINK)), M["fieldstone"], "root", "step")
    for x in (-1.8, 1.8):
        c = V((x, y0 - 0.015, 1.75))
        b.add(slab(c, (0.62, 0, 0), (0, 0.01, 0), (0, 0, 0.5)), M["pane"], "root", "pane")
        b.add(rect_frame(1.24, 1.0, 0.13, c + V((0, -0.03, 0)), X, UP, 0.14), M["timber_x"], "root", "frame")
        raised(b, c + V((0, -0.01, 0)), (0, 0, 0.5), (0.04, 0, 0), (0, -0.05, 0), M["timber_z"], "bar")
        b.add(box((x, y0 - 0.32, 1.2), (1.3, 0.56, 0.06)), M["planks_x"], "root", "counter")
        for s in (-1, 1):
            b.add(slab((x + s * 0.5, y0 - 0.24, 0.98), (0.03, 0, 0), V((0, -1, 0.9)) * 0.2, V((0, 0.9, 1)) * 0.03), M["timber_z"], "root", "bracket")
        b.add(slab((x, y0 - 0.33, 2.42), (0.65, 0, 0), V((0, -0.3, 0.1)), V((0, 0.1, 0.3)) * 0.08), M["planks_x"], "root", "counter")
    for wall, a in (("left", -1.7), ("left", 1.7), ("right", -1.7), ("right", 1.7), ("back", 0.0)):
        barred(b, M, wall, W, D, a, 1.4)
    # The timber storeys, each further out over the street.
    for k, (lo, hi) in enumerate(((z1, z2), (z2, z3)), 1):
        v0, U = len(b.verts), D + jetty * k
        for wall, a in (("front", e), ("back", e), ("left", U / 2), ("right", U / 2)):
            panel(b, M, "lime", wall, W, U, -a, a, lo, hi)
        corner_posts(b, M, W, U, lo, hi)
        b.add(box((0, -U / 2 + 0.2, lo + 0.02), (W, 0.4, 0.04)), M["timber_x"], "root", "floor")
        for j in range(8):
            b.add(box(((e - 0.08) * (j - 3.5) / 3.5, -U / 2 + 0.3, lo - 0.08), (0.14, 0.62, 0.16)), M["timber_y"], "root", "joist")
        win = (lo + 0.85, lo + 1.7)
        mid = lo + 1.0
        cells = [(-e, -1.9, "\\"), (-1.9, -0.95, "wx"), (-0.95, 0, "wx"), (0, 0.95, "wx"), (0.95, 1.9, "wx"), (1.9, e, "/")] if k == 1 else \
            [(-e, -1.9, "x"), (-1.9, -0.95, "w"), (-0.95, 0.95, "x"), (0.95, 1.9, "w"), (1.9, e, "x")]
        frame_wall(b, M, "front", W, U, lo, hi, cells, mid, win)
        frame_wall(b, M, "back", W, U, lo, hi, [(-e, -1.6, "\\"), (-1.6, -0.5, ""), (-0.5, 0.5, "w"), (0.5, 1.6, ""), (1.6, e, "/")], mid, win)
        h = U / 2
        for wall in ("left", "right"):
            frame_wall(b, M, wall, W, U, lo, hi, [(-h, -2.4, "\\"), (-2.4, -1.2, ""), (-1.2, -0.1, "w"), (-0.1, 1.2, ""), (1.2, 2.4, ""), (2.4, h, "/")],
                       mid, win)
        moved(b, v0, (0, -jetty * k / 2, 0))
    # The gables, a loft door and the hoist in the front one, a sack on its way up.
    v0, U = len(b.verts), D + 2 * jetty
    rise = gable(b, M, "front", W, U, z3, pitch, 0.52, middle=False)
    gable(b, M, "back", W, U, z3, pitch, 0.52)
    loft_door(b, M, -U / 2 - 0.02, z3 + 0.3, 1.0, 1.55)
    hoist(b, M, -U / 2, z3 + rise * 0.52 + 0.55, 1.15, 1.75, load=41)
    length = U + 0.8
    gable_roof(b, tiled(M), length, e, z3, pitch, "shingle", 0.4, 0.4, heads=False, mat_axis="y", place=lambda g: turn_z(g, 90))
    for y in (-1, 1):
        for s in (-1, 1):
            barge(b, M["timber_z"], s, y * (length / 2 + 0.03), z3 + rise, pitch, (e + 0.4) / math.cos(pitch), 0.14, -0.14)
    chimney(b, M, 0.95, 1.8, z3 + rise + 0.55)
    moved(b, v0, (0, -jetty, 0))


# ---------------------------------------------------------------- the Slavic ones


def boarded(M):
    """M in the izba's honey-coloured wood under a roof of boards."""
    H = {**M, **{"wood_" + a: M["honey_" + a] for a in "xyz"}}
    return H, {**H, "shingle_x": M["roof_board"], "shingle_y": M["roof_board"]}


def painted_sun(b, M, c, r, mat="carved"):
    carved(b, [(u * r, v * r) for u, v in SUN], c, X, UP, 0.05, M[mat])


def build_stable_slavic(b, M):
    H, RM = boarded(M)
    W, D, h, hw, top = 10.0, 4.5, 2.95, 2.3, 2.25
    pitch, r = math.radians(40), village.LOG_R
    ww, wh = 0.55, 0.55
    wins = [("front", -3.7, 1.35), ("front", 3.7, 1.35), ("back", 0.0, 1.35)]
    holes = {"front": [(-hw, hw, -1.0, top)]}
    for wall, a, z in wins:
        holes.setdefault(wall, []).append((a - ww / 2 - 0.06, a + ww / 2 + 0.06, z, z + wh))
    lt = log_walls(b, H, W, D, h, z0=0.1, holes=holes, gable=(pitch, h), seed=61)
    for wall, a, z in wins:
        carved_window(b, M, wall, W, D, a, z, ww, wh, shutters=wall == "front")
    for k, (x, y) in enumerate(((-W / 2, -D / 2), (W / 2, -D / 2), (-W / 2, D / 2), (W / 2, D / 2), (0, D / 2), (-hw - 0.15, -D / 2), (hw + 0.15, -D / 2))):
        stone(b, M, (x, y, 0.03), (0.3, 0.27, 0.2), 620 + k)
    frame(b, H, "front", W, D, -hw + 0.1, hw - 0.1, 0.0, top - 0.12, r, H["wood_z"], sill=False, trim=M["carved"])
    stalls(b, M, H, hw - 0.1, -D / 2 + 0.05, D / 2 - 0.95, top - 0.05, 62)
    half, length = D / 2 + r, W + 1.6
    z_r = lt + half * math.tan(pitch)
    gable_roof(b, RM, length, half, lt, pitch, "shingle", 0.6, 0.6, heads=False)
    end_boards(b, M["carved"], length, z_r, pitch, (half + 0.6) / math.cos(pitch), 0.15, -0.12, tooth=0.13, step=0.3)
    zl = z_r + 0.2
    b.add(log((-length / 2 - 0.2, 0, zl), (length / 2 + 0.2, 0, zl), 0.16, n=10), H["wood_x"], "root", "ridge")
    for s in (-1, 1):
        carved(b, village.RIDGE_HORSE, (s * (length / 2 + 0.2), 0, zl), (s, 0, 0), UP, 0.15, H["wood_z"], "horse")
    # A cross gable over the bay: blue boards, a white sun, carved white edges.
    y, w, cp = -half - 0.42, 2 * hw + 0.5, math.radians(36)
    ze = lt - 0.42 * math.tan(pitch) + 0.05
    zt = cross_gable(b, M, RM, 0, y, w, ze, 0.0, lt, -half, pitch, cp, M["paint_blue"], over=0.35, side=0.3)
    raised(b, (0, y, ze + 0.03), (w / 2, 0, 0), (0, 0, 0.09), (0, -0.05, 0), M["carved"], "timber")
    painted_sun(b, M, (0, y - 0.03, ze + 0.72), 0.42)
    painted_sun(b, M, (0, y - 0.07, ze + 0.72), 0.18, "paint_red")
    for s in (-1, 1):
        barge(b, M["carved"], s, y - 0.38, zt, cp, (w / 2 + 0.3) / math.cos(cp), 0.14, -0.1, tooth=0.1, step=0.25)
    rail(b, H)


def build_ambar(b, M):
    H, RM = boarded(M)
    v0, f0 = len(b.verts), len(b.faces)
    L, F, z0, h = 3.6, 5.0, 0.85, 3.0  # its depth, its front, the floor, the walls' top; the door in the left wall, turned to the front
    pitch, r = math.radians(40), village.LOG_R
    lt = log_walls(b, H, L, F, h, z0=z0, holes={"left": [(-0.56, 0.56, z0 - 0.1, z0 + 1.7)]}, gable=(pitch, h), seed=71)
    door(b, {**H, "planks_y": M["tarred_planks_y"]}, "left", L, F, -0.5, 0.5, z0, z0 + 1.7)
    b.add(rect_frame(0.97, 1.66, 0.15, wall_point("left", L, F, 0, 0, z0 + 0.85), wall_axes("left")[0], UP, 0.4), M["carved"], "root", "frame")
    turn_part(b, H, v0, f0, 90)
    wall = -L / 2 - r
    gd = 1.15
    y1 = wall - gd
    # The floor and the gallery on posts, each under a flat cap that keeps the mice out.
    b.add(box((0, 0, z0 - 0.02), (F + 0.3, L + 0.3, 0.12)), M["planks_x"], "root", "deck")
    b.add(box((0, (wall + y1) / 2, z0 - 0.02), (F + 0.3, gd, 0.12)), M["planks_x"], "root", "deck")
    for x in (-F / 2 + 0.05, 0.0, F / 2 - 0.05):
        for y in (y1 + 0.2, -L / 2 + 0.1, L / 2 - 0.1):
            if x == 0.0 and y == y1 + 0.2:
                continue  # the steps
            b.add(log((x, y, -SINK), (x, y, z0 - 0.15), 0.15), H["wood_z"], "root", "foot")
            b.add(box((x, y, z0 - 0.13), (0.48, 0.48, 0.09)), M["wood_x"], "root", "foot")
    for k, z in enumerate((0.28, 0.56)):
        b.add(box((0, y1 - 0.2 + 0.24 * k, z / 2 - 0.05), (1.2, 0.26, z + 0.1)), M["planks_x"], "root", "step")
    zb = lt - 0.1
    for x in (-F / 2, -0.8, 0.8, F / 2):
        keys = [(z0, 0.09), (z0 + 0.7, 0.09), (z0 + 0.8, 0.06), (z0 + 0.95, 0.12), (z0 + 1.15, 0.125), (z0 + 1.3, 0.065), (zb, 0.09)]
        b.add(tube([((x, y1 + 0.14, z), q, q) for z, q in keys], sub=1, n=8, ref=X), H["wood_z"], "root", "post")
    b.add(log((-F / 2 - 0.35, y1 + 0.14, zb), (F / 2 + 0.35, y1 + 0.14, zb), 0.1), H["wood_x"], "root", "beam")
    for s in (-1, 1):
        b.add(log((s * F / 2, wall + 0.1, zb), (s * F / 2, y1, zb), 0.1), H["wood_y"], "root", "beam")
        x0, x1 = 0.8, F / 2
        b.add(box((s * (x0 + x1) / 2, y1 + 0.14, z0 + 0.72), (x1 - x0, 0.1, 0.08)), H["wood_x"], "root", "rail")
        for k in range(6):
            b.add(box((s * (x0 + (x1 - x0) * (k + 0.5) / 6), y1 + 0.14, z0 + 0.36), (0.13, 0.04, 0.66)), M["carved"], "root", "rail")
        b.add(box((s * F / 2, (wall + y1 + 0.14) / 2, z0 + 0.72), (0.08, gd - 0.2, 0.08)), H["wood_y"], "root", "rail")
        for k in range(3):
            b.add(box((s * F / 2, wall - 0.2 - 0.3 * k, z0 + 0.36), (0.04, 0.13, 0.66)), M["carved"], "root", "rail")
    # The board roof, out over the gallery; white carved boards, a towel, a sun, a small horse on the ridge.
    half = F / 2 + r
    yf, yb = y1 - 0.3, L / 2 + 0.7
    ym, length = (yf + yb) / 2, yb - yf
    gable_roof(b, RM, length, half, lt, pitch, "shingle", 0.5, 0.5, heads=False, mat_axis="y", place=lambda g: turn_z(g, 90, (0, ym, 0)))
    z_r = lt + half * math.tan(pitch)
    for y in (yf - 0.03, yb + 0.03):
        for s in (-1, 1):
            barge(b, M["carved"], s, y, z_r, pitch, (half + 0.5) / math.cos(pitch), 0.15, -0.11, tooth=0.12, step=0.28)
    towel = [(-0.14, 0.1), (0.14, 0.1), (0.14, -0.4), (0.2, -0.5), (0.0, -0.8), (-0.2, -0.5), (-0.14, -0.4)]
    carved(b, towel, (0, yf - 0.08, z_r - 0.04), X, UP, 0.05, M["carved"])
    painted_sun(b, M, (0, yf - 0.12, z_r - 0.24), 0.12, "paint_red")
    zl = z_r + 0.19
    b.add(log((0, yf - 0.2, zl), (0, yb + 0.12, zl), 0.14, n=10), H["wood_y"], "root", "ridge")
    carved(b, [(u * 0.72, v * 0.72) for u, v in village.RIDGE_HORSE], (0, yf - 0.2, zl), (0, -1, 0), UP, 0.13, H["wood_z"], "horse")


def build_izba_long(b, M):
    H, RM = boarded(M)
    L = 9.4
    v0 = len(b.verts)
    village.build_izba(b, M, L, [("left", -2.05, 1.55), ("left", 2.05, 1.55), ("front", -2.9, 1.55), ("front", 0.0, 1.55), ("back", 0.0, 1.55),
                                 ("back", 2.9, 1.55)], shutters=("left",))
    moved(b, v0, (0, (L - 7.4) / 2, 0))
    # The yard gate beside its front: three posts' width of planks under a small roof of its own, shut.
    x0, x1, y, zt = 3.62, 6.7, -3.2, 2.35
    for x in (x0, x1):
        b.add(log((x, y, -SINK), (x, y, zt + 0.1), 0.15), H["wood_z"], "root", "post")
    b.add(log((x0 - 0.3, y, zt + 0.12), (x1 + 0.3, y, zt + 0.12), 0.13), H["wood_x"], "root", "beam")
    xm, w = (x0 + x1) / 2, (x1 - x0 - 0.3) / 2
    for s in (-1, 1):
        c = xm + s * (w / 2 + 0.005)
        b.add(box((c, y, 1.12), (w - 0.02, 0.07, 2.1)), M["honey_planks_x"], "root", "gate")
        for z in (0.4, 1.85):
            raised(b, (c, y - 0.035, z), (w / 2 - 0.05, 0, 0), (0, 0, 0.07), (0, -0.035, 0), M["carved"], "timber")
        ring = [(0.3 * math.cos(math.radians(t)), 0.42 * math.sin(math.radians(t))) for t in range(0, 360, 90)]
        carved(b, ring, (c, y - 0.05, 1.12), X, UP, 0.04, M["paint_blue"])
    gp, gl = math.radians(38), x1 - x0 + 0.9
    place = lambda g: transform(g, lambda p: p + V((xm, y, 0)))  # noqa: E731
    gable_roof(b, RM, gl, 0.22, zt + 0.3, gp, "shingle", 0.4, 0.4, heads=False, place=place)
    first = len(b.verts)
    end_boards(b, M["carved"], gl, zt + 0.3 + 0.22 * math.tan(gp), gp, 0.62 / math.cos(gp), 0.13, -0.09)
    moved(b, first, (xm, y, 0))


# ---------------------------------------------------------------- build and export

BUILDERS = {"stable_germanic": build_stable_germanic, "barn_germanic": build_barn_germanic, "storehouse_germanic": build_storehouse_germanic,
            "timber_frame_cottage": build_timber_frame_cottage, "merchant_house": build_merchant_house, "stable_slavic": build_stable_slavic,
            "ambar": build_ambar, "izba_long": build_izba_long}
# village.py's build, bake, export and review, on this script's models.
village.COLL = "outbuildings_new"
village.BUILDERS, village.MODELS = BUILDERS, list(BUILDERS)
village.materials = materials
village.TEX_SIZE = {}
village.BOOST = {name: {"bar": 1.6, "iron": 1.6, "mark": 1.8, "rope": 2.5} for name in BUILDERS}
village.SHARP = {name: 40 for name in ("stable_germanic", "barn_germanic", "storehouse_germanic", "timber_frame_cottage", "merchant_house")}
build, export, review = village.build, village.export, village.review


if __name__ == "__main__" and "--" in sys.argv:
    args = sys.argv[sys.argv.index("--") + 1 :]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    only = args[args.index("--only") + 1].split(",") if "--only" in args else None
    exporting = "--export" in args
    tex_dir = os.path.join(REPO, "media", "textures", "decor", "buildings")
    objs = build(bake=exporting or "--bake" in args, tex_dir=tex_dir if exporting else None, only=only)
    if "--review" in args:
        review(args[args.index("--review") + 1], objs)
    if exporting:
        export(objs, os.path.join(REPO, "media", "models", "decor", "buildings"))
