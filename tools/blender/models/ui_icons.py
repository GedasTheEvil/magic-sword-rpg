"""The UI's icons as small models (plan talk-tile-icons): a gold coin and a sealed scroll, rendered to pictures by
tools/ui_icons.py. Not game models: nothing is exported (no .glb, no .md3).

    CLI:  blender -b --python tools/blender/models/ui_icons.py -- OUT_DIR [--only coin,quest] [--size 512]
          writes OUT_DIR/<icon>.png, transparent background (tools/ui_icons.py runs it, crops and scales)
    MCP:  p = ".../tools/blender/models/ui_icons.py"; g = {"__file__": p, "__name__": "ui_icons"}
          exec(open(p).read(), g); g["build"]("coin")

Blender space: Z up, the camera orthographic on -Y, looking slightly down (the 3/4 view: each model is turned for it).
The shapes are thick and plain: an icon is shown about 25 pixels high.
A new icon: a function here in ICONS, its name in docs/ui.md.
"""

import math
import os
import sys

import bpy
from mathutils import Vector as V

COLL = "ui_icons"
ELEVATION = math.radians(20)  # the camera's look down


# ---------------------------------------------------------------- parts


def material(name, rgb, rough=0.6, metallic=0.0):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    shader = m.node_tree.nodes["Principled BSDF"]
    shader.inputs["Base Color"].default_value = (*rgb, 1.0)
    shader.inputs["Roughness"].default_value = rough
    shader.inputs["Metallic"].default_value = metallic
    return m


def mesh_object(name, verts, faces, mat, bevel=0.0, smooth=True):
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata([tuple(v) for v in verts], [], faces)
    mesh.update()
    obj = bpy.data.objects.new(name, mesh)
    bpy.data.collections[COLL].objects.link(obj)
    mesh.materials.append(mat)
    if bevel > 0:
        mod = obj.modifiers.new("bevel", "BEVEL")
        mod.width, mod.segments, mod.limit_method = bevel, 3, "ANGLE"
    if smooth:
        for p in mesh.polygons:
            p.use_smooth = True
        mesh.set_sharp_from_angle(angle=math.radians(40))
    return obj


def lathe(name, profile, mat, n=96, wobble=None):
    """The (radius, z) profile turned about Z, from the axis to the axis; wobble(angle) scales the radius."""
    verts, faces = [], []
    for r, z in profile:
        for i in range(n):
            a = 2 * math.pi * i / n
            k = wobble(a) if wobble else 1.0
            verts.append((r * k * math.cos(a), r * k * math.sin(a), z))
    for j in range(len(profile) - 1):
        for i in range(n):
            k = (i + 1) % n
            faces.append((j * n + i, j * n + k, (j + 1) * n + k, (j + 1) * n + i))
    return mesh_object(name, verts, faces, mat)


def cross(name, arm, width, z0, z1, mat, bevel):
    """An equal-armed cross in the X-Y plane, from z0 up to z1: `arm` from its middle to an end."""
    a, w = arm, width / 2
    outline = [(w, w), (w, a), (-w, a), (-w, w), (-a, w), (-a, -w), (-w, -w), (-w, -a), (w, -a), (w, -w), (a, -w), (a, w)]
    n = len(outline)
    verts = [(x, y, z) for z in (z0, z1) for x, y in outline]
    faces = [tuple(range(n))[::-1], tuple(range(n, 2 * n))]
    faces += [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)]
    return mesh_object(name, verts, faces, mat, bevel)


def turned(objects, rotation):
    """The objects under one empty, turned (Euler XYZ, degrees)."""
    root = bpy.data.objects.new("root", None)
    bpy.data.collections[COLL].objects.link(root)
    for o in objects:
        o.parent = root
    root.rotation_euler = [math.radians(a) for a in rotation]
    return root


# ---------------------------------------------------------------- the icons


def coin():
    """One gold coin turned so its rim shows, an equal-armed cross stamped on its face, a raised edge."""
    gold = material("gold", (0.95, 0.56, 0.09), 0.34, 0.85)
    dark = material("gold_field", (0.62, 0.30, 0.03), 0.5, 0.7)  # the sunk field, so the stamp reads when small
    h = 0.15
    body = lathe("coin", [(0, -h), (0.95, -h), (1.0, -h + 0.05), (1.0, h - 0.05), (0.96, h), (0.80, h),
                          (0.76, h - 0.07)], gold)
    field = lathe("field", [(0.78, h - 0.07), (0, h - 0.07)], dark)
    stamp = cross("stamp", 0.52, 0.30, h - 0.08, h + 0.02, gold, 0.03)
    # Its face to the camera, then turned to the side: the thickness shows on the left.
    turned([body, field, stamp], (68, 0, 34))


