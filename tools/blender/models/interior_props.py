"""Rooms and furniture of the buildings' insides (plan building-pictures): the shells of the three peoples, stoves,
forges, shelves and wares, arms, church things, rune stones; built of interior_parts.py, used by the scenes
(interiors.py, interior_trades.py, interior_halls.py). In metres: x to the right, y into the room, z up."""

import contextlib
import math
import os
import random
import sys

import bpy
from mathutils import Matrix, noise
from mathutils import Vector as V

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, ".."))
import md3_import  # noqa: E402
from interior_parts import (MATERIALS, UP, Materials, Nodes, barrel, beam, bowl, cloth, draped, flame, glow, jug, lathe, light, log, log_wall, mesh, metal,  # noqa: E402
                            pot, rope, rough_stuff, stone, straw_on, strands, window, wood)

BACK = V((0, 1, 0))
WARM = (1.0, 0.50, 0.19)  # a candle's light
FIRE = (1.0, 0.42, 0.13)


# ---------------------------------------------------------------- materials


def bricks(name, a, b, mortar, length=0.27, height=0.085, gap=0.011, bump=0.008, flat=False, rough=0.88):
    """Bricks or tiles in the room's own space: rows up a wall, or on the floor (`flat`)."""
    n = Nodes(name)
    pos = n.add("NewGeometry").outputs["Position"]
    xyz = n.add("SeparateXYZ", {0: pos}).outputs
    along = xyz[0] if flat else n.add("Math", {0: xyz[0], 1: xyz[1]}, operation="ADD").outputs[0]
    at = n.add("CombineXYZ", {0: along, 1: xyz[1] if flat else xyz[2]}).outputs[0]
    wob = n.add("VectorMath", {0: at, 1: n.add("VectorMath", {0: n.add("TexNoise", {"Vector": pos, "Scale": 5.0}).outputs[1], 1: (0.012,) * 3}, operation="MULTIPLY").outputs[0]}).outputs[0]
    t = n.add("TexBrick", {"Vector": wob, "Color1": (*a, 1), "Color2": (*b, 1), "Mortar": (*mortar, 1), "Scale": 1.0, "Mortar Size": gap, "Mortar Smooth": 0.3,
                           "Brick Width": length, "Row Height": height}, offset=0.0 if flat else 0.5)
    grain = n.noise(pos, 24, 6, 0.7)
    col = n.mix(1.0, t.outputs[0], n.grey(n.noise(pos, 2.2, 5), (0.3, 0.62), (0.7, 1.15)), "MULTIPLY")
    col = n.mix(1.0, col, n.grey(grain, (0.3, 0.75), (0.7, 1.12)), "MULTIPLY")
    joint = n.grey(t.outputs[1], (0.0, 1.0), (1.0, 0.0))
    return n.finish(col, rough, (joint, bump), (grain, 0.004))


def shiny(name, a, b, rough=0.18, scale=5.0):
    """Glazed or wet: two colours in blotches."""
    n = Nodes(name)
    blotch = n.noise(n.coord(), scale, 5, 0.6)
    col = n.mix(1.0, n.ramp(blotch, (0.32, a), (0.68, b)), n.grey(n.add("ObjectInfo").outputs["Random"], (0.0, 0.75), (1.0, 1.15)), "MULTIPLY")
    return n.finish(col, rough, (blotch, 0.002))


def water():
    n = Nodes("water")
    at = n.coord(jitter=False)
    mat = n.finish((0.010, 0.030, 0.040), 0.04, (n.noise(at, 5.0, 3, 0.5, 0.6), 0.02))
    n.bsdf.inputs["Specular IOR Level"].default_value = 1.0
    return mat


def planks(name, dark, mid, pale):
    return wood(name, dark, mid, pale)


def image_material(name, path, rough=0.85):
    """A model's own texture, cut out by its alpha."""
    n = Nodes(name)
    t = n.add("TexImage")
    t.image = bpy.data.images.load(path, check_existing=True)
    n.nt.links.new(t.outputs[0], n.bsdf.inputs["Base Color"])
    n.nt.links.new(t.outputs[1], n.bsdf.inputs["Alpha"])
    n.bsdf.inputs["Roughness"].default_value = rough
    return n.mat


def paint(name, col, rough=0.75):
    return rough_stuff(name, tuple(c * 0.72 for c in col), tuple(min(1.0, c * 1.15) for c in col), 7, 0.002, rough)


MATERIALS.update({
    # wood
    "log_gold": lambda: wood("log_gold", (0.21, 0.115, 0.038), (0.44, 0.27, 0.108), (0.61, 0.42, 0.195), soot=0.5),
    "log_honey": lambda: wood("log_honey", (0.27, 0.14, 0.042), (0.52, 0.31, 0.115), (0.70, 0.47, 0.21)),  # the prince's and the church's
    "board_honey": lambda: wood("board_honey", (0.25, 0.13, 0.042), (0.47, 0.28, 0.11), (0.66, 0.45, 0.21)),
    "board_gold": lambda: wood("board_gold", (0.19, 0.105, 0.037), (0.39, 0.24, 0.10), (0.57, 0.39, 0.19), soot=0.4),
    "log_black": lambda: wood("log_black", (0.030, 0.017, 0.010), (0.095, 0.052, 0.026), (0.17, 0.10, 0.052), soot=0.6),
    "tarred": lambda: wood("tarred", (0.030, 0.018, 0.012), (0.085, 0.048, 0.027), (0.155, 0.092, 0.052)),
    "frame": lambda: wood("frame", (0.032, 0.018, 0.011), (0.090, 0.052, 0.030), (0.165, 0.102, 0.062)),
    "scrubbed": lambda: wood("scrubbed", (0.30, 0.21, 0.125), (0.53, 0.41, 0.27), (0.70, 0.58, 0.42)),
    "birch": lambda: rough_stuff("birch", (0.50, 0.44, 0.35), (0.74, 0.68, 0.56), 9, 0.004),
    # walls and floors
    "lime": lambda: rough_stuff("lime", (0.52, 0.47, 0.39), (0.70, 0.65, 0.55), 1.6, 0.006, 0.95, 16),
    "white": lambda: rough_stuff("white", (0.62, 0.59, 0.53), (0.80, 0.77, 0.70), 1.8, 0.006, 0.95, 14),
    "earth": lambda: rough_stuff("earth", (0.050, 0.030, 0.017), (0.155, 0.095, 0.052), 3.2, 0.05, 1.0, 22),
    "sand": lambda: rough_stuff("sand", (0.36, 0.26, 0.145), (0.53, 0.40, 0.24), 2.4, 0.015, 1.0, 70),
    "brick": lambda: bricks("brick", (0.34, 0.105, 0.052), (0.22, 0.062, 0.034), (0.38, 0.33, 0.27)),
    "brick_dark": lambda: bricks("brick_dark", (0.17, 0.062, 0.038), (0.10, 0.040, 0.028), (0.15, 0.125, 0.105)),
    "brick_white": lambda: bricks("brick_white", (0.68, 0.64, 0.56), (0.60, 0.565, 0.49), (0.52, 0.485, 0.42), bump=0.005),
    "tiles": lambda: bricks("tiles", (0.30, 0.115, 0.062), (0.21, 0.080, 0.046), (0.13, 0.105, 0.085), 0.24, 0.24, 0.010, 0.006, True, 0.7),
    "slabs": lambda: bricks("slabs", (0.27, 0.25, 0.22), (0.19, 0.175, 0.155), (0.085, 0.075, 0.065), 0.62, 0.46, 0.012, 0.010, True, 0.65),
    # stuffs
    "glaze_green": lambda: shiny("glaze_green", (0.022, 0.115, 0.060), (0.055, 0.225, 0.115)),
    "glaze_white": lambda: shiny("glaze_white", (0.62, 0.62, 0.56), (0.80, 0.79, 0.72)),
    "glaze_blue": lambda: shiny("glaze_blue", (0.022, 0.060, 0.22), (0.05, 0.13, 0.36)),
    "glass_green": lambda: shiny("glass_green", (0.012, 0.050, 0.024), (0.030, 0.115, 0.055), 0.08),
    "glass_brown": lambda: shiny("glass_brown", (0.055, 0.020, 0.008), (0.14, 0.055, 0.018), 0.08),
    "glass_blue": lambda: shiny("glass_blue", (0.014, 0.035, 0.12), (0.035, 0.085, 0.24), 0.08),
    "amber": lambda: shiny("amber", (0.42, 0.125, 0.012), (0.72, 0.30, 0.04), 0.12),
    "wax": lambda: rough_stuff("wax", (0.52, 0.29, 0.060), (0.74, 0.47, 0.13), 6, 0.003, 0.45),
    "tallow": lambda: rough_stuff("tallow", (0.66, 0.59, 0.44), (0.80, 0.74, 0.58), 6, 0.002, 0.5),
    "paper": lambda: rough_stuff("paper", (0.56, 0.45, 0.28), (0.74, 0.63, 0.43), 5, 0.002, 0.9),
    "ink": lambda: paint("ink", (0.018, 0.014, 0.012)),
    "leather": lambda: rough_stuff("leather", (0.085, 0.036, 0.016), (0.20, 0.092, 0.042), 9, 0.004, 0.6),
    "leather_dark": lambda: rough_stuff("leather_dark", (0.026, 0.015, 0.010), (0.075, 0.040, 0.024), 9, 0.004, 0.55),
    "sack": lambda: cloth("sack", (0.42, 0.32, 0.19), None, 0, 150),
    "cloth_red": lambda: cloth("cloth_red", (0.36, 0.030, 0.022)),
    "cloth_blue": lambda: cloth("cloth_blue", (0.035, 0.085, 0.22)),
    "cloth_sky": lambda: cloth("cloth_sky", (0.11, 0.24, 0.42)),
    "cloth_green": lambda: cloth("cloth_green", (0.065, 0.125, 0.045)),
    "cloth_grey": lambda: cloth("cloth_grey", (0.21, 0.205, 0.195)),
    "cloth_white": lambda: cloth("cloth_white", (0.68, 0.65, 0.58)),
    "cloth_ochre": lambda: cloth("cloth_ochre", (0.46, 0.27, 0.060)),
    "cloth_purple": lambda: cloth("cloth_purple", (0.13, 0.045, 0.17)),
    "towel": lambda: cloth("towel", (0.70, 0.66, 0.58), (0.42, 0.030, 0.025), 5.5),
    "red": lambda: paint("red", (0.42, 0.040, 0.026)),
    "blue": lambda: paint("blue", (0.045, 0.115, 0.27)),
    "green": lambda: paint("green", (0.075, 0.20, 0.085)),
    "ochre": lambda: paint("ochre", (0.58, 0.36, 0.085)),
    "chalk": lambda: paint("chalk", (0.70, 0.68, 0.62)),
    "slate": lambda: paint("slate", (0.040, 0.044, 0.048)),
    "skin": lambda: paint("skin", (0.40, 0.23, 0.125)),
    "fish": lambda: shiny("fish", (0.20, 0.17, 0.125), (0.46, 0.40, 0.30), 0.35, 12),
    "cheese": lambda: rough_stuff("cheese", (0.60, 0.42, 0.15), (0.74, 0.57, 0.27), 6, 0.002, 0.6),
    "grain": lambda: rough_stuff("grain", (0.52, 0.32, 0.085), (0.82, 0.58, 0.21), 90, 0.012, 0.9, 160),
    "leaf": lambda: rough_stuff("leaf", (0.055, 0.115, 0.026), (0.15, 0.24, 0.065), 14, 0.004, 0.75),
    "fern": lambda: rough_stuff("fern", (0.070, 0.13, 0.030), (0.18, 0.26, 0.075), 14, 0.004, 0.8),
    "bone": lambda: rough_stuff("bone", (0.52, 0.45, 0.32), (0.74, 0.68, 0.54), 10, 0.003, 0.55),
    "fur_red": lambda: rough_stuff("fur_red", (0.26, 0.085, 0.022), (0.50, 0.19, 0.055), 14, 0.01, 1.0, 90),
    "fur_grey": lambda: rough_stuff("fur_grey", (0.12, 0.115, 0.105), (0.34, 0.325, 0.30), 14, 0.01, 1.0, 90),
    "fur_dark": lambda: rough_stuff("fur_dark", (0.020, 0.013, 0.009), (0.075, 0.045, 0.028), 14, 0.01, 1.0, 90),
    "fur_brown": lambda: rough_stuff("fur_brown", (0.095, 0.046, 0.020), (0.24, 0.13, 0.060), 14, 0.01, 1.0, 90),
    "fur_white": lambda: rough_stuff("fur_white", (0.55, 0.52, 0.46), (0.78, 0.75, 0.68), 14, 0.01, 1.0, 90),
    # metals, lights, water
    "steel": lambda: metal("steel", (0.52, 0.53, 0.55), 0.22),
    "brass": lambda: metal("brass", (0.72, 0.46, 0.14), 0.25),
    "copper": lambda: metal("copper", (0.70, 0.27, 0.12), 0.28),
    "gold": lambda: metal("gold", (0.88, 0.58, 0.16), 0.24),
    "pewter": lambda: metal("pewter", (0.42, 0.41, 0.39), 0.35),
    "black": lambda: paint("black", (0.012, 0.010, 0.009), 0.95),
    "hot": lambda: glow("hot", (1.0, 0.30, 0.05), 9.0),
    "day": lambda: glow("day", (0.80, 0.88, 1.0), 3.2),
    "water": water,
    "light_fire": lambda: glow("light_fire", (1.0, 0.20, 0.02), 3.0),
    "light_air": lambda: glow("light_air", (0.45, 0.80, 1.0), 2.2),
    "light_water": lambda: glow("light_water", (0.06, 0.30, 1.0), 3.0),
    "light_earth": lambda: glow("light_earth", (0.85, 0.42, 0.10), 2.2),
    "light_body": lambda: glow("light_body", (1.0, 0.07, 0.08), 2.6),
    "light_spirit": lambda: glow("light_spirit", (1.0, 0.75, 0.25), 2.4),
    "light_mind": lambda: glow("light_mind", (0.52, 0.14, 1.0), 3.0),
})


# ---------------------------------------------------------------- shapes


@contextlib.contextmanager
def placed(at=(0, 0, 0), turn=0.0, tilt=None, scale=1.0):
    """What is built inside goes to `at`, turned by `turn` degrees round z after `tilt` (a matrix)."""
    objects = bpy.context.scene.collection.objects
    count = len(objects)
    yield
    m = Matrix.Translation(V(at)) @ Matrix.Rotation(math.radians(turn), 4, "Z") @ (tilt.to_4x4() if tilt else Matrix()) @ Matrix.Scale(scale, 4)
    for o in objects[count:]:
        if o.parent is None:
            o.matrix_basis = m @ o.matrix_basis


def lean(deg, axis="X"):
    return Matrix.Rotation(math.radians(deg), 3, axis)


def block(mat, a, b, bevel=0.012, wear=0.004):
    """A box between two corners, the wood's grain along its longest side."""
    a, b = V(a), V(b)
    lo, hi = V(map(min, a, b)), V(map(max, a, b))
    d, c = hi - lo, (lo + hi) / 2
    if d.x >= d.y and d.x >= d.z:
        return beam((lo.x, c.y, c.z), (hi.x, c.y, c.z), d.y, d.z, mat, wear=wear, bevel=bevel)
    if d.y >= d.z:
        return beam((c.x, lo.y, c.z), (c.x, hi.y, c.z), d.x, d.z, mat, wear=wear, bevel=bevel)
    return beam((c.x, c.y, lo.z), (c.x, c.y, hi.z), d.x, d.y, mat, up=BACK, wear=wear, bevel=bevel)


def solid(mat, a, b):
    """A plain sharp box: masonry, whose pattern lies in the room's space."""
    (x0, y0, z0), (x1, y1, z1) = V(map(min, a, b)), V(map(max, a, b))
    v = [(x, y, z) for x in (x0, x1) for y in (y0, y1) for z in (z0, z1)]
    return mesh("solid", v, [[0, 1, 3, 2], [4, 6, 7, 5], [0, 4, 5, 1], [2, 3, 7, 6], [0, 2, 6, 4], [1, 5, 7, 3]], mat, smooth=False)


def cut(ob, *cutters):
    """Take the cutters' shapes out of ob."""
    for c in cutters:
        m = ob.modifiers.new("cut", "BOOLEAN")
        m.object, m.operation, m.solver = c, "DIFFERENCE", "EXACT"
        c.hide_render = True
    return ob


def flat(points, o, size, mat, thick=0.01, ex=(1, 0, 0), ez=(0, 0, 1)):
    """An outline (u to the right, v up) cut out of a board: round o, `size` metres a unit, its front towards the camera."""
    o, ex, ez = V(o), V(ex) * size, V(ez) * size
    out = ex.cross(ez).normalized() * thick
    if sum(p[0] * q[1] - q[0] * p[1] for p, q in zip(points, [*points[1:], points[0]])) < 0:
        points = points[::-1]
    n = len(points)
    v = [o + ex * u + ez * w + k for k in (out, V((0, 0, 0))) for u, w in points]
    f = [list(range(n)), list(range(n, 2 * n))[::-1]] + [[i, i + n, (i + 1) % n + n, (i + 1) % n] for i in range(n)]
    return mesh("flat", v, f, mat, smooth=False)


def disc(r, n=28, cx=0.0, cy=0.0, squash=1.0):
    return [(cx + r * math.cos(2 * math.pi * k / n), cy + r * squash * math.sin(2 * math.pi * k / n)) for k in range(n)]


def stroke(points, w):
    """The outline of a line w wide through the points."""
    left, right = [], []
    for k, p in enumerate(points):
        a, c = V((*points[max(0, k - 1)], 0)), V((*points[min(len(points) - 1, k + 1)], 0))
        d = (c - a).normalized()
        left.append((p[0] - d.y * w / 2, p[1] + d.x * w / 2))
        right.append((p[0] + d.y * w / 2, p[1] - d.x * w / 2))
    return left + right[::-1]


def arched(w, h, n=14):
    """An opening w wide with a round head, its foot at v 0, h high."""
    r = w / 2
    return [(-r, 0), (r, 0)] + [(r * math.cos(math.pi * k / n), h - r + r * math.sin(math.pi * k / n)) for k in range(n + 1)]


def ball(at, size, mat, k=24):
    size = (size,) * 3 if isinstance(size, (int, float)) else size
    rings = 12
    v = [(size[0] * math.sin(math.pi * i / rings) * math.cos(2 * math.pi * j / k), size[1] * math.sin(math.pi * i / rings) * math.sin(2 * math.pi * j / k), -size[2] * math.cos(math.pi * i / rings))
         for i in range(rings + 1) for j in range(k)]
    f = [[i * k + j, i * k + (j + 1) % k, i * k + k + (j + 1) % k, i * k + k + j] for i in range(rings) for j in range(k)]
    return mesh("ball", v, f, mat, matrix=Matrix.Translation(V(at)))


def ring(at, r, thick, mat, facing=(0, 0, 1), k=40):
    """A hoop round the axis `facing`."""
    prof = [(r + thick * math.cos(a), thick * math.sin(a)) for a in (2 * math.pi * i / 10 for i in range(11))]
    v = [(p * math.cos(2 * math.pi * j / k), p * math.sin(2 * math.pi * j / k), z) for p, z in prof for j in range(k)]
    f = [[i * k + j, i * k + (j + 1) % k, i * k + k + (j + 1) % k, i * k + k + j] for i in range(10) for j in range(k)]
    return mesh("ring", v, f, mat, matrix=Matrix.Translation(V(at)) @ V(facing).to_track_quat("Z", "Y").to_matrix().to_4x4())


def surface(fn, nu, nv, mat, thick=0.0, smooth=True):
    """A sheet through fn(u, v), both 0 to 1."""
    v = [fn(i / nu, j / nv) for i in range(nu + 1) for j in range(nv + 1)]
    f = [[i * (nv + 1) + j, (i + 1) * (nv + 1) + j, (i + 1) * (nv + 1) + j + 1, i * (nv + 1) + j + 1] for i in range(nu) for j in range(nv)]
    ob = mesh("surface", v, f, mat, smooth=smooth)
    if thick:
        s = ob.modifiers.new("thick", "SOLIDIFY")
        s.thickness = thick
    return ob


# ---------------------------------------------------------------- the game's own models


def model(path, at, turn=0.0, scale=1.0, tilt=None):
    """A model of the game (media/models/<path>.md3) with its texture, its foot at `at`."""
    ob = md3_import.import_md3(os.path.join(REPO, "media", "models", path + ".md3"))
    m = Matrix.Translation(V(at)) @ Matrix.Rotation(math.radians(turn), 4, "Z") @ (tilt.to_4x4() if tilt else Matrix()) @ Matrix.Scale(scale, 4)
    ob.matrix_basis = m
    return ob


def animal(name, coat, at, turn=0.0, height=1.35, clip="idle", frame=20, group="animals"):
    """A beast of the game (media/models/monsters/<group>/<name>.glb), standing in a frame of its clip; turn 0 looks at
    the camera (towards -y); height: of its head, standing."""
    before = set(bpy.context.scene.objects)
    bpy.ops.import_scene.gltf(filepath=os.path.join(REPO, "media", "models", "monsters", group, name + ".glb"))
    new = [o for o in bpy.context.scene.objects if o not in before]
    rig = next(o for o in new if o.type == "ARMATURE")
    skin = [o for o in new if o.type == "MESH" and o.find_armature()]
    for o in new:
        if o.type == "MESH" and o not in skin:
            o.hide_render = True  # the importer's bone shapes
    act = next((a for a in bpy.data.actions if a.name.split(".")[0].split("_")[0] == clip or a.name == clip), None)
    if act:
        rig.animation_data_create()
        rig.animation_data.action = act
        if act.slots:
            rig.animation_data.action_slot = act.slots[0]
        for t in rig.animation_data.nla_tracks:
            t.mute = True
    bpy.context.scene.frame_set(frame)
    mat = image_material("coat_" + coat, os.path.join(REPO, "media", "textures", "monsters", group, coat + ".png"), 0.7)
    for o in skin:
        o.data.materials.clear()
        o.data.materials.append(mat)

    def box():
        dg = bpy.context.evaluated_depsgraph_get()
        pts = [e.matrix_world @ v.co for o in skin for e in [o.evaluated_get(dg)] for v in e.data.vertices]
        return V([min(p[k] for p in pts) for k in range(3)]), V([max(p[k] for p in pts) for k in range(3)])

    rig.data.pose_position = "REST"  # its height standing, not grazing
    lo, hi = box()
    s = height / (hi.z - lo.z)
    rig.data.pose_position = "POSE"
    lo, hi = box()
    dg = bpy.context.evaluated_depsgraph_get()
    out = []
    m = Matrix.Translation(V(at)) @ Matrix.Rotation(math.radians(turn + 180), 4, "Z") @ Matrix.Scale(s, 4) @ Matrix.Translation(V((-(lo.x + hi.x) / 2, -(lo.y + hi.y) / 2, -lo.z)))
    for o in skin:  # frozen: the next beast's clip must not move it
        e = o.evaluated_get(dg)
        me = bpy.data.meshes.new_from_object(e)
        w = o.matrix_world.copy()
        still = bpy.data.objects.new(coat, me)
        bpy.context.scene.collection.objects.link(still)
        still.matrix_world = m @ w
        out.append(still)
    for o in new:
        bpy.data.objects.remove(o, do_unlink=True)
    for a in list(bpy.data.actions):
        bpy.data.actions.remove(a)
    return out


# ---------------------------------------------------------------- rooms


def floor(M, mat="floor", x=6.5, y=9.5):
    mesh("floor", [(-x, -2.5, 0), (x, -2.5, 0), (x, y, 0), (-x, y, 0)], [[0, 1, 2, 3]], M[mat])


def plank_floor(M, X, Y, mat="board", width=0.24, along="y"):
    """Boards, into the room or across it."""
    floor(M, "black")
    lo, hi = (-X, X) if along == "y" else (-1.5, Y)
    p = lo
    while p < hi:
        w = width * random.uniform(0.85, 1.15)
        z = random.uniform(-0.003, 0.003)
        a, b = ((p + w / 2, -1.6, 0.012 + z), (p + w / 2, Y, 0.012 + z)) if along == "y" else ((-X, p + w / 2, 0.012 + z), (X, p + w / 2, 0.012 + z))
        beam(a, b, w - 0.006, 0.03, M[mat], wear=0.002, bevel=0.004)
        p += w


def holes_of(wins, left):
    return [(x - w / 2 - left, x + w / 2 - left, z - h / 2, z + h / 2) for x, z, w, h in wins]


def log_room(M, X, Y, Z, wins=(), wood="log", gap="moss", r=0.135, frame="beam", bars=(1, 1), roof="beam", beams="beam", beams_at=(1.75, 3.35, 4.95), rise=2.9, holes=()):
    """Log walls under an open roof; wins: (x, z, w, h) in the back wall."""
    left = -X - 0.3
    log_wall(M, (left, Y, 0), (-left, Y, 0), Z + 0.1, holes_of([*wins, *holes], left), r, wood, gap)
    for s in (-1, 1):
        log_wall(M, (s * X, -1.5, 0.12), (s * X, Y + 0.3, 0.12), Z, (), r, wood, gap)
    for x, z, w, h in wins:
        window(M, (x, z), w, h, Y, frame, bars)
        for z0, z1 in ((z - h / 2 - 0.06 - r * 2, z - h / 2 - 0.02), (z + h / 2 + 0.02, z + h / 2 + 0.06 + r * 2)):  # a whole log is cut: boards fill the rest
            block(M[wood], (x - w / 2 - 0.12, Y, z0), (x + w / 2 + 0.12, Y + 0.06, z1), 0.004)
    open_roof(M, X, Y, Z, beams_at, rise, wood, roof, beams, r)


def open_roof(M, X, Y, Z, beams_at, rise=2.9, wood="log", roof="beam", beams="beam", r=0.135):
    for y in beams_at:
        beam((-X - 0.2, y, Z + 0.05), (X + 0.2, y, Z + 0.05), 0.19, 0.21, M[beams], bevel=0.025)
        for s in (-1, 1):
            beam((s * (X + 0.2), y, Z + 0.1), (0, y, Z + rise), 0.13, 0.15, M[beams])
    n = round(math.hypot(X, rise) / 0.35)
    slope = V((0, 0, X + 0.25)) + V((rise, 0, 0))
    for s in (-1, 1):
        for i in range(n + 1):
            t = (i + 0.5) / (n + 1)
            p = V((s * (X + 0.25) * (1 - t), 0, Z + 0.22 + rise * t))
            beam(p + V((0, -1.5, 0)), p + V((0, Y + 0.4, 0)), 0.36, 0.03, M[roof], up=V((s * slope.x, 0, slope.z)).normalized())
    if wood:
        z = Z + 0.1 + r * 0.9  # close on the wall's top log
        while z < Z + rise - 0.2:
            half = (X + 0.2) * (1 - (z - Z) / (rise + 0.05))
            log((-half, Y, z), (half, Y, z), r, M[wood])
            z += r * 1.86


def flat_ceiling(M, X, Y, Z, boards, joists, step=0.95, carved=None):
    """Boards on joists across the room; `carved`: one great beam along it, painted with a zigzag."""
    x = -X
    while x < X:
        beam((x + 0.14, -1.5, Z + 0.02), (x + 0.14, Y, Z + 0.02), 0.274, 0.035, M[boards], wear=0.003, bevel=0.006)
        x += 0.28
    y = 0.85
    while y < Y - 0.2:
        beam((-X, y, Z - 0.09), (X, y, Z - 0.09), 0.17, 0.19, M[joists], bevel=0.02)
        y += step


def frame_room(M, X, Y, Z, wins=(), wood="frame", fill="lime", brace=True, ceiling=True, mid=1.12, bars=(2, 2), posts=None):
    """The Germanic timber frame: lime between dark posts, rails and braces; joists and boards overhead."""
    left = -X - 0.2
    holes = holes_of(wins, left)
    cells_x = sorted({0.0, 2 * X + 0.4, *[h for hole in holes for h in hole[:2]]})
    for a, b in zip(cells_x, cells_x[1:]):
        hole = next((h for h in holes if abs(h[0] - a) < 1e-6), None)
        for z0, z1 in ((0, hole[2]), (hole[3], Z + 0.1)) if hole else ((0, Z + 0.1),):
            solid(M[fill], (left + a, Y, z0), (left + b, Y + 0.25, z1))
    for s in (-1, 1):
        solid(M[fill], (s * X, -1.6, 0), (s * (X + 0.25), Y + 0.25, Z + 0.1))
    posts = posts or [-X + 0.09 + (2 * X - 0.18) * i / 6 for i in range(7)]
    t = 0.15

    def clear(x, z0, z1):
        return not any(abs(x - w[0]) < w[2] / 2 + t / 2 and z0 < w[1] + w[3] / 2 and z1 > w[1] - w[3] / 2 for w in wins)

    for z in (0.09, Z - 0.09):
        block(M[wood], (-X, Y - 0.03, z - 0.09), (X, Y + 0.1, z + 0.09), 0.01)
    for x in posts:
        if clear(x, 0, Z):
            block(M[wood], (x - t / 2, Y - 0.035, 0.1), (x + t / 2, Y + 0.1, Z - 0.1), 0.01)
    for a, b in zip(posts, posts[1:]):
        if clear((a + b) / 2, mid - 0.07, mid + 0.07):
            block(M[wood], (a, Y - 0.025, mid - 0.07), (b, Y + 0.1, mid + 0.07), 0.01)
    if brace:
        for (a, b), up in (((posts[0], posts[1]), 1), ((posts[-1], posts[-2]), 1)):
            beam((a, Y + 0.03, mid if up else 0.15), (b, Y + 0.03, Z - 0.15), 0.12, 0.11, M[wood], up=(V((b - a, 0, Z - mid)).cross(BACK)).normalized())
    for s in (-1, 1):
        for z in (0.09, mid, Z - 0.09):
            block(M[wood], (s * (X - 0.03), -1.6, z - 0.07), (s * (X + 0.1), Y, z + 0.07), 0.01)
        for y in (0.6, 1.9, 3.2, 4.5, Y - 0.08):
            block(M[wood], (s * (X - 0.035), y - t / 2, 0.1), (s * (X + 0.1), y + t / 2, Z - 0.1), 0.01)
    for w in wins:
        window(M, w[:2], w[2], w[3], Y + 0.06, wood, bars, 0.22)
    if ceiling:
        flat_ceiling(M, X, Y, Z, "board", wood)


def izba_room(M, X, Y, Z, wins=(), ceiling=True, wood="log_gold", boards="board_gold", trim=("red", "blue")):
    """The Slavic izba: yellow logs, a plank ceiling, windows in carved frames (`trim`: their colours)."""
    left = -X - 0.3
    log_wall(M, (left, Y, 0), (-left, Y, 0), Z + 0.1, holes_of(wins, left), 0.14, wood, "flax")
    for s in (-1, 1):
        log_wall(M, (s * X, -1.5, 0.12), (s * X, Y + 0.3, 0.12), Z, (), 0.14, wood, "flax")
    for w in wins:
        window(M, w[:2], w[2], w[3], Y, boards, (1, 1))
        if trim:
            carved_trim(M, w, Y - 0.2, trim)
    if ceiling:
        flat_ceiling(M, X, Y, Z, boards, boards, 1.3)