def quest():
    """A rolled parchment lying aslant, its loose edge along it, a red band round its middle with a wax seal."""
    paper = material("parchment", (0.80, 0.58, 0.29), 0.85)
    inside = material("parchment_inside", (0.42, 0.26, 0.11), 0.9)
    ribbon = material("ribbon", (0.45, 0.02, 0.02), 0.6)
    wax = material("wax", (0.55, 0.01, 0.01), 0.35)
    r, half, n = 0.42, 0.98, 150
    # The sheet: a spiral of two and a half turns drawn along X, given a thickness.
    verts, faces = [], []
    for i in range(n):
        t = i / (n - 1)
        a, rad = 2 * math.pi * 2.5 * t - 1.0, 0.20 + (r - 0.20) * t
        for x in (-half, half):
            verts.append((x, rad * math.cos(a), rad * math.sin(a)))
    for i in range(n - 1):
        faces.append((2 * i, 2 * i + 1, 2 * i + 3, 2 * i + 2))
    sheet = mesh_object("sheet", verts, faces, paper)
    solid = sheet.modifiers.new("solid", "SOLIDIFY")
    solid.thickness, solid.offset = 0.045, 0
    core = lathe("core", [(0, -half + 0.05), (0.24, -half + 0.05), (0.24, half - 0.05), (0, half - 0.05)], inside)
    core.rotation_euler = (0, math.pi / 2, 0)
    band = lathe("band", [(r, -0.13), (r + 0.05, -0.12), (r + 0.05, 0.12), (r, 0.13)], ribbon)
    band.rotation_euler = (0, math.pi / 2, 0)
    # The seal: an uneven blob of wax with a pressed middle, on the side to the camera.
    seal = lathe("seal", [(0, 0), (0.36, 0), (0.40, 0.06), (0.34, 0.14), (0.25, 0.14), (0.22, 0.09), (0, 0.09)], wax,
                 wobble=lambda a: 1 + 0.05 * math.sin(5 * a) + 0.03 * math.sin(3 * a + 1))
    seal.rotation_euler = (math.radians(75), 0, 0)
    seal.location = (0, -r - 0.02, 0.09)
    turned([sheet, core, band, seal], (0, -38, 34))


ICONS = {"coin": coin, "quest": quest}


# ---------------------------------------------------------------- the picture


def build(name):
    """The icon alone in the scene."""
    for data in (bpy.data.objects, bpy.data.meshes, bpy.data.materials, bpy.data.lights, bpy.data.cameras):
        for block in list(data):
            data.remove(block)
    if COLL not in bpy.data.collections:
        bpy.context.scene.collection.children.link(bpy.data.collections.new(COLL))
    ICONS[name]()


def light(name, at, size, energy):
    data = bpy.data.lights.new(name, "AREA")
    data.size, data.energy = size, energy
    obj = bpy.data.objects.new(name, data)
    obj.location = at
    obj.rotation_euler = (-V(at)).to_track_quat("-Z", "Y").to_euler()
    bpy.data.collections[COLL].objects.link(obj)


def render(path, size):
    scene = bpy.context.scene
    cam = bpy.data.objects.new("camera", bpy.data.cameras.new("camera"))
    bpy.data.collections[COLL].objects.link(cam)
    cam.data.type, cam.data.ortho_scale = "ORTHO", 3.0
    cam.location = (0, -10 * math.cos(ELEVATION), 10 * math.sin(ELEVATION))
    cam.rotation_euler = (math.pi / 2 - ELEVATION, 0, 0)
    scene.camera = cam
    light("key", (-3, -4, 5), 3.0, 420)  # soft, from the top left, as the item pictures
    light("fill", (4, -5, 0), 5.0, 90)
    world = scene.world or bpy.data.worlds.new("world")
    scene.world = world
    world.use_nodes = True
    world.node_tree.nodes["Background"].inputs["Color"].default_value = (0.75, 0.80, 0.90, 1)
    world.node_tree.nodes["Background"].inputs["Strength"].default_value = 0.45
    scene.render.engine = "CYCLES"
    scene.cycles.device, scene.cycles.samples = "CPU", 128
    scene.cycles.use_denoising = True
    scene.view_settings.view_transform = "Standard"
    scene.render.film_transparent = True
    scene.render.resolution_x = scene.render.resolution_y = size
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = "PNG"
    scene.render.image_settings.color_mode = "RGBA"
    scene.render.filepath = path
    bpy.ops.render.render(write_still=True)


def main(argv):
    out = argv[0]
    size = int(argv[argv.index("--size") + 1]) if "--size" in argv else 512
    names = argv[argv.index("--only") + 1].split(",") if "--only" in argv else list(ICONS)
    for name in names:
        build(name)
        render(os.path.join(out, name + ".png"), size)


if __name__ == "__main__" and "--" in sys.argv:
    main(sys.argv[sys.argv.index("--") + 1:])