def carved_trim(M, win, y, cols=("red", "blue")):
    """A painted, carved frame round a window: side boards, a gable with a sun, teeth under the sill."""
    x, z, w, h = win
    for s in (-1, 1):
        block(M[cols[0]], (x + s * (w / 2 + 0.05), y - 0.02, z - h / 2 - 0.08), (x + s * (w / 2 + 0.15), y + 0.02, z + h / 2 + 0.08), 0.006)
        for k in range(4):
            flat(disc(0.028, 12), (x + s * (w / 2 + 0.10), y - 0.02, z - h / 2 + h * (k + 0.5) / 4), 1.0, M["chalk"], 0.008)
    top = z + h / 2 + 0.08
    flat([(-w / 2 - 0.2, 0), (w / 2 + 0.2, 0), (w / 2 + 0.2, 0.07), (w / 4, 0.13), (0.07, 0.27), (-0.07, 0.27), (-w / 4, 0.13), (-w / 2 - 0.2, 0.07)], (x, y + 0.01, top), 1.0, M[cols[1]], 0.03)
    flat(disc(0.05, 16), (x, y - 0.02, top + 0.12), 1.0, M["ochre"], 0.012)
    for k in range(9):
        a = math.pi * k / 8
        flat(stroke([(0.065 * math.cos(a), 0.065 * math.sin(a)), (0.105 * math.cos(a), 0.105 * math.sin(a))], 0.014), (x, y - 0.02, top + 0.12), 1.0, M["ochre"], 0.01)
    foot = z - h / 2 - 0.09
    n = max(4, round((w + 0.4) / 0.09))
    pts = [(-w / 2 - 0.2, 0.0)]
    for k in range(n):
        a = -w / 2 - 0.2 + (w + 0.4) * k / n
        b = a + (w + 0.4) / n
        pts += [(a, -0.06), ((a + b) / 2, -0.12), (b, -0.06)]
    flat([*pts, (w / 2 + 0.2, 0.0)], (x, y + 0.01, foot), 1.0, M[cols[0]], 0.025)


def brick_room(M, X, Y, Z, mat="brick", wins=(), vault="brick", ribs="brick_dark", rise=1.6, bays=(1.3, 3.5, 5.7)):
    """Brick walls under a barrel vault with ribs; wins: (x, z, w, h), tall, round-headed."""
    wall = solid(M[mat], (-X - 0.3, Y, 0), (X + 0.3, Y + 0.5, Z + rise + 0.3))
    cutters = []
    for x, z, w, h in wins:
        cutters.append(flat(arched(w, h), (x, Y + 0.7, z - h / 2), 1.0, M[mat], 0.9))
        sky = flat(arched(w * 1.1, h * 1.1), (x, Y + 0.42, z - h / 2 - 0.03), 1.0, M["sky"], 0.01)
        sky.visible_shadow = False
        for k in range(1, 3):
            u = x - w / 2 + w * k / 3
            block(M["iron"], (u - 0.008, Y + 0.3, z - h / 2), (u + 0.008, Y + 0.316, z + h / 2 - 0.03), 0.002)
        for k in range(1, round(h / 0.22)):
            v = z - h / 2 + 0.22 * k
            block(M["iron"], (x - w / 2, Y + 0.3, v - 0.006), (x + w / 2, Y + 0.312, v + 0.006), 0.002)
    cut(wall, *cutters)
    for s in (-1, 1):
        solid(M[mat], (s * X, -2, 0), (s * (X + 0.3), Y + 0.3, Z + 0.1))

    def shell(r):
        return lambda u, v: V((-(X - r) * math.cos(math.pi * u), -2 + (Y + 2.2) * v, Z + (rise - r) * math.sin(math.pi * u)))

    surface(shell(0.0), 40, 4, M[vault])
    for y in bays:
        pts = [(-(X - 0.1) * math.cos(math.pi * i / 30), Z + (rise - 0.1) * math.sin(math.pi * i / 30)) for i in range(31)]
        for (x0, z0), (x1, z1) in zip(pts, pts[1:]):
            m = V((x1 - x0, 0, z1 - z0))
            beam((x0, y, z0), (x1, y, z1), 0.24, 0.2, M[ribs], up=m.cross(BACK).normalized() * -1, wear=0.0, bevel=0.03)
        for s in (-1, 1):
            solid(M[ribs], (s * X, y - 0.16, 0), (s * (X - 0.2), y + 0.16, Z))
            block(M[ribs], (s * X, y - 0.21, Z - 0.12), (s * (X - 0.27), y + 0.21, Z + 0.02), 0.02)


# ---------------------------------------------------------------- light


def day(win, Y, sun=9000, sky=16, aim=(0.12, 0.0), from_x=-1.0):
    """The day at a window of the back wall: a low sun through it, its blue light."""
    x, z, w, h = win
    if sun:
        light("SPOT", (x + from_x, Y + 2.8, z + 2.03), sun, (1.0, 0.88, 0.68), 0.04, (x + aim[0], Y, z + aim[1]), 0.5)
    light("AREA", (x, Y - 0.25, z), sky, (0.70, 0.83, 1.0), max(w, h), (x, 0, 0.6))


def fire_light(at, power=95, size=0.13):
    x, y, z = at
    light("POINT", (x, y, z), power, FIRE, size)


def fill(power=60, at=(-1.6, -1.2, 2.3), to=(-0.4, 3.6, 0.6), colour=(1.0, 0.80, 0.58), size=1.6):
    """A little light from the door behind the camera."""
    light("AREA", at, power, colour, size, to)


def lantern(M, at, top, power=22):
    """An iron ring lamp with a flame, hung from `top`."""
    x, y, z = at
    lathe([(0.001, 0), (0.07, 0.0), (0.085, 0.02), (0.085, 0.035), (0.06, 0.03), (0.001, 0.02)], at, M["iron"])
    for k in range(4):
        a = math.pi / 4 + math.pi / 2 * k
        beam((x + 0.075 * math.cos(a), y + 0.075 * math.sin(a), z + 0.02), (x + 0.075 * math.cos(a), y + 0.075 * math.sin(a), z + 0.24), 0.01, 0.01, M["iron"], bevel=0.002)
    lathe([(0.095, 0.24), (0.09, 0.26), (0.03, 0.33), (0.001, 0.34)], at, M["iron"])
    lathe([(0.02, 0.03), (0.02, 0.10), (0.001, 0.10)], at, M["tallow"])
    flame((x, y, z + 0.1), 0.07, 0.012, M["flame"])
    rope([(x, y, z + 0.33), (x, y, (z + top) / 2 + 0.1), (x, y, top)], 0.006, M["iron"])
    light("POINT", (x, y, z + 0.15), power, WARM, 0.03)


def taper(M, at, h=0.16, r=0.016, power=3.0, mat="candle"):
    """A candle alone, standing on something; power 0: its flame gives no light of its own."""
    x, y, z = at
    lathe([(r, 0), (r * 0.95, h * 0.8), (r * 0.8, h), (0.001, h - 0.004)], at, M[mat], wobble=0.05, k=16)
    flame((x, y, z + h), 0.05, 0.009, M["flame"])
    if power:
        light("POINT", (x, y, z + h + 0.04), power, WARM, 0.012)


# ---------------------------------------------------------------- furniture


def bracket_shelf(M, x0, x1, y, z, deep=0.27, mat="board", hold="beam"):
    """A board on brackets against the back wall, whose face is at y."""
    beam((x0, y - deep / 2, z), (x1, y - deep / 2, z), deep, 0.04, M[mat])
    n = max(2, round((x1 - x0) / 0.9))
    for i in range(n):
        x = x0 + 0.2 + (x1 - x0 - 0.4) * i / (n - 1)
        beam((x, y, z - 0.22), (x, y - deep * 0.85, z - 0.03), 0.05, 0.05, M[hold])


def case(M, x0, x1, y, z1, rows, deep=0.36, mat="board", z0=0.12, back=True):
    """Shelves between uprights against a wall whose face is at y; gives the boards' heights."""
    for x in (x0, x1):
        block(M[mat], (x - 0.025, y - deep, 0), (x + 0.025, y, z1), 0.008)
    if back:
        n = max(2, round((x1 - x0) / 0.26))
        for i in range(n):
            a = x0 + (x1 - x0) * i / n
            block(M[mat], (a + 0.002, y - 0.02, z0), (a + (x1 - x0) / n - 0.002, y, z1), 0.004)
    zs = [z0 + (z1 - z0) * i / rows for i in range(rows + 1)]
    for z in zs:
        block(M[mat], (x0, y - deep, z - 0.017), (x1, y - 0.02, z + 0.017), 0.006)
    return [z + 0.018 for z in zs[:-1]]


def counter(M, x0, x1, y, deep=0.6, h=0.95, mat="board", top="pale"):
    """A shop's counter: a boarded front, a thick top."""
    n = max(3, round((x1 - x0) / 0.24))
    for i in range(n):
        a, w = x0 + (x1 - x0) * i / n, (x1 - x0) / n
        block(M[mat], (a + 0.003, y - deep / 2, 0.02), (a + w - 0.003, y - deep / 2 + 0.03, h - 0.05), 0.006)
    for x in (x0, x1):
        block(M[mat], (x - 0.03, y - deep / 2, 0), (x + 0.03, y + deep / 2, h - 0.05), 0.008)
    block(M[mat], (x0 - 0.03, y - deep / 2 - 0.02, 0.0), (x1 + 0.03, y - deep / 2 + 0.02, 0.1), 0.008)
    block(M[top], (x0 - 0.08, y - deep / 2 - 0.07, h - 0.05), (x1 + 0.08, y + deep / 2 + 0.03, h), 0.014)


def chest(M, at, w=0.8, d=0.42, h=0.42, turn=0.0, mat="board", band="iron", lid_open=False):
    with placed(at, turn):
        block(M[mat], (-w / 2, -d / 2, 0), (w / 2, d / 2, h * 0.68), 0.012)
        if lid_open:
            block(M[mat], (-w / 2, d / 2 - 0.02, h * 0.68), (w / 2, d / 2 + 0.03, h * 1.5), 0.012)
        else:
            block(M[mat], (-w / 2 - 0.015, -d / 2 - 0.015, h * 0.69), (w / 2 + 0.015, d / 2 + 0.015, h), 0.03)
        for x in (-w * 0.33, w * 0.33):
            block(M[band], (x - 0.022, -d / 2 - 0.022, 0.0), (x + 0.022, -d / 2 - 0.004, h - 0.01), 0.003)
        block(M[band], (-0.045, -d / 2 - 0.026, h * 0.5), (0.045, -d / 2 - 0.004, h * 0.76), 0.004)


def stool(M, at, h=0.45, r=0.17, mat="board"):
    x, y = at
    lathe([(0.001, h - 0.05), (r, h - 0.05), (r + 0.01, h - 0.03), (r + 0.01, h - 0.01), (r, h), (0.001, h)], (x, y, 0), M[mat], wobble=0.02)
    for a in (0.5, 2.6, 4.7):
        d = V((math.cos(a), math.sin(a), 0))
        beam(V((x, y, h - 0.04)) + d * r * 0.5, V((x, y, 0)) + d * r * 1.05, 0.036, 0.036, M["beam"])


def long_table(M, x0, x1, y0, y1, h=0.76, mat="board", leg="beam", cross=False):
    """A plank table, along x or y, on straight or crossed legs."""
    along_x = x1 - x0 > y1 - y0
    n = 3
    for i in range(n):
        if along_x:
            a, w = y0 + (y1 - y0) * i / n, (y1 - y0) / n
            block(M[mat], (x0, a + 0.003, h - 0.05), (x1, a + w - 0.003, h), 0.01)
        else:
            a, w = x0 + (x1 - x0) * i / n, (x1 - x0) / n
            block(M[mat], (a + 0.003, y0, h - 0.05), (a + w - 0.003, y1, h), 0.01)
    if along_x:
        for x in (x0 + 0.2, x1 - 0.2):
            if cross:
                beam((x, y0 + 0.03, 0), (x, y1 - 0.03, h - 0.05), 0.07, 0.07, M[leg], up=V((1, 0, 0)))
                beam((x + 0.05, y1 - 0.03, 0), (x + 0.05, y0 + 0.03, h - 0.05), 0.07, 0.07, M[leg], up=V((1, 0, 0)))
            else:
                for y in (y0 + 0.08, y1 - 0.08):
                    block(M[leg], (x - 0.04, y - 0.04, 0), (x + 0.04, y + 0.04, h - 0.05), 0.008)
        block(M[leg], (x0 + 0.2, (y0 + y1) / 2 - 0.03, 0.2), (x1 - 0.2, (y0 + y1) / 2 + 0.03, 0.28), 0.008)
    else:
        for y in (y0 + 0.15, y1 - 0.15):
            for x in (x0 + 0.07, x1 - 0.07):
                block(M[leg], (x - 0.04, y - 0.04, 0), (x + 0.04, y + 0.04, h - 0.05), 0.008)
        for x in (x0 + 0.07, x1 - 0.07):
            block(M[leg], (x - 0.025, y0 + 0.15, 0.12), (x + 0.025, y1 - 0.15, 0.19), 0.008)


def form(M, x0, x1, y0, y1, h=0.45, mat="board", leg="beam"):
    """A bench: a plank on two boards."""
    block(M[mat], (x0, y0, h - 0.05), (x1, y1, h), 0.01)
    if x1 - x0 > y1 - y0:
        for x in (x0 + 0.2, x1 - 0.2):
            block(M[leg], (x - 0.025, y0 + 0.03, 0), (x + 0.025, y1 - 0.03, h - 0.05), 0.006)
    else:
        for y in (y0 + 0.2, y1 - 0.2):
            block(M[leg], (x0 + 0.03, y - 0.025, 0), (x1 - 0.03, y + 0.025, h - 0.05), 0.006)


def stairs(M, x0, y0, x1, y1, z1, steps=9, mat="board", wide=0.85, rail=True):
    """A straight open stair along x from (x0, y) up to (x1, z1), its middle at y0 (y1: unused depth, kept straight)."""
    y = (y0 + y1) / 2
    d = V((x1 - x0, 0, z1))
    for s in (-1, 1):
        beam((x0, y + s * wide / 2, 0.0), (x1, y + s * wide / 2, z1), 0.06, 0.24, M[mat], up=d.cross(BACK).normalized() * (1 if x1 < x0 else -1))
    for i in range(steps):
        t = (i + 0.7) / steps
        x, z = x0 + (x1 - x0) * t, z1 * t
        block(M[mat], (x - 0.14, y - wide / 2, z), (x + 0.14, y + wide / 2, z + 0.045), 0.008)
    if rail:
        yr = y - wide / 2
        for t in (0.05, 0.5, 0.95):
            block(M[mat], (x0 + (x1 - x0) * t - 0.03, yr - 0.03, z1 * t), (x0 + (x1 - x0) * t + 0.03, yr + 0.03, z1 * t + 0.9), 0.006)
        beam((x0 - 0.05 * (1 if x1 > x0 else -1), yr, 0.85), (x1, yr, z1 + 0.88), 0.06, 0.07, M[mat])


# ---------------------------------------------------------------- wares


def sack(M, at, r=0.24, h=0.55, mat="sack", open_with=None, tilt=None):
    """A full sack, tied; or open, its grain showing."""
    if open_with:
        lathe([(0.001, 0), (0.8 * r, 0), (r, 0.12 * h), (1.05 * r, 0.45 * h), (0.92 * r, 0.8 * h), (0.95 * r, 0.9 * h), (1.04 * r, 0.88 * h), (1.0 * r, 0.96 * h), (0.86 * r, 0.93 * h), (0.84 * r, 0.8 * h)], at, M[mat],
              wobble=0.12, tilt=tilt)
        lathe([(0.9 * r, 0.8 * h), (0.6 * r, 0.93 * h), (0.001, 1.0 * h)], at, M[open_with], wobble=0.08, tilt=tilt)
        return
    lathe([(0.001, 0), (0.8 * r, 0), (r, 0.12 * h), (1.06 * r, 0.42 * h), (0.90 * r, 0.72 * h), (0.40 * r, 0.86 * h), (0.24 * r, 0.89 * h), (0.36 * r, 0.93 * h), (0.52 * r, 0.985 * h), (0.001, 0.95 * h)], at, M[mat],
          wobble=0.24, tilt=tilt)
    if tilt is None:
        lathe([(0.25 * r, 0.87 * h), (0.30 * r, 0.885 * h), (0.25 * r, 0.90 * h)], at, M["wool"])


def crate(M, at, w=0.5, d=0.4, h=0.35, turn=0.0, mat="board"):
    with placed(at, turn):
        for k in range(3):
            z0, z1 = h * k / 3 + 0.004, h * (k + 1) / 3 - 0.004
            for s in (-1, 1):
                block(M[mat], (-w / 2, s * (d / 2 - 0.02), z0), (w / 2, s * d / 2, z1), 0.004)
                block(M[mat], (s * (w / 2 - 0.02), -d / 2 + 0.02, z0), (s * w / 2, d / 2 - 0.02, z1), 0.004)
        for sx in (-1, 1):
            block(M[mat], (sx * (w / 2 - 0.05), -d / 2 - 0.018, 0), (sx * (w / 2 + 0.002), -d / 2, h), 0.004)
        block(M["black"], (-w / 2 + 0.02, -d / 2 + 0.02, 0), (w / 2 - 0.02, d / 2 - 0.02, h * 0.6), 0.002)


def bottle(at, r, h, mat, cork=None):
    lathe([(0.001, 0), (0.9 * r, 0), (r, 0.05 * h), (r, 0.5 * h), (0.8 * r, 0.62 * h), (0.3 * r, 0.74 * h), (0.28 * r, 0.93 * h), (0.38 * r, 0.94 * h), (0.38 * r, h), (0.001, h)], at, mat, k=24)
    if cork:
        lathe([(0.24 * r, h), (0.26 * r, h * 1.06), (0.001, h * 1.07)], at, cork, k=12)


def bolt(M, at, mat, length=0.55, r=0.075, axis="x"):
    """A roll of cloth lying along x or y."""
    x, y, z = at
    a, b = ((x - length / 2, y, z + r), (x + length / 2, y, z + r)) if axis == "x" else ((x, y - length / 2, z + r), (x, y + length / 2, z + r))
    log(a, b, r, M[mat])
    d = (V(b) - V(a)).normalized()
    for p, s in ((V(a), -1), (V(b), 1)):
        log(p + d * s * 0.001, p + d * s * 0.03, r * 0.22, M["pale"])


def folded(M, at, mat, w=0.36, d=0.28, h=0.07):
    x, y, z = at
    for k in range(2):
        block(M[mat], (x - w / 2, y - d / 2, z + h / 2 * k), (x + w / 2, y + d / 2, z + h / 2 * (k + 1) - 0.002), 0.016, 0.006)


def book(M, at, mat, w=0.05, h=0.26, d=0.19, tilt=0.0):
    """A book standing, its spine to the room."""
    with placed(at, 0, lean(tilt, "Y")):
        block(M[mat], (-w / 2, -d / 2, 0), (-w / 2 + 0.008, d / 2, h), 0.002)
        block(M[mat], (w / 2 - 0.008, -d / 2, 0), (w / 2, d / 2, h), 0.002)
        block(M[mat], (-w / 2, -d / 2 - 0.006, 0), (w / 2, -d / 2 + 0.006, h), 0.004)
        block(M["paper"], (-w / 2 + 0.008, -d / 2 + 0.006, 0.006), (w / 2 - 0.008, d / 2 - 0.008, h - 0.006), 0.001)
        for t in (0.2, 0.5, 0.8):
            block(M["leather_dark"], (-w / 2 - 0.002, -d / 2 - 0.012, h * t - 0.006), (w / 2 + 0.002, -d / 2, h * t + 0.006), 0.002)


def books(M, x0, x1, y, z, mats=("leather", "leather_dark", "red", "green", "blue", "ochre"), gaps=0.12):
    x = x0
    while x < x1 - 0.06:
        w = random.uniform(0.035, 0.075)
        if random.random() > gaps:
            book(M, (x + w / 2, y, z), random.choice(mats), w, random.uniform(0.2, 0.29), 0.18, random.choice((0, 0, 0, 0, 5)))
        x += w + 0.004


def open_book(M, at, w=0.5, d=0.34, turn=0.0, tilt=0.0, lines=True):
    with placed(at, turn, lean(tilt)):
        block(M["leather_dark"], (-w / 2 - 0.01, -d / 2 - 0.01, 0), (w / 2 + 0.01, d / 2 + 0.01, 0.012), 0.003)
        for s in (-1, 1):
            surface(lambda u, v, s=s: V((s * w / 2 * u, -d / 2 + d * v, 0.012 + 0.035 * math.sin(math.pi * min(1, u * 1.1 + 0.02)) ** 0.7 * (1 - u * 0.45))), 12, 2, M["paper"], 0.003)
            for k in range(8) if lines else ():
                ln = random.uniform(0.7, 0.95)
                surface(lambda u, v, s=s, k=k, ln=ln: V((s * w / 2 * (0.14 + 0.72 * ln * u), d / 2 - d * (0.14 + 0.095 * k) - 0.008 * v,
                                                        0.0155 + 0.035 * math.sin(math.pi * min(1, (0.14 + 0.72 * ln * u) * 1.1 + 0.02)) ** 0.7 * (1 - (0.14 + 0.72 * ln * u) * 0.45))), 10, 1, M["ink"])


def scroll(M, at, length=0.3, r=0.022, turn=0.0, tie="red"):
    with placed(at, turn):
        log((-length / 2, 0, r), (length / 2, 0, r), r, M["paper"])
        log((-0.008, 0, r), (0.008, 0, r), r * 1.12, M[tie])


def loaf(M, at, r=0.14, long=1.0, turn=0.0):
    with placed(at, turn):
        ob = lathe([(0.001, 0), (0.78 * r, 0.0), (r, 0.22 * r), (0.9 * r, 0.55 * r), (0.5 * r, 0.75 * r), (0.001, 0.8 * r)], (0, 0, 0), M["bread"], wobble=0.07)
        ob.matrix_basis = Matrix.Diagonal((long, 1, 1, 1))


def cheese(M, at, r=0.12, h=0.09):
    lathe([(0.001, 0), (0.93 * r, 0), (r, 0.15 * h), (r, 0.85 * h), (0.93 * r, h), (0.001, h)], at, M["cheese"], wobble=0.02)


def mug(M, at, r=0.045, h=0.12, mat="board", turn=0.4):
    lathe([(0.001, 0), (r, 0), (0.92 * r, h), (0.78 * r, h), (0.8 * r, 0.15 * h), (0.001, 0.1 * h)], at, M[mat], k=20)
    out = V((math.cos(turn), math.sin(turn), 0))
    rope([V(at) + out * a + UP * b * h for a, b in ((0.9 * r, 0.85), (1.7 * r, 0.8), (1.7 * r, 0.35), (0.95 * r, 0.25))], 0.007, M[mat])


def plate(M, at, r=0.12, mat="pewter", tilt=None):
    lathe([(0.001, 0), (0.6 * r, 0), (0.7 * r, 0.02), (r, 0.03), (r, 0.036), (0.68 * r, 0.027), (0.001, 0.008)], at, M[mat], tilt=tilt)


def tub(M, at, r=0.3, h=0.4, fill="water", mat="board"):
    """An open tub of staves, full."""
    x, y, z = at
    lathe([(0.001, 0), (0.86 * r, 0), (0.88 * r, 0.01 * h), (0.90 * r, 0.18 * h), (0.94 * r, 0.5 * h), (0.975 * r, 0.8 * h), (r, 0.98 * h), (0.99 * r, h), (0.93 * r, h), (0.92 * r, 0.97 * h), (0.82 * r, 0.06 * h), (0.001, 0.05 * h)], at, M[mat], k=36)
    for u in (0.18, 0.78):
        rr = r * (0.88 + 0.12 * u) + 0.004
        lathe([(rr, h * u - 0.016), (rr + 0.006, h * u - 0.016), (rr + 0.007, h * u + 0.016), (rr + 0.001, h * u + 0.016)], at, M["iron"])
    if fill:
        lathe([(0.92 * r, 0.86 * h), (0.001, 0.865 * h)], at, M[fill])


def bucket(M, at, r=0.14, h=0.26, fill="water", mat="board"):
    tub(M, at, r, h, fill, mat)
    x, y, z = at
    rope([(x - 0.95 * r, y, z + h * 0.95), (x - 0.7 * r, y - 0.05, z + h + r * 0.6), (x, y - 0.08, z + h + r * 0.95), (x + 0.7 * r, y - 0.05, z + h + r * 0.6), (x + 0.95 * r, y, z + h * 0.95)], 0.007, M["iron"])


def scales(M, at, h=0.5, w=0.24, mat="brass"):
    """A balance on a foot, its pans on chains."""
    x, y, z = at
    lathe([(0.001, 0), (0.09, 0), (0.1, 0.015), (0.03, 0.03), (0.014, 0.06), (0.011, h * 0.5), (0.018, h * 0.52), (0.011, h * 0.55), (0.01, h - 0.02), (0.02, h), (0.001, h + 0.04)], at, M[mat])
    dz = 0.03
    beam((x - w, y, z + h - 0.02 - dz), (x + w, y, z + h - 0.02 + dz), 0.012, 0.018, M[mat], bevel=0.003)
    for s in (-1, 1):
        top = V((x + s * w, y, z + h - 0.02 + s * dz))
        pan = top - UP * h * 0.6
        for a in (0.5, 2.6, 4.7):
            strands("chain", [(top, pan + V((0.075 * math.cos(a), 0.075 * math.sin(a), 0.012)))], M[mat], 0.002)
        lathe([(0.001, 0), (0.05, 0.003), (0.08, 0.016), (0.078, 0.018), (0.05, 0.007), (0.001, 0.005)], pan, M[mat])


def fish_string(M, x, y, z, n=6, size=0.24, gap=0.075, along=(1, 0)):
    """Dried fish hung by their tails in a row."""
    for i in range(n):
        px, py = x + along[0] * gap * i, y + along[1] * gap * i
        L = size * random.uniform(0.85, 1.15)
        with placed((px, py, z), random.uniform(-25, 25) + 65, lean(random.uniform(-6, 6))):
            lathe([(0.001, -L), (0.018, -0.93 * L), (0.030, -0.72 * L), (0.031, -0.55 * L), (0.018, -0.25 * L), (0.006, -0.1 * L), (0.001, -0.08 * L)], (0, 0, 0), M["fish"], k=16).matrix_basis = Matrix.Diagonal((1.5, 0.5, 1, 1))
            flat([(-0.01, -0.1 * L), (0.01, -0.1 * L), (0.045, 0.02), (0, -0.01), (-0.045, 0.02)], (0, 0, 0), 1.0, M["fish"], 0.004)
            flat([(0.035, -0.6 * L), (0.06, -0.42 * L), (0.03, -0.4 * L)], (0, 0, 0), 1.0, M["fish"], 0.004)


def sausage(M, x, y, z, r=0.11):
    rope([(x - r * 0.5, y, z), (x - r, y, z - r * 1.3), (x, y, z - r * 2.4), (x + r, y, z - r * 1.3), (x + r * 0.5, y, z)], 0.021, M["bread"])


def ham(M, x, y, z, s=1.0):
    lathe([(0.001, -0.42 * s), (0.08 * s, -0.40 * s), (0.125 * s, -0.28 * s), (0.10 * s, -0.14 * s), (0.04 * s, -0.04 * s), (0.028 * s, 0.03 * s), (0.001, 0.04 * s)], (x, y, z), M["bread"], wobble=0.12)
    rope([(x, y, z + 0.02), (x, y, z + 0.12), (x, y, z + 0.25)], 0.006, M["flax"])


WARES = {
    "pot": lambda M, x, y, z: pot((x, y, z), random.uniform(0.08, 0.11), random.uniform(0.17, 0.25), M[random.choice(("clay", "clay", "clay_dark"))]),
    "jug": lambda M, x, y, z: jug((x, y, z), 0.075, random.uniform(0.2, 0.25), M["clay"], random.uniform(3.5, 5.5)),
    "bottle": lambda M, x, y, z: [bottle((x + d, y + random.uniform(-0.05, 0.05), z), 0.036, random.uniform(0.17, 0.24), M[random.choice(("glass_green", "glass_brown", "glass_blue"))], M["pale"]) for d in (-0.05, 0.045)],
    "bowls": lambda M, x, y, z: [bowl((x, y, z + 0.035 * k), 0.10 - 0.004 * k, 0.07, M["pale"]) for k in range(3)],
    "box": lambda M, x, y, z: block(M[random.choice(("pale", "board"))], (x - 0.09, y - 0.08, z), (x + 0.09, y + 0.08, z + random.uniform(0.1, 0.17)), 0.008),
    "crock": lambda M, x, y, z: honey(M, (x, y, z), 0.095, 0.2),
    "cloth": lambda M, x, y, z: [folded(M, (x, y, z + 0.072 * k), random.choice(("cloth_red", "cloth_blue", "cloth_green", "cloth_grey", "cloth_ochre", "cloth_white")), 0.2, 0.26) for k in range(random.randint(2, 3))],
    "bolt": lambda M, x, y, z: [bolt(M, (x + dx, y, z + dz), random.choice(("cloth_red", "cloth_blue", "cloth_green", "cloth_grey", "cloth_ochre", "cloth_white")), 0.3, 0.05, "y") for dx, dz in ((-0.052, 0), (0.052, 0), (0, 0.088))],
    "cheese": lambda M, x, y, z: [cheese(M, (x, y, z + 0.085 * k), 0.1, 0.08) for k in range(2)],
    "bread": lambda M, x, y, z: loaf(M, (x, y, z), 0.115),
    "candles": lambda M, x, y, z: [log((x - 0.06 + 0.024 * k, y - 0.11, z + 0.012 + 0.022 * r), (x - 0.06 + 0.024 * k, y + 0.1, z + 0.012 + 0.022 * r), 0.011, M["tallow"]) for r in range(3) for k in range(5)],
    "wax": lambda M, x, y, z: [lathe([(0.001, 0), (0.085, 0), (0.095, 0.05), (0.085, 0.055), (0.001, 0.05)], (x, y, z + 0.055 * k), M["wax"], wobble=0.03) for k in range(3)],
    "basket": lambda M, x, y, z: basket(M, (x, y, z), 0.11, 0.14),
}


def honey(M, at, r=0.12, h=0.25):
    """A honey crock, a cloth tied over its mouth."""
    pot(at, r, h, M["clay"])
    x, y, z = at
    lathe([(0.78 * r, 0.93 * h), (0.76 * r, 1.0 * h), (0.6 * r, 1.05 * h), (0.001, 1.07 * h)], at, M["cloth_white"], wobble=0.03)
    lathe([(0.98 * r, 0.86 * h), (0.82 * r, 0.92 * h), (0.76 * r, 0.96 * h)], at, M["cloth_white"], wobble=0.12)


def basket(M, at, r=0.16, h=0.18, fill=None, mat="straw"):
    lathe([(0.001, 0), (0.75 * r, 0), (0.95 * r, 0.5 * h), (r, h), (0.92 * r, h), (0.86 * r, 0.5 * h), (0.001, 0.12 * h)], at, M[mat], wobble=0.04)
    for k in range(5):
        u = 0.1 + 0.2 * k
        ring((at[0], at[1], at[2] + h * u), r * (0.76 + 0.25 * u), 0.012, M[mat])
    if fill:
        lathe([(0.9 * r, 0.75 * h), (0.6 * r, 0.98 * h), (0.001, 1.05 * h)], at, M[fill], wobble=0.12)


def wares(M, x0, x1, y, z, kinds, step=0.24, miss=0.08):
    """A shelf's row of things of these kinds."""
    n = max(1, int((x1 - x0) / step))
    last = None
    for i in range(n):
        if random.random() < miss:
            continue
        kind = random.choice([k for k in kinds if k != last] or kinds)
        last = kind
        WARES[kind](M, x0 + (x1 - x0) * (i + 0.5) / n + random.uniform(-0.01, 0.01), y, z)


# ---------------------------------------------------------------- hung things


def pegs(M, x0, x1, y, z, n, mat="beam"):
    """A rail with pegs on a wall whose face is at y; gives the pegs' x."""
    block(M[mat], (x0, y - 0.03, z - 0.05), (x1, y, z + 0.05), 0.006)
    xs = [x0 + (x1 - x0) * (i + 0.5) / n for i in range(n)]
    for x in xs:
        beam((x, y - 0.02, z), (x, y - 0.13, z + 0.035), 0.022, 0.022, M[mat], bevel=0.005)
    return xs


def cloak(M, at, mat, w=0.46, h=1.15, depth=0.1, hem=None):
    """A cloak hung by its neck: gathered at the peg, folds falling."""
    x, y, z = at
    ph = random.uniform(0, 6)

    def fold(u, v):
        half = w * (0.07 + 0.17 * min(1.0, v * 7) ** 0.5 + 0.34 * v)
        a = (u - 0.5) * 2
        wave = a * 7 + 2.2 * noise.noise(V((a * 1.7, ph, 0))) + ph
        f = depth * (0.12 + 0.55 * v) * math.sin(wave) * 0.6
        return V((x + a * half, y - depth * (0.35 + 0.4 * v) * (1 - 0.7 * a * a) + f, z - h * v * (1 - 0.03 * a * a) - 0.10 * abs(a) ** 1.5 * (1 - v)))

    surface(fold, 90, 24, M[mat], 0.007)
    if hem:
        surface(lambda u, v: fold(u, 0.94 + 0.06 * v) - V((0, 0.007, 0)), 90, 2, M[hem], 0.004)


def pelt(M, at, mat, size=1.0, hairs=2600, belly=None, turn=0.0):
    """A skin hung by its neck, its fur to the room."""
    out = [(0.0, 0.0), (0.09, -0.02), (0.13, -0.10), (0.33, -0.10), (0.36, -0.19), (0.19, -0.27), (0.21, -0.5), (0.23, -0.66), (0.37, -0.80), (0.33, -0.89), (0.14, -0.86), (0.06, -0.92), (0.075, -1.12), (0.0, -1.32)]
    pts = [(u * size, v * size) for u, v in out] + [(-u * size, v * size) for u, v in out[-2:0:-1]]
    with placed(at, turn):
        flat(pts, (0, 0, 0), 1.0, M[mat], 0.012)
        lines = []

        def inside(u, v):
            c = False
            for (x0, y0), (x1, y1) in zip(pts, pts[1:] + pts[:1]):
                if (y0 > v) != (y1 > v) and u < (x1 - x0) * (v - y0) / (y1 - y0) + x0:
                    c = not c
            return c

        while len(lines) < hairs:
            u, v = random.uniform(-0.38, 0.38) * size, random.uniform(-1.32, 0) * size
            if inside(u, v):
                p = V((u, -0.012, v))
                lines.append((p, p + V((random.gauss(u * 0.12, 0.012), random.uniform(-0.03, -0.008), random.uniform(-0.075, -0.03))) * (0.6 + 0.4 * size)))
        strands("hair", lines, M[belly or mat], 0.0021 * (0.7 + 0.5 * size))


def fur_throw(M, corners, mat="fur_brown", hairs=5000, hang=0.0, length=0.05):
    """A hide over a seat or a bench: a cloth between four corners, its hair on it."""
    ob = draped("hide", corners, M[mat], folds=0.03, hang=hang, k=30)
    me, m = ob.data, ob.matrix_basis
    lines = []
    polys = list(me.polygons)
    for _ in range(hairs):
        f = random.choice(polys)
        a, b, c = (me.vertices[i].co for i in f.vertices[:3])
        p = m @ (a + (b - a) * random.random() + (c - b) * random.random())
        nor = (m.to_3x3() @ f.normal).normalized()
        if nor.z < 0 and abs(nor.z) > 0.3:
            nor = -nor
        lines.append((p, p + nor * length * 0.5 + V((random.gauss(0, 0.4), random.gauss(-0.25, 0.4), random.gauss(-0.1, 0.25))) * length))
    strands("hair", lines, M[mat], 0.0022)


def harness(M, at, size=1.0):
    """A horse's collar with its straps, on a peg."""
    x, y, z = at
    pts = [(0.0, 0.0), (0.15, -0.10), (0.20, -0.34), (0.11, -0.56), (0.0, -0.64), (-0.11, -0.56), (-0.20, -0.34), (-0.15, -0.10), (0.0, 0.0)]
    rope([(x + u * size, y - 0.05, z + v * size) for u, v in pts], 0.036 * size, M["leather"])
    rope([(x + u * size * 0.86, y - 0.08, z + v * size * 0.97 - 0.01) for u, v in pts], 0.009 * size, M["leather_dark"])
    for s in (-1, 1):
        rope([(x + s * 0.05, y - 0.04, z), (x + s * 0.23, y - 0.05, z - 0.4 * size), (x + s * 0.17, y - 0.06, z - 0.85 * size), (x + s * 0.02, y - 0.05, z - 0.95 * size)], 0.011, M["leather_dark"])
        ring((x + s * 0.2 * size, y - 0.1, z - 0.36 * size), 0.03, 0.006, M["brass"], (0, 1, 0))


def bridle(M, at):
    x, y, z = at
    rope([(x, y - 0.03, z), (x - 0.12, y - 0.04, z - 0.18), (x - 0.09, y - 0.05, z - 0.48), (x, y - 0.05, z - 0.55), (x + 0.09, y - 0.05, z - 0.48), (x + 0.12, y - 0.04, z - 0.18), (x, y - 0.03, z)], 0.010, M["leather_dark"])
    for s in (-1, 1):
        ring((x + s * 0.1, y - 0.055, z - 0.45), 0.034, 0.006, M["iron"], (0, 1, 0))
    rope([(x - 0.1, y - 0.05, z - 0.45), (x, y - 0.06, z - 0.43), (x + 0.1, y - 0.05, z - 0.45)], 0.007, M["iron"])
    rope([(x - 0.1, y - 0.04, z - 0.47), (x - 0.14, y - 0.05, z - 0.85), (x + 0.02, y - 0.05, z - 1.05), (x + 0.15, y - 0.05, z - 0.8), (x + 0.1, y - 0.04, z - 0.47)], 0.008, M["leather"])


def whisk(M, at, length=0.62, spread=0.15, leaf="leaf", leaves=420, turn=None):
    """A bath whisk of leafy twigs, hung by its handle."""
    at = V(at)
    lines, green = [], []
    for _ in range(40):
        a, q = random.uniform(0, 6.3), math.sqrt(random.random())
        out = V((math.cos(a), math.sin(a) * 0.5, 0)) * q
        tip = at + out * spread - UP * length * random.uniform(0.85, 1.0)
        lines.append((at + out * 0.02, at - UP * 0.17 + out * 0.026))
        lines.append((at - UP * 0.17 + out * 0.026, tip))
        for _ in range(leaves // 40):
            t = random.uniform(0.12, 1.0)
            p = (at - UP * 0.17 + out * 0.026).lerp(tip, t) + V((random.gauss(0, 0.018), random.gauss(-0.01, 0.014), random.gauss(0, 0.02)))
            green.append(p)
    strands("twigs", lines, M["herb_dry"], 0.003)
    v, f = [], []
    for p in green:
        d = V((random.gauss(0, 0.5), random.gauss(0, 0.5), -1)).normalized() * random.uniform(0.045, 0.07)
        side = d.cross(V((random.gauss(0, 0.6), -1, random.gauss(0, 0.6)))).normalized() * 0.022
        k = len(v)
        v += [p, p + d * 0.45 + side, p + d, p + d * 0.45 - side]
        f.append([k, k + 1, k + 2, k + 3])
    mesh("leaves", v, f, M[leaf], smooth=False)
    lathe([(0.030, -0.1), (0.034, -0.08), (0.030, -0.06)], at, M["flax"])


def fern_on(M, x0, x1, y0, y1, z, count=160, mat="fern"):
    """Fronds strewn over a bench or a floor."""
    v, f = [], []
    for _ in range(count):
        p, a = V((random.uniform(x0, x1), random.uniform(y0, y1), z + random.uniform(0.004, 0.03))), random.uniform(0, 6.3)
        d, s = V((math.cos(a), math.sin(a), random.uniform(-0.02, 0.05))), V((-math.sin(a), math.cos(a), 0))
        ln = random.uniform(0.16, 0.3)
        for i in range(9):
            t = i / 9
            w = 0.075 * math.sin(math.pi * (0.15 + 0.85 * t)) ** 0.8 * (1.15 - t)
            for sg in (-1, 1):
                k = len(v)
                q = p + d * ln * t + UP * 0.02 * math.sin(3 * t)
                v += [q, q + d * 0.016 + s * sg * w * 0.5, q + s * sg * w + d * 0.022, q - d * 0.010 + s * sg * w * 0.5]
                f.append([k, k + 1, k + 2, k + 3])
    mesh("fern", v, f, M[mat], smooth=False)


# ---------------------------------------------------------------- arms


def sword(M, at, length=0.95, turn=0.0, tilt=None, mat="steel", grip="leather_dark", hilt="iron", wooden=False):
    """Point down, its guard at `at`, its flat to the camera."""
    blade = M["pale"] if wooden else M[mat]
    b, w = length * 0.8, 0.027 if not wooden else 0.03
    with placed(at, turn, tilt):
        v = [(-w, 0, 0), (0, -0.007, 0), (w, 0, 0), (0, 0.007, 0), (-w * 0.7, 0, -b * 0.88), (0, -0.005, -b * 0.88), (w * 0.7, 0, -b * 0.88), (0, 0.005, -b * 0.88), (0, 0, -b)]
        mesh("blade", v, [[0, 4, 5, 1], [1, 5, 6, 2], [2, 6, 7, 3], [3, 7, 4, 0], [4, 8, 5], [5, 8, 6], [6, 8, 7], [7, 8, 4], [0, 1, 2, 3]], blade, smooth=False)
        beam((-0.105, 0, 0.008), (0.105, 0, 0.008), 0.022, 0.024, blade if wooden else M[hilt], bevel=0.006)
        log((0, 0, 0.02), (0, 0, length * 0.17), 0.014, blade if wooden else M[grip])
        ball((0, 0, length * 0.17 + 0.02), (0.027, 0.014, 0.027), blade if wooden else M[hilt], 16)


def spear(M, foot, tip, r=0.014, mat="pale", head=0.3, pennon=None):
    foot, tip = V(foot), V(tip)
    d = (tip - foot).normalized()
    neck = tip - d * head
    log(foot, neck, r, M[mat])
    q = d.to_track_quat("Z", "Y").to_matrix()
    h = head
    lathe([(0.016, -0.03), (0.014, 0.08)], neck, M["iron"], k=12, tilt=q)
    side, thin = q @ V((1, 0, 0)), q @ V((0, 1, 0))
    p = [neck + d * 0.05, neck + d * h * 0.42 + side * 0.034, tip, neck + d * h * 0.42 - side * 0.034, neck + d * h * 0.4 + thin * 0.009, neck + d * h * 0.4 - thin * 0.009]
    mesh("head", p, [[0, 1, 4], [1, 2, 4], [2, 3, 4], [3, 0, 4], [1, 0, 5], [2, 1, 5], [3, 2, 5], [0, 3, 5]], M["steel"], smooth=False)


def axe(M, at, length=0.62, turn=0.0, tilt=None, big=1.0, haft="board"):
    """Its head up at `at`, the haft down."""
    with placed(at, turn, tilt):
        beam((0, 0, 0.05), (0, 0, -length), 0.024, 0.034, M[haft], bevel=0.008)
        flat([(0.03, 0.045), (-0.03, 0.045), (-0.10, 0.05), (-0.165, 0.10), (-0.185, -0.02), (-0.165, -0.13), (-0.10, -0.045), (-0.03, -0.035), (0.03, -0.035)], (0, 0.012, 0), big, M["steel"], 0.024)


def round_shield(M, at, r=0.34, col="red", sign=None, turn=0.0, tilt=None, sign_mat="ochre"):
    """A round shield seen from its front: a painted board, a rim, a boss."""
    with placed(at, turn, tilt):
        ob = lathe([(0.001, 0.05), (0.5 * r, 0.043), (0.97 * r, 0.0), (0.97 * r, -0.012), (0.001, 0.03)], (0, 0, 0), M[col], tilt=lean(90))
        ob.name = "shield"
        ring((0, 0, 0), r * 0.97, 0.013, M["iron"], (0, 1, 0))
        lathe([(0.24 * r, 0.05), (0.22 * r, 0.075), (0.12 * r, 0.115), (0.001, 0.125)], (0, 0, 0), M["steel"], tilt=lean(90))
        if sign == "rays":
            for k in range(8):
                a = math.pi / 4 * k
                flat([(0.25 * math.cos(a - 0.3), 0.25 * math.sin(a - 0.3)), (0.92 * math.cos(a), 0.92 * math.sin(a)), (0.25 * math.cos(a + 0.3), 0.25 * math.sin(a + 0.3))], (0, -0.036, 0), r, M[sign_mat], 0.014)
        elif sign == "half":
            for a in (0, math.pi):
                pts = [(0, 0)] + [(0.9 * math.cos(a + math.pi / 2 * k / 10), 0.9 * math.sin(a + math.pi / 2 * k / 10)) for k in range(11)]
                flat(pts, (0, -0.03, 0), r, M[sign_mat], 0.018)
        elif sign == "spears":
            for s in (-1, 1):
                flat(stroke([(-0.6 * s, -0.62), (0.62 * s, 0.6)], 0.07), (0, -0.036, 0), r, M[sign_mat], 0.014)
                flat([(0.70 * s, 0.70), (0.42 * s, 0.56), (0.55 * s, 0.42)], (0, -0.038, 0), r, M[sign_mat], 0.016)


HEATER = [(-0.5, 0.55), (0.0, 0.6), (0.5, 0.55), (0.5, 0.1), (0.42, -0.2), (0.25, -0.48), (0.0, -0.7), (-0.25, -0.48), (-0.42, -0.2), (-0.5, 0.1)]


def order_mark(M, at, size, mat="ink", thick=0.012):
    """The Order's mark: an upright cross, its foot longer, in a ring."""
    x, y, z = at
    ring_flat = [(math.cos(2 * math.pi * k / 48), math.sin(2 * math.pi * k / 48)) for k in range(48)]
    v = [(x + u * size * r, yy, z + w * size * r) for yy in (y - thick, y) for r in (1.0, 0.84) for u, w in ring_flat]
    f = []
    for k in range(48):
        j = (k + 1) % 48
        f += [[k, 48 + k, 48 + j, j], [96 + k, 96 + j, 144 + j, 144 + k], [k, j, 96 + j, 96 + k], [48 + k, 144 + k, 144 + j, 48 + j]]
    mesh("mark", v, f, M[mat], smooth=False)
    w = 0.085
    flat([(-w, 0.84), (w, 0.84), (w, 0.30 + w), (0.52, 0.30 + w), (0.52, 0.30 - w), (w, 0.30 - w), (w, -0.84), (-w, -0.84), (-w, 0.30 - w), (-0.52, 0.30 - w), (-0.52, 0.30 + w), (-w, 0.30 + w)], (x, y, z), size, M[mat], thick)


def heater(M, at, size=0.62, field="chalk", mark="ink", tilt=None, turn=0.0):
    with placed(at, turn, tilt):
        flat([(u * 1.05, v * 1.04) for u, v in HEATER], (0, 0.004, 0), size, M["leather_dark"], 0.02)
        flat(HEATER, (0, -0.008, 0), size, M[field], 0.016)
        if mark:
            order_mark(M, (0, -0.024, size * 0.08), size * 0.33, mark, 0.008)


def long_shield(M, at, size=0.5, col="red", tilt=None, turn=0.0):
    """The Slavic almond shield."""
    pts = [(0.42 * math.cos(a), 0.3 + 0.42 * math.sin(a)) for a in (math.pi * k / 14 for k in range(15))] + [(-0.36, 0.0), (-0.2, -0.55), (0, -1.0), (0.2, -0.55), (0.36, 0.0)]
    with placed(at, turn, tilt):
        flat([(u * 1.07, v * 1.04) for u, v in pts], (0, 0.004, 0), size, M["iron"], 0.02)
        flat(pts, (0, -0.008, 0), size, M[col], 0.016)
        flat(disc(0.16, 20, 0, 0.25), (0, -0.024, 0), size, M["ochre"], 0.01)
        for k in range(8):
            a = math.pi / 4 * k
            flat(stroke([(0.2 * math.cos(a), 0.25 + 0.2 * math.sin(a)), (0.31 * math.cos(a), 0.25 + 0.31 * math.sin(a))], 0.05), (0, -0.024, 0), size, M["ochre"], 0.008)


def helm(M, at, r=0.13, kind="cone", mat="steel"):
    """cone: the pointed one with a nose bar; kettle: with a brim; pot: the great helm."""
    if kind == "kettle":
        lathe([(1.45 * r, 0.0), (1.5 * r, 0.005), (1.0 * r, 0.055), (0.98 * r, 0.12), (0.8 * r, 0.2), (0.4 * r, 0.245), (0.001, 0.255), (0.001, 0.25), (0.75 * r, 0.19), (0.93 * r, 0.05)], at, M[mat])
        return
    if kind == "pot":
        lathe([(0.98 * r, 0.0), (1.02 * r, 0.12), (1.0 * r, 0.24), (0.8 * r, 0.285), (0.001, 0.30), (0.001, 0.29), (0.9 * r, 0.22), (0.92 * r, 0.0)], at, M[mat])
        x, y, z = at
        flat([(-0.75, 0.0), (-0.1, -0.05), (-0.1, 0.09), (-0.75, 0.13)], (x, y - 0.98 * r, z + 0.16), r, M["black"], 0.012)
        flat([(0.75, 0.0), (0.1, -0.05), (0.1, 0.09), (0.75, 0.13)], (x, y - 0.98 * r, z + 0.16), r, M["black"], 0.012)
        block(M["brass"], (x - 0.012, y - 1.12 * r, z), (x + 0.012, y - 0.99 * r, z + 0.25), 0.003)
        return
    lathe([(1.0 * r, 0.0), (1.02 * r, 0.03), (0.97 * r, 0.09), (0.72 * r, 0.17), (0.3 * r, 0.26), (0.06 * r, 0.33), (0.001, 0.37), (0.001, 0.35), (0.68 * r, 0.15), (0.93 * r, 0.0)], at, M[mat])
    lathe([(1.04 * r, 0.0), (1.06 * r, 0.015), (1.04 * r, 0.03)], at, M["brass"])
    x, y, z = at
    block(M["brass"], (x - 0.012, y - 1.08 * r, z - 0.075), (x + 0.012, y - 1.02 * r, z + 0.03), 0.004)


def mail_stand(M, at, kind="mail", turn=0.0):
    """A coat on a wooden stand: a body with short sleeves, of mail, plates or leather."""
    mat = {"mail": "mail", "plate": "steel", "leather": "leather"}[kind]
    with placed(at, turn):
        block(M["beam"], (-0.03, -0.03, 0), (0.03, 0.03, 1.55), 0.006)
        block(M["beam"], (-0.28, -0.04, 0), (0.28, 0.04, 0.05), 0.006)
        block(M["beam"], (-0.04, -0.28, 0), (0.04, 0.28, 0.05), 0.006)
        ob = lathe([(0.30, 0.62), (0.285, 0.80), (0.235, 0.98), (0.235, 1.05), (0.275, 1.22), (0.285, 1.33), (0.20, 1.43), (0.10, 1.48), (0.085, 1.48)], (0, 0, 0), M[mat], wobble=0.03 if kind == "mail" else 0.0)
        ob.matrix_basis = Matrix.Diagonal((1, 0.68, 1, 1))
        for s in (-1, 1):
            lathe([(0.075, 0.0), (0.085, 0.1), (0.095, 0.24), (0.06, 0.32), (0.001, 0.34)], (s * 0.335, 0, 1.08), M[mat], tilt=lean(s * -16, "Y"))
        belt = lathe([(0.243, 0.99), (0.252, 1.01), (0.243, 1.035)], (0, 0, 0), M["leather_dark"])
        belt.matrix_basis = Matrix.Diagonal((1, 0.7, 1, 1))
        if kind == "plate":
            for z, r in ((0.68, 0.303), (0.76, 0.297), (0.84, 0.282), (0.92, 0.262)):
                b = lathe([(r, z - 0.006), (r + 0.007, z), (r, z + 0.006)], (0, 0, 0), M["iron"])
                b.matrix_basis = Matrix.Diagonal((1, 0.69, 1, 1))


def mail():
    n = Nodes("mail")
    at = n.coord((1, 1, 1), jitter=False)
    v = n.add("TexVoronoi", {"Vector": at, "Scale": 62.0}, feature="F1").outputs[0]
    hole = n.grey(v, (0.15, 1.0), (0.45, 0.0))
    mat = n.finish(n.mix(hole, (0.42, 0.43, 0.45), (0.035, 0.035, 0.038)), 0.35, (hole, -0.004))
    n.bsdf.inputs["Metallic"].default_value = 0.8
    return mat


MATERIALS["mail"] = mail


# ---------------------------------------------------------------- fires and stoves


def coals(M, x, y, z, r, count=90, flames=5, high=0.22, lit=0.65):
    lathe([(r * 1.1, -0.02), (r * 0.7, 0.03), (0.001, 0.055)], (x, y, z), M["clay_dark"], wobble=0.12)
    for _ in range(count):
        a, q = random.uniform(0, 6.3), r * math.sqrt(random.random())
        s = random.uniform(0.014, 0.036)
        stone((x + q * math.cos(a), y + q * math.sin(a), z + 0.06 * (1 - (q / r) ** 2) + 0.012), (s, s, s * 0.8), M["ember"] if random.random() < lit else M["clay_dark"])
    for _ in range(flames):
        a, q = random.uniform(0, 6.3), r * 0.5 * math.sqrt(random.random())
        flame((x + q * math.cos(a), y + q * math.sin(a), z + 0.05), high * random.uniform(0.6, 1.2), random.uniform(0.03, 0.055), M["flame"], (random.uniform(-0.03, 0.03), 0))


def forge(M, x, y, w=1.3, d=0.95, top=0.82, wall="stone", hood="clay", ceiling=2.5, rubble=False, power=80):
    """A raised hearth, its middle at (x, y): an arch below for the coal, a bed of embers, a hood on brackets above."""
    if rubble:
        for ring_z in range(4):
            for s, a, b in (("f", x - w / 2, x + w / 2), ("l", y - d / 2, y + d / 2), ("r", y - d / 2, y + d / 2)):
                n = round((b - a) / 0.24)
                for i in range(n + 1):
                    u = a + (b - a) * (i + 0.5 * (ring_z % 2)) / n
                    if u > b + 0.03:
                        continue
                    p = (u, y - d / 2) if s == "f" else ((x - w / 2 if s == "l" else x + w / 2), u)
                    k = random.uniform(0.9, 1.15)
                    stone((*p, 0.1 + top * ring_z / 4.2), (0.145 * k, 0.12 * k, 0.115 * k), M[random.choice(("stone", "stone", "stone_red"))])
        solid(M["clay_dark"], (x - w / 2, y - d / 2, 0), (x + w / 2, y + d / 2, top - 0.02))
    else:
        body = solid(M[wall], (x - w / 2, y - d / 2, 0), (x + w / 2, y + d / 2, top))
        cut(body, flat(arched(w * 0.42, top * 0.62), (x, y, 0.06), 1.0, M[wall], d))
        for i in range(6):
            stone((x - 0.15 + 0.06 * i, y - d * 0.15, 0.1), (0.07, 0.07, 0.05), M["clay_dark"])
    solid(M[wall], (x - w / 2 - 0.03, y - d / 2 - 0.03, top), (x + w / 2 + 0.03, y - d / 2 + 0.1, top + 0.07))
    coals(M, x, y + 0.03, top + 0.01, min(w, d) * 0.36)
    if wall != "brick":  # the logs behind it daubed with clay
        solid(M["clay" if wall == "white" else wall], (x - w / 2 - 0.05, y + d / 2 - 0.02, top - 0.05), (x + w / 2 + 0.05, y + d / 2 + 0.05, top + 1.0))
    # the hood: a pyramid cut off, on two posts, its flue to the roof
    z0, z1 = top + 0.95, top + 1.55
    a, b = w / 2 + 0.05, 0.2
    ring0 = [(x - a, y - d / 2, z0), (x + a, y - d / 2, z0), (x + a, y + d / 2, z0), (x - a, y + d / 2, z0)]
    ring1 = [(x - b, y + d / 2 - 0.45, z1), (x + b, y + d / 2 - 0.45, z1), (x + b, y + d / 2, z1), (x - b, y + d / 2, z1)]
    ob = mesh("hood", ring0 + ring1, [[0, 1, 5, 4], [1, 2, 6, 5], [2, 3, 7, 6], [3, 0, 4, 7]], M[hood], smooth=False)
    m = ob.modifiers.new("thick", "SOLIDIFY")
    m.thickness = 0.06
    solid(M[hood], (x - b, y + d / 2 - 0.45, z1), (x + b, y + d / 2, ceiling + 1.2))
    block(M["beam"], (x - a - 0.05, y - d / 2 - 0.05, z0 - 0.07), (x + a + 0.05, y - d / 2 + 0.06, z0 + 0.05), 0.012)
    for s in (-1, 1):
        block(M["beam"], (x + s * a - 0.05, y - d / 2 - 0.04, top), (x + s * a + 0.05, y - d / 2 + 0.05, z0), 0.01)
    fire_light((x, y - 0.05, top + 0.28), power, 0.12)
    fire_light((x - 0.1, y - d / 2 - 0.35, top + 0.35), power * 0.35, 0.2)


def bellows(M, at, turn=0.0, size=1.0):
    """The smith's great bellows on a frame, the nozzle towards +x."""
    with placed(at, turn, None, size):
        pts = [(-0.55, 0.0), (-0.5, 0.22), (-0.25, 0.30), (0.1, 0.24), (0.42, 0.07), (0.42, -0.07), (0.1, -0.24), (-0.25, -0.30), (-0.5, -0.22)]
        for z, tilt in ((0.0, 0), (0.17, 7), (0.34, 14)):
            with placed((0.42, 0, z * 0.35), 0, lean(tilt, "Y")):
                flat(pts, (-0.42, 0, 0), 1.0, M["board"], 0.03, (1, 0, 0), (0, 1, 0))
        for lay in range(6):
            t = (lay + 0.5) / 6
            with placed((0.42, 0, 0.02 + 0.10 * t), 0, lean(14 * t, "Y")):
                k = 0.93 if lay % 2 else 1.0
                flat([((u - 0.42) * k, v * k) for u, v in pts], (0, 0, 0), 1.0, M["leather"], 0.045, (1, 0, 0), (0, 1, 0))
        lathe([(0.05, 0), (0.028, 0.2), (0.022, 0.38), (0.015, 0.38), (0.015, 0.0)], (0.4, 0, 0.05), M["iron"], tilt=lean(90, "Y"))
        for sx in (-0.4, 0.2):
            for sy in (-0.2, 0.2):
                block(M["beam"], (sx - 0.035, sy - 0.035, -0.75), (sx + 0.035, sy + 0.035, 0.0), 0.006)


def anvil(M, at, turn=0.0, size=1.0, stump=True):
    """On an oak stump."""
    with placed(at, turn, None, size):
        if stump:
            log((0, 0, 0), (0, 0, 0.5), 0.23, M["log"])
            ring((0, 0, 0.42), 0.235, 0.012, M["iron"])
        z = 0.5 if stump else 0.0
        lathe([(0.15, 0), (0.14, 0.03), (0.08, 0.09), (0.08, 0.13), (0.12, 0.17)], (0, 0, z), M["iron"], k=4)
        block(M["steel"], (-0.18, -0.065, z + 0.16), (0.2, 0.065, z + 0.27), 0.012, 0.001)
        lathe([(0.058, 0), (0.045, 0.1), (0.02, 0.2), (0.001, 0.24)], (-0.17, 0, z + 0.215), M["steel"], tilt=lean(-90, "Y"))


def hammer(M, at, turn=0.0, tilt=None, size=1.0):
    with placed(at, turn, tilt, size):
        beam((0, 0, 0), (0.34, 0, 0), 0.026, 0.026, M["pale"], bevel=0.007)
        beam((0, -0.075, 0), (0, 0.075, 0), 0.05, 0.05, M["iron"], bevel=0.008)


def tongs(M, x, y, z, length=0.55):
    for s in (-1, 1):
        rope([(x - s * 0.045, y, z), (x - s * 0.025, y, z - length * 0.3), (x, y - 0.004 * s, z - length * 0.68), (x + s * 0.035, y, z - length * 0.82), (x + s * 0.006, y, z - length)], 0.009, M["iron"])


def hung_tools(M, xs, y, z):
    """Hammers and tongs from pegs on a wall."""
    for i, x in enumerate(xs):
        if i % 2:
            tongs(M, x, y - 0.07, z, random.uniform(0.48, 0.62))
        else:
            hammer(M, (x, y - 0.07, z - 0.02), 90, lean(90, "Y"), random.uniform(0.9, 1.2))


def pech(M, x0, x1, y0, y1, top=1.75, chimney=2.6, fire=True, paint=True, pots=True, open_x=None, body="white", power=55):
    """The Slavic whitewashed stove: a wide body, the arch of its mouth towards the camera, a ledge, niches, painted flowers."""
    x = open_x if open_x is not None else (x0 + x1) / 2
    w = x1 - x0
    b = solid(M[body], (x0, y0, 0.0), (x1, y1, top))
    m = b.modifiers.new("soft", "BEVEL")
    m.width, m.segments = 0.045, 3
    mouth = flat(arched(0.66, 0.56), (x, y0 + 0.72, 0.92), 1.0, M["brick_dark"], 0.95)
    under = flat(arched(0.56, 0.5), (x, y0 + 0.6, 0.12), 1.0, M["brick_dark"], 0.9)
    niches = [solid(M["brick_dark"], (nx - 0.1, y0 - 0.1, nz), (nx + 0.1, y0 + 0.16, nz + 0.15)) for nx, nz in ((x - w * 0.36, 1.12), (x - w * 0.36, 0.75)) if nx - 0.12 > x0]
    cut(b, mouth, under, *niches)
    s = solid(M["brick_dark"], (x - 0.33, y0 + 0.7, 0.92), (x + 0.33, y0 + 0.74, 1.5))
    s.name = "soot"
    solid(M[body], (x0 - 0.05, y0 - 0.16, 0.83), (x1 + 0.05, y0 + 0.03, 0.91)).modifiers.new("soft", "BEVEL").width = 0.02  # the ledge
    solid(M[body], (x0 - 0.05, y0 - 0.05, top - 0.09), (x1 + 0.05, y1, top)).modifiers.new("soft", "BEVEL").width = 0.025
    solid(M[body], (x - 0.38, y0 + 0.05, top), (x + 0.38, y0 + 0.72, chimney)).modifiers.new("soft", "BEVEL").width = 0.03
    if fire:
        coals(M, x, y0 + 0.36, 0.925, 0.2, 60, 5, 0.17)
        fire_light((x, y0 + 0.22, 1.14), power * 0.35, 0.08)
        fire_light((x, y0 - 0.45, 1.15), power, 0.2)
    if pots:
        pot((x - 0.44, y0 - 0.06, 0.91), 0.085, 0.17, M["clay_dark"])
        pot((x + 0.45, y0 - 0.06, 0.91), 0.075, 0.15, M["clay"])
    if paint:
        y = y0 - 0.002
        frame = stroke([(0.40 * math.cos(math.pi * k / 16), 0.30 + 0.38 * math.sin(math.pi * k / 16)) for k in range(17)], 0.035)
        flat(frame, (x, y, 0.88), 1.0, M["red"], 0.006)
        for s in (-1, 1):
            fx = x + s * min(0.62, w / 2 - 0.16)
            if x0 + 0.12 < fx < x1 - 0.12:
                flower_painted(M, (fx, y, 1.22 if s > 0 or fx - 0.2 < x0 else 1.42), 0.13)
        n = int(w / 0.14)
        for k in range(n):
            u = x0 + w * (k + 0.5) / n
            flat([(-0.045, 0), (0, 0.045), (0.045, 0), (0, -0.045)], (u, y0 - 0.052, top - 0.045), 0.7, M["blue" if k % 2 else "red"], 0.005)
        for k in range(n):
            u = x0 + w * (k + 0.5) / n
            flat(disc(0.017, 10), (u, y, 0.75), 1.0, M["blue"], 0.005)


def flower_painted(M, at, r, petals=8, col="red", heart="ochre", stem=True):
    """A folk flower, flat on a wall."""
    x, y, z = at
    for k in range(petals):
        a = 2 * math.pi * k / petals
        flat(disc(0.24, 12, 0.62 * math.cos(a), 0.62 * math.sin(a)), at, r, M[col], 0.005)
    flat(disc(0.32, 16), (x, y - 0.002, z), r, M[heart], 0.006)
    if stem:
        flat(stroke([(0, -0.85), (0.06, -1.5), (0, -2.2)], 0.09), at, r, M["green"], 0.004)
        for s in (-1, 1):
            flat([(0, -1.75), (s * 0.35, -1.35), (s * 0.72, -1.2), (s * 0.5, -1.6)], at, r, M["green"], 0.004)


def tile_stove(M, x0, x1, y0, y1, top=2.1, tile=0.2, a="glaze_green", b="glaze_white", mouth=True, power=40):
    """A stove of glazed tiles with raised flowers, a cornice, a little fire door."""
    solid(M["brick_dark"], (x0 + 0.02, y0 + 0.02, 0), (x1 - 0.02, y1, top - 0.02))
    nx, nz = round((x1 - x0) / tile), round((top - 0.32) / tile)
    ny = round((y1 - y0) / tile)
    w, h = (x1 - x0) / nx, (top - 0.32) / nz
    mx = nx // 2
    for i in range(nx):
        for k in range(nz):
            c = V((x0 + w * (i + 0.5), y0, 0.2 + h * (k + 0.5)))
            if mouth and k in (1, 2) and i in (mx - 1, mx):
                continue
            mat, sign = (a, b) if (i + k) % 2 else (b, "glaze_blue" if a != "glaze_blue" else a)
            block(M[mat], c - V((w / 2 - 0.003, 0.012, h / 2 - 0.003)), c + V((w / 2 - 0.003, 0.02, h / 2 - 0.003)), 0.007, 0.0)
            for q in range(4):
                t = math.pi / 2 * q + math.pi / 4
                flat(disc(0.14, 10, 0.23 * math.cos(t), 0.23 * math.sin(t)), c - V((0, 0.012, 0)), w, M[sign], 0.007)
            flat(disc(0.10, 10), c - V((0, 0.012, 0)), w, M["ochre"], 0.010)
    for s, x in ((-1, x0), (1, x1)):
        for j in range(ny):
            for k in range(nz):
                y = y0 + (y1 - y0) * (j + 0.5) / ny
                z = 0.2 + h * (k + 0.5)
                block(M[a if (j + k) % 2 else b], (x - 0.012, y - (y1 - y0) / ny / 2 + 0.003, z - h / 2 + 0.003), (x + 0.012, y + (y1 - y0) / ny / 2 - 0.003, z + h / 2 - 0.003), 0.007, 0.0)
    for z0, z1, o in ((0, 0.2, 0.05), (top - 0.12, top - 0.06, 0.04), (top - 0.06, top, 0.08)):
        block(M[a], (x0 - o, y0 - o, z0), (x1 + o, y1, z1), 0.02, 0.0)
    if mouth:
        c, z = x0 + w * mx, 0.2 + h * 1.0
        solid(M["black"], (c - w, y0 + 0.005, z), (c + w, y0 + 0.04, z + 2 * h))
        coals(M, c, y0 + 0.02, z + 0.02, 0.1, 40, 4, 0.16)
        for sx in (-1, 1):
            block(M["iron"], (c + sx * w - 0.014, y0 - 0.03, z), (c + sx * w + 0.014, y0 + 0.01, z + 2 * h), 0.004)
        block(M["iron"], (c - w, y0 - 0.03, z + 2 * h - 0.02), (c + w, y0 + 0.01, z + 2 * h + 0.01), 0.004)
        block(M["iron"], (c - w, y0 - 0.14, z - 0.02), (c + w, y0 + 0.01, z + 0.01), 0.004)
        fire_light((c, y0 - 0.3, z + 0.25), power, 0.15)


def fireplace(M, x, y, w=1.7, d=0.7, open_w=1.05, open_h=0.95, top=2.5, wall="brick", mantel="frame", power=85, logs=True):
    """A brick fireplace against the back wall (its face at y), a mantel beam, the chimney breast to the ceiling."""
    b = solid(M[wall], (x - w / 2, y - d, 0), (x + w / 2, y + 0.1, 1.35))
    cut(b, solid(M[wall], (x - open_w / 2, y - d - 0.2, 0.16), (x + open_w / 2, y - 0.1, 0.16 + open_h)))
    solid(M["brick_dark"], (x - open_w / 2, y - 0.11, 0.16), (x + open_w / 2, y - 0.09, 0.16 + open_h))
    solid(M[wall], (x - w / 2 - 0.08, y - d - 0.3, 0), (x + w / 2 + 0.08, y - d, 0.09))
    block(M[mantel], (x - w / 2 - 0.08, y - d - 0.06, 1.24), (x + w / 2 + 0.08, y - d + 0.12, 1.42), 0.02)
    solid(M["lime"], (x - w / 2 + 0.12, y - d + 0.12, 1.35), (x + w / 2 - 0.12, y + 0.1, top + 0.1))
    fy = y - d * 0.55
    if logs:
        for s in (-1, 1):
            block(M["iron"], (x + s * 0.26 - 0.012, fy - 0.2, 0.17), (x + s * 0.26 + 0.012, fy + 0.18, 0.26), 0.003)
            block(M["iron"], (x + s * 0.26 - 0.015, fy - 0.22, 0.17), (x + s * 0.26 + 0.015, fy - 0.19, 0.42), 0.004)
        for dy, z in ((-0.1, 0.31), (0.07, 0.31), (-0.01, 0.40)):
            log((x - 0.38, fy + dy, z), (x + 0.36, fy + dy + 0.02, z + 0.01), 0.05, M["beam"])
    coals(M, x, fy, 0.19, 0.2, 60, 0)
    for _ in range(8):
        flame((x + random.uniform(-0.25, 0.25), fy + random.uniform(-0.08, 0.08), 0.36), random.uniform(0.2, 0.42), random.uniform(0.045, 0.08), M["flame"], (random.uniform(-0.04, 0.04), 0))
    fire_light((x, fy - 0.1, 0.62), power, 0.13)
    fire_light((x, y - d - 0.45, 0.72), power * 0.45, 0.2)


# ---------------------------------------------------------------- signs and holy things


SIGNS = {
    "fire": [[(0.5, 1.0), (0.22, 0.95), (0.06, 0.72), (0.08, 0.45), (0.2, 0.62), (0.27, 0.28), (0.4, 0.5), (0.52, 0.0), (0.64, 0.42), (0.75, 0.22), (0.82, 0.55), (0.93, 0.44), (0.94, 0.74), (0.78, 0.95)]],
    "water": [[(0.5, 0.0), (0.6, 0.18), (0.69, 0.36), (0.68, 0.5), (0.6, 0.59), (0.5, 0.62), (0.4, 0.59), (0.32, 0.5), (0.31, 0.36), (0.4, 0.18)]]
    + [stroke([(0.06 + 0.88 * k / 14, v + 0.045 * math.sin(4 * math.pi * k / 14)) for k in range(15)], 0.075) for v in (0.76, 0.93)],
    "earth": [[(0.02, 0.85), (0.35, 0.12), (0.53, 0.5), (0.68, 0.28), (0.98, 0.85), (0.72, 0.85), (0.6, 0.68), (0.42, 0.68), (0.3, 0.85)], [(0.38, 0.85), (0.45, 0.75), (0.57, 0.75), (0.64, 0.85), (0.6, 0.93), (0.42, 0.93)]],
    "body": [disc(0.105, 14, 0.5, 0.12), [(0.02, 0.06), (0.1, 0.04), (0.2, 0.2), (0.42, 0.27), (0.58, 0.27), (0.8, 0.2), (0.9, 0.04), (0.98, 0.06), (0.88, 0.28), (0.62, 0.42), (0.6, 0.6), (0.84, 0.95), (0.73, 0.98),
                                          (0.5, 0.68), (0.27, 0.98), (0.16, 0.95), (0.4, 0.6), (0.38, 0.42), (0.12, 0.28)]],
    "air": [stroke([(0.02, 0.36), (0.6, 0.36), (0.74, 0.3), (0.76, 0.17), (0.64, 0.1), (0.54, 0.18)], 0.09), stroke([(0.02, 0.54), (0.8, 0.54), (0.94, 0.46), (0.95, 0.32), (0.84, 0.27)], 0.09),
            stroke([(0.1, 0.72), (0.58, 0.72), (0.7, 0.8), (0.66, 0.92), (0.54, 0.92)], 0.09)],
    "spirit": [disc(0.2, 20, 0.5, 0.5)]
    + [[(0.5 + 0.24 * math.cos(a) - 0.032 * math.sin(a), 0.5 + 0.24 * math.sin(a) + 0.032 * math.cos(a)), (0.5 + 0.24 * math.cos(a) + 0.032 * math.sin(a), 0.5 + 0.24 * math.sin(a) - 0.032 * math.cos(a)),
        (0.5 + r * math.cos(a), 0.5 + r * math.sin(a))] for a, r in ((k * math.pi / 8, 0.37 if k % 2 else 0.5) for k in range(16))],
    "mind": [[(0.34, 1.0), (0.34, 0.78), (0.2, 0.62), (0.14, 0.42), (0.2, 0.2), (0.36, 0.06), (0.56, 0.03), (0.73, 0.1), (0.81, 0.24), (0.82, 0.38), (0.92, 0.53), (0.83, 0.57), (0.85, 0.64), (0.81, 0.68), (0.82, 0.78),
              (0.74, 0.84), (0.62, 0.83), (0.62, 1.0)]],
}


def school_sign(M, school, at, size, mat, thick=0.012, back=None, ex=(1, 0, 0), ez=(0, 0, 1)):
    """A school's sign (the spellbook's, tools/textures/spells.py) flat on a wall, a cloth or a stone, round `at`."""
    for pts in SIGNS[school]:
        flat([(u - 0.5, 0.5 - v) for u, v in pts], at, size, M[mat], thick, ex, ez)
    if school == "mind":
        o = V(at) + V(ex).cross(V(ez)).normalized() * thick
        flat([(0.05, 0.1), (0.12, 0.16), (0.2, 0.16), (0.27, 0.1), (0.2, 0.05), (0.12, 0.05)], o, size, M[back or "black"], 0.004, ex, ez)


def rune_stone(M, at, school, size=0.13, turn=0.0, tilt=-14.0, mat="stone"):
    """A grey stone standing on its foot, the school's sign cut into it, glowing a little."""
    with placed(at, turn, lean(tilt)):
        n = 9
        pts = [(math.cos(2 * math.pi * k / n + 0.3) * random.uniform(0.86, 1.05), math.sin(2 * math.pi * k / n + 0.3) * random.uniform(0.9, 1.1)) for k in range(n)]
        low = min(p[1] for p in pts)
        ob = flat(pts, (0, 0.03, -low * size), size, M[mat], 0.06)
        b = ob.modifiers.new("soft", "BEVEL")
        b.width, b.segments = 0.014, 3
        school_sign(M, school, (0, -0.031, -low * size), size * 1.12, "light_" + school, 0.003)


def banner(M, at, w, h, mat, sign=None, sign_mat="ochre", size=None, swallow=False, rod="pale"):
    """A cloth hung from a rod against a wall, a sign sewn on it."""
    x, y, z = at
    ph = random.uniform(0, 6)
    beam((x - w / 2 - 0.06, y - 0.04, z), (x + w / 2 + 0.06, y - 0.04, z), 0.03, 0.03, M[rod])

    def f(u, v):
        tail = (0.16 * h * (1 - abs(2 * u - 1)) if swallow else 0.0) * max(0.0, v - 0.8) / 0.2
        return V((x + (u - 0.5) * w, y - 0.045 - 0.012 * (0.3 + v) * math.sin(u * 15 + ph), z - h * v + tail))

    surface(f, 60, 20, M[mat], 0.006)
    if sign:
        school_sign(M, sign, (x, y - 0.066, z - h * 0.45), size or w * 0.62, sign_mat, 0.005, mat)


def cross(M, at, h=1.0, mat="board", w=0.07, arms=0.6, slant=False):
    """An upright cross, its foot at `at`; slant: the three-barred one of the domed churches."""
    x, y, z = at
    block(M[mat], (x - w / 2, y - w / 2, z), (x + w / 2, y + w / 2, z + h), 0.008)
    a = h * arms / 2
    block(M[mat], (x - a, y - w / 2 - 0.004, z + h * 0.68 - w / 2), (x + a, y + w / 2 + 0.004, z + h * 0.68 + w / 2), 0.008)
    if slant:
        block(M[mat], (x - a * 0.5, y - w / 2 - 0.004, z + h * 0.86 - w * 0.4), (x + a * 0.5, y + w / 2 + 0.004, z + h * 0.86 + w * 0.4), 0.008)
        beam((x - a * 0.55, y, z + h * 0.34), (x + a * 0.55, y, z + h * 0.24), w, w * 0.8, M[mat], bevel=0.008)


def candle_stand(M, at, h=1.1, n=1, mat="iron", power=8, tall=0.22):
    """A floor stand with one candle, or a ring of them."""
    x, y, z = at
    lathe([(0.001, 0), (0.16, 0), (0.17, 0.02), (0.05, 0.05), (0.02, 0.1), (0.016, h * 0.45), (0.03, h * 0.47), (0.016, h * 0.5), (0.016, h - 0.05), (0.05, h - 0.02), (0.055, h), (0.001, h)], at, M[mat])
    if n == 1:
        taper(M, (x, y, z + h), tall, 0.02, power)
        return
    lathe([(0.001, h), (0.2, h), (0.215, h + 0.02), (0.205, h + 0.02), (0.19, h + 0.01), (0.001, h + 0.01)], at, M[mat])
    for k in range(n):
        a = 2 * math.pi * k / n
        taper(M, (x + 0.16 * math.cos(a), y + 0.16 * math.sin(a), z + h + 0.01), tall * random.uniform(0.6, 1.0), 0.011, 0)
    light("POINT", (x, y, z + h + tall + 0.06), power, WARM, 0.12)


def saint(M, at, w, h, robe="red", mantle="blue", frame="gold", seed=0, ground="gold", bust=False):
    """A painted saint on a board: a gold ground, a halo, a dark face, a robe; our own figure, no one's icon."""
    x, y, z = at
    rnd = random.Random(seed)
    block(M[frame], (x - w / 2, y - 0.03, z), (x + w / 2, y, z + h), 0.008, 0.0)
    block(M["ochre" if ground == "gold" else ground], (x - w / 2 + 0.03 * w / 0.4, y - 0.036, z + 0.03), (x + w / 2 - 0.03 * w / 0.4, y - 0.025, z + h - 0.03), 0.004, 0.0)
    o = (x, y - 0.036, z)
    f = lambda pts, mat, k: flat(pts, (o[0], o[1] - 0.0015 * k, o[2]), 1.0, M[mat], 0.002)  # noqa: E731
    hz = h * (0.60 if bust else 0.78)
    r = w * (0.2 if bust else 0.13)
    sh = r * 1.9
    f(disc(r * 1.75, 28, 0, hz), "gold", 1)
    low = 0.04
    f([(-sh, low), (sh, low), (sh * 1.0, hz - r * 2.2), (r * 0.9, hz - r * 1.25), (-r * 0.9, hz - r * 1.25), (-sh * 1.0, hz - r * 2.2)], robe, 2)
    f([(sh * 0.1, low), (sh, low), (sh * 1.0, hz - r * 2.2), (r * 0.9, hz - r * 1.25), (r * 0.2, hz - r * 1.5), (sh * 0.35, hz - r * 2.4 if bust else h * 0.35)], mantle, 3)
    f(disc(r, 20, 0, hz + r * 0.05, 1.22), "ink" if rnd.random() < 0.5 else "leather_dark", 3)  # hair
    f(disc(r * 0.72, 20, 0, hz - r * 0.05, 1.3), "skin", 4)
    if rnd.random() < 0.65:
        f([(-r * 0.62, hz - r * 0.35), (r * 0.62, hz - r * 0.35), (r * 0.35, hz - r * 1.35), (0, hz - r * 1.6), (-r * 0.35, hz - r * 1.35)], "chalk" if rnd.random() < 0.4 else "ink", 5)
    for s in (-1, 1):
        f(disc(r * 0.13, 8, s * r * 0.28, hz + r * 0.1, 0.7), "ink", 6)
    hand = hz - r * (2.45 if bust else 3.2)
    f(disc(r * 0.36, 10, -r * 0.7, hand, 1.4), "skin", 6)
    if rnd.random() < 0.6:
        f([(r * 0.3, hand - r * 0.45), (r * 1.3, hand - r * 0.4), (r * 1.3, hand + r * 0.7), (r * 0.3, hand + r * 0.6)], "red" if robe != "red" else "green", 6)


def oil_lamp(M, at, top, col="red", power=6, r=0.05):
    """A little lamp on three chains before an icon."""
    x, y, z = at
    lathe([(0.001, -0.04), (0.02, -0.03), (r, 0.02), (r * 1.05, 0.07), (r * 0.95, 0.07), (0.001, 0.0)], at, M["gold"])
    flame((x, y, z + 0.06), 0.045, 0.008, M["flame"])
    for a in (0.5, 2.6, 4.7):
        strands("chain", [(V((x + r * math.cos(a), y + r * math.sin(a), z + 0.07)), V((x, y, z + 0.35)))], M["gold"], 0.002)
    rope([(x, y, z + 0.35), (x, y, (z + top) / 2), (x, y, top)], 0.0025, M["gold"])
    if power:
        light("POINT", (x, y, z + 0.12), power, WARM, 0.02)


def chandelier(M, at, r, top, n=12, mat="brass", power=60, rings=1):
    """A hoop of candles on chains."""
    x, y, z = at
    for q in range(rings):
        rr, zz, nn = r * (1 - 0.42 * q), z + 0.42 * q, max(5, n - 4 * q)
        ring((x, y, zz), rr, 0.017, M[mat])
        ring((x, y, zz + 0.045), rr, 0.009, M[mat])
        for k in range(nn):
            a = 2 * math.pi * (k + 0.5 * q) / nn
            p = (x + rr * math.cos(a), y + rr * math.sin(a), zz + 0.05)
            lathe([(0.001, 0), (0.035, 0.012), (0.03, 0.014), (0.001, 0.006)], p, M[mat], k=16)
            taper(M, (p[0], p[1], p[2] + 0.008), 0.12, 0.011, 0)
    for k in range(4):
        a = 2 * math.pi * k / 4 + 0.4
        rope([(x + r * math.cos(a), y + r * math.sin(a), z + 0.04), (x + r * 0.45 * math.cos(a), y + r * 0.45 * math.sin(a), z + 0.65), (x, y, z + 1.15)], 0.006, M[mat])
    rope([(x, y, z + 1.15), (x, y, (z + 1.15 + top) / 2 + 0.01), (x, y, top)], 0.009, M[mat])
    light("POINT", (x, y, z + 0.25), power, WARM, r * 0.7)


def carved_post(M, x, y, h, r=0.15, mat="beam", seed=0, face_z=1.65, top=True, eyes="black"):
    """A post with an ancestor's face: brow, nose, moustache and beard cut into it, a cap over it."""
    rnd = random.Random(seed)
    lathe([(0.001, 0), (r * 1.1, 0), (r * 1.1, 0.14), (r * 0.95, 0.2), (r * 0.95, face_z - 0.75), (r * 1.08, face_z - 0.7), (r * 0.95, face_z - 0.65), (r * 0.98, face_z - 0.4), (r * 1.05, face_z + 0.05), (r * 0.98, face_z + 0.28),
           (r * 1.25, face_z + 0.32), (r * 1.25, face_z + 0.38), (r * (0.9 if h > face_z + 0.6 else 0.6), face_z + 0.48), (r * 0.9 if h > face_z + 0.6 else 0.02, max(h, face_z + 0.62)), (0.001, max(h, face_z + 0.62))], (x, y, 0), M[mat], wobble=0.02)
    for zz in (0.45, 0.62, 0.79):  # bands
        ring((x, y, zz), r * 0.96, 0.014, M[mat])
    f = y - r * 0.95
    with placed((x, f, face_z)):
        beam((-r * 0.75, 0.0, 0.10), (0, -0.03, 0.075), 0.06, 0.045, M[mat], bevel=0.012)
        beam((r * 0.75, 0.0, 0.10), (0, -0.03, 0.075), 0.06, 0.045, M[mat], bevel=0.012)
        mesh("nose", [(-0.016, 0.0, 0.08), (0.016, 0.0, 0.08), (0.036, 0.0, -0.08), (-0.036, 0.0, -0.08), (0, -0.065, -0.07), (0, -0.03, 0.07)], [[0, 3, 4, 5], [1, 5, 4, 2], [3, 2, 4], [0, 5, 1]], M[mat], smooth=False)
        for s in (-1, 1):
            ball((s * r * 0.4, 0.008, 0.035), (0.026, 0.022, 0.014), M[eyes], 14)
            beam((s * 0.012, -0.03, -0.095), (s * r * 0.68, 0.012, -0.15), 0.04, 0.034, M[mat], bevel=0.012)
        n = 9
        for k in range(n):
            u = (k - (n - 1) / 2) / ((n - 1) / 2)
            ln = 0.34 * (1 - 0.45 * u * u) * rnd.uniform(0.92, 1.05)
            beam((u * r * 0.72, 0.03 * u * u - 0.004, -0.14 - 0.02 * abs(u)), (u * r * 0.45, 0.012, -0.14 - ln), 0.026, 0.024, M[mat], bevel=0.008)


# ---------------------------------------------------------------- beasts and odd things


def stall(M, x0, x1, y0, y1, mat="board", post="beam", h=1.25, gate=True):
    """A horse's stall against a wall: boarded sides, a rail across its front (towards -y)."""
    for x in (x0, x1):
        for y in (y0, (y0 + y1) / 2):
            block(M[post], (x - 0.06, y - 0.06, 0), (x + 0.06, y + 0.06, h + (0.5 if y == y0 else 0.1)), 0.012)
        for k in range(4):
            block(M[mat], (x - 0.02, y0, 0.18 + 0.28 * k), (x + 0.02, y1, 0.42 + 0.28 * k), 0.006)
    if gate:
        for z in (0.55, 0.92):
            log((x0, y0 - 0.03, z), (x1, y0 - 0.03, z), 0.04, M[post])


def hay(M, at, r, h, count=8000):
    """A heap of hay."""
    x, y, z = at
    lathe([(r * 0.93, 0), (r * 0.86, h * 0.27), (r * 0.57, h * 0.7), (r * 0.22, h * 0.92), (0.001, h * 0.95)], at, M["straw"], wobble=0.2)
    lines = []
    for _ in range(count):
        a, q = random.uniform(0, 6.3), random.random() ** 0.36  # most of it on the steep foot
        t = 1 - q ** 2.2
        p = V((x + r * q * 1.02 * math.cos(a), y + r * q * 1.02 * math.sin(a), z + h * t + 0.01))
        lines.append((p, p + V((random.gauss(0, 0.09), random.gauss(0, 0.09), random.gauss(0.0, 0.05)))))
    strands("hay", lines, M["straw"], 0.0028)


def manger(M, x0, x1, y, z=0.75, mat="board"):
    """A trough on a wall, hay hanging out."""
    block(M[mat], (x0, y - 0.38, z), (x1, y - 0.34, z + 0.28), 0.008)
    block(M[mat], (x0, y - 0.38, z), (x1, y, z + 0.04), 0.008)
    lines = []
    for _ in range(int(700 * (x1 - x0))):
        p = V((random.uniform(x0, x1), y - random.uniform(0.02, 0.36), z + random.uniform(0.18, 0.36)))
        lines.append((p, p + V((random.gauss(0, 0.09), random.gauss(-0.05, 0.08), random.gauss(0.0, 0.07)))))
    strands("hay", lines, M["straw"], 0.0026)


def wheel(M, at, r=0.5, turn=0.0, tilt=None, mat="board", rim="beam"):
    """A cart's wheel standing, seen from its side."""
    with placed(at, turn, tilt):
        prof = [(r - 0.07, -0.03), (r, -0.03), (r, 0.03), (r - 0.07, 0.03), (r - 0.07, -0.03)]
        k = 48
        v = [(p * math.cos(2 * math.pi * j / k), z, r + p * math.sin(2 * math.pi * j / k)) for p, z in prof for j in range(k)]
        mesh("rim", v, [[i * k + j, i * k + k + j, i * k + k + (j + 1) % k, i * k + (j + 1) % k] for i in range(4) for j in range(k)], M[rim], smooth=False)
        ring((0, 0, r), r + 0.004, 0.012, M["iron"], (0, 1, 0))
        lathe([(0.001, -0.1), (0.055, -0.1), (0.085, 0.0), (0.055, 0.1), (0.001, 0.1)], (0, 0, r), M[mat], tilt=lean(90))
        for j in range(10):
            a = 2 * math.pi * j / 10
            d = V((math.cos(a), 0, math.sin(a)))
            beam(V((0, 0, r)) + d * 0.06, V((0, 0, r)) + d * (r - 0.05), 0.03, 0.036, M[mat], up=BACK, bevel=0.007)


def cat(M, at, turn=0.0, mat="fur_grey", size=1.0, hairs=5200):
    """A cat asleep, curled up."""
    with placed(at, turn, None, size):
        body = [((0.15 * math.cos(a), 0.12 * math.sin(a), 0.065), r) for a, r in ((math.radians(d), rr) for d, rr in ((200, 0.075), (165, 0.085), (125, 0.092), (85, 0.095), (45, 0.098), (5, 0.098), (-30, 0.088)))]
        body += [((0.02, -0.02, 0.05), 0.08), ((-0.02, -0.135, 0.088), 0.058), ((-0.045, -0.170, 0.076), 0.030)]
        for c, r in body:
            ball(c, (r, r, r * 0.82), M[mat])
        lines = []
        for _ in range(hairs):
            c, r = random.choice(body)
            n = V((random.gauss(0, 1), random.gauss(0, 1), random.gauss(0.5, 0.8))).normalized()
            p = V(c) + V((n.x * r, n.y * r, n.z * r * 0.82))
            if p.z < 0.004:
                continue
            flow = V((-c[1], c[0], 0)).normalized() * 0.02 if V(c).xy.length > 0.05 else V((0.01, 0, 0))
            lines.append((p, p + n * 0.010 + flow))
        strands("fur", lines, M[mat], 0.0011)
        for s in (-1, 1):  # ears, shut eyes, the tail round it
            e = V((-0.02 + s * 0.033, -0.128, 0.128))
            mesh("ear", [e + V((-0.018, 0.01, 0)), e + V((0.018, 0.01, 0)), e + V((0, -0.012, 0)), e + V((s * 0.006, 0.004, 0.042))], [[0, 2, 3], [2, 1, 3], [1, 0, 3]], M[mat], smooth=False)
            rope([(-0.035 + s * 0.026, -0.194, 0.096), (-0.035 + s * 0.014, -0.198, 0.092), (-0.042 + s * 0.007, -0.198, 0.093)], 0.0018, M["black"])
        ball((-0.052, -0.199, 0.08), (0.007, 0.005, 0.005), M["skin"], 10)
        rope([(-0.17, -0.02, 0.035), (-0.165, -0.12, 0.028), (-0.09, -0.205, 0.026), (0.01, -0.225, 0.026), (0.075, -0.2, 0.026)], 0.021, M[mat])


def roots(M, x0, x1, y0, y1, z, count=16, long=0.7, mat="beam"):
    """Roots hanging through a ceiling."""
    for _ in range(count):
        p = V((random.uniform(x0, x1), random.uniform(y0, y1), z + 0.05))
        pts = [p]
        for k in range(5):
            pts.append(pts[-1] + V((random.gauss(0, 0.05), random.gauss(0, 0.05), -long / 5 * random.uniform(0.5, 1.4))))
        rope(pts, random.uniform(0.006, 0.02), M[mat])
        for _ in range(3):
            q = random.choice(pts[1:4])
            rope([q, q + V((random.gauss(0, 0.07), random.gauss(0, 0.07), -0.1)), q + V((random.gauss(0, 0.12), random.gauss(0, 0.1), -0.26))], 0.004, M[mat])


def straw_man(M, at, turn=0.0, h=1.75):
    """A fighter of straw on a post, a target on his chest."""
    with placed(at, turn):
        block(M["beam"], (-0.045, -0.02, 0), (0.045, 0.07, h - 0.25), 0.01)
        block(M["beam"], (-0.35, -0.05, 0), (0.35, 0.05, 0.07), 0.01)
        block(M["beam"], (-0.05, -0.35, 0), (0.05, 0.35, 0.07), 0.01)
        beam((-0.62, 0.02, h - 0.48), (0.62, 0.02, h - 0.48), 0.05, 0.05, M["beam"])
        parts = (((0, 0, h - 1.05), 0.19, 0.62), ((0, 0, h - 0.29), 0.105, 0.26))
        for c, r, ln in parts:
            lathe([(0.001, 0), (r * 0.8, 0.0), (r, ln * 0.3), (r * 1.05, ln * 0.7), (r * 0.6, ln * 0.97), (0.001, ln)], c, M["sack"], wobble=0.1)
            lines = []
            for _ in range(700):
                a, t = random.uniform(0, 6.3), random.random()
                p = V(c) + V((r * 0.98 * math.cos(a), r * 0.98 * math.sin(a), ln * t))
                lines.append((p, p + V((0.03 * math.cos(a) + random.gauss(0, 0.012), 0.03 * math.sin(a) + random.gauss(0, 0.012), random.gauss(-0.09, 0.04)))))
            strands("straw", lines, M["straw"], 0.0026)
        for s in (-1, 1):
            log((s * 0.18, 0.0, h - 0.48), (s * 0.55, 0.0, h - 0.48), 0.07, M["straw"])
            strands("straw", [(V((s * 0.5, random.gauss(0, 0.03), h - 0.48 + random.gauss(0, 0.03))), V((s * random.uniform(0.62, 0.72), random.gauss(0, 0.07), h - 0.48 + random.gauss(0, 0.07)))) for _ in range(90)], M["straw"], 0.0026)
            for z in (h - 1.0, h - 0.55):
                ring((0, 0, z), 0.2, 0.009, M["flax"])
        flat(disc(0.12, 24), (0, -0.2, h - 0.72), 1.0, M["chalk"], 0.012)
        flat(disc(0.07, 20), (0, -0.213, h - 0.72), 1.0, M["red"], 0.006)
