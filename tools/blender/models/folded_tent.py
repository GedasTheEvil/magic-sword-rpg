"""The steward's folded tent (plan fort-steward): its inventory picture. Waxed linen rolled round its poles, the roll's
layers at the ends, two ropes with their knots. No model of the game: it is never
drawn in the world (the tent that stands is village.py's guard_tent).

    tools/render.sh -b --factory-startup --python tools/blender/models/folded_tent.py

    media/textures/inventory/quest/folded_tent.png    384 x 192 RGBA (6 x 3 grid cells)
"""

import math
import os
import random

import bpy
from mathutils import Vector as V
from mathutils import noise

REPO = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", ".."))
OUT = os.path.join(REPO, "media", "textures", "inventory", "quest", "folded_tent.png")
CELLS, CELL = (6, 3), 64
HALF, TURNS, INNER, STEP = 1.25, 5, 0.12, 0.072  # half the roll's length, its layers, the hole, a layer's growth
ROPES = (-0.62, 0.6)
random.seed(7)


def material(name, colour, rough, scale=0.0, bump=0.0, dark=0.6):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    n, links = m.node_tree.nodes, m.node_tree.links
    bsdf = n["Principled BSDF"]
    bsdf.inputs["Roughness"].default_value = rough
    bsdf.inputs["Base Color"].default_value = (*colour, 1)
    if scale:
        tex = n.new("ShaderNodeTexNoise")
        tex.inputs["Scale"].default_value = scale
        tex.inputs["Detail"].default_value = 6
        ramp = n.new("ShaderNodeValToRGB")
        ramp.color_ramp.elements[0].position, ramp.color_ramp.elements[1].position = 0.35, 0.7
        ramp.color_ramp.elements[0].color = (*(c * dark for c in colour), 1)
        ramp.color_ramp.elements[1].color = (*colour, 1)
        links.new(tex.outputs["Fac"], ramp.inputs["Fac"])
        links.new(ramp.outputs["Color"], bsdf.inputs["Base Color"])
        b = n.new("ShaderNodeBump")
        b.inputs["Strength"].default_value = bump
        links.new(tex.outputs["Fac"], b.inputs["Height"])
        links.new(b.outputs["Normal"], bsdf.inputs["Normal"])
    return m


def pinch(x):
    """How much a rope ties the roll in at x."""
    return 1 - 0.17 * sum(math.exp(-((x - r) / 0.13) ** 2) for r in ROPES)


def radius(turn):
    return INNER + STEP * turn


def roll(mat):
    """The cloth: a spiral along x, a sheet with some thickness, its edges uneven."""
    around, along = 56, 60
    verts, faces = [], []
    count = TURNS * around
    for i in range(count + 1):
        turn = i / around
        a = 2 * math.pi * turn + 2.3
        end = HALF + 0.05 * noise.noise(V((turn * 1.7, 3.1, 0)))
        for k in range(along + 1):
            x = -end + 2 * end * k / along
            r = radius(turn) * pinch(x) + 0.03 * noise.noise(V((x * 2.1, math.cos(a) * 1.4, math.sin(a) * 1.4)))
            r += 0.012 * math.sin(9 * a + 3 * x)  # the folds the ropes press in
            verts.append((x, r * math.cos(a), 0.88 * r * math.sin(a)))
    for i in range(count):
        for k in range(along):
            p = i * (along + 1) + k
            faces.append((p, p + 1, p + along + 2, p + along + 1))
    mesh = bpy.data.meshes.new("roll")
    mesh.from_pydata(verts, [], faces)
    mesh.shade_smooth()
    ob = bpy.data.objects.new("roll", mesh)
    bpy.context.collection.objects.link(ob)
    ob.data.materials.append(mat)
    solid = ob.modifiers.new("thick", "SOLIDIFY")
    solid.thickness = 0.03
    return ob


def tube(points, r, mat, closed=False):
    curve = bpy.data.curves.new("tube", "CURVE")
    curve.dimensions, curve.bevel_depth, curve.bevel_resolution, curve.use_fill_caps = "3D", r, 6, True
    line = curve.splines.new("POLY")
    line.points.add(len(points) - 1)
    for p, q in zip(line.points, points):
        p.co = (*q, 1)
    line.use_cyclic_u, line.use_smooth = closed, True
    ob = bpy.data.objects.new("tube", curve)
    bpy.context.collection.objects.link(ob)
    curve.materials.append(mat)


def ropes(mat):
    outer = radius(TURNS)
    for x0 in ROPES:
        for lap in (-0.045, 0.045):
            ring = []
            for k in range(64):
                a = 2 * math.pi * k / 64
                r = outer * pinch(x0) + 0.028
                ring.append((x0 + lap + 0.012 * math.sin(3 * a), r * math.cos(a), 0.88 * r * math.sin(a)))
            tube(ring, 0.034, mat, closed=True)
        # The knot towards the eye, two ends hanging from it.
        at = V((x0, -outer * pinch(x0) * 0.84 - 0.05, 0.27))
        for turn in (0, 1.2):
            tube([tuple(at + V((0.075 * math.cos(t + turn), -0.02 + 0.03 * math.sin(2 * t), 0.06 * math.sin(t + turn)))) for t in
                  (2 * math.pi * k / 20 for k in range(20))], 0.03, mat, closed=True)
        for s, length in ((-1, 0.36), (1, 0.27)):
            tube([tuple(at + V((s * (0.05 + 0.13 * t), -0.03 - 0.06 * math.sin(math.pi * t), -length * t * t))) for t in
                  (k / 10 for k in range(11))], 0.024, mat)


def poles(wood):
    for k, (y, z, reach) in enumerate(((-0.05, 0.03, 0.34), (0.05, 0.05, 0.25), (0.0, -0.06, 0.29))):
        for s in (-1, 1):
            tube([(s * HALF * 0.7, y, z), (s * (HALF + reach), y * 1.6, z * 1.3)], 0.045, wood)


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    roll(material("linen", (0.56, 0.47, 0.30), 0.72, 5.0, 0.18, 0.72))
    ropes(material("rope", (0.27, 0.16, 0.075), 0.9, 40.0, 0.6))
    poles(material("wood", (0.24, 0.13, 0.06), 0.6, 12.0, 0.3))
    scene = bpy.context.scene
    world = bpy.data.worlds.new("w")
    world.use_nodes = True
    world.node_tree.nodes["Background"].inputs[0].default_value = (0.62, 0.68, 0.78, 1)
    world.node_tree.nodes["Background"].inputs[1].default_value = 0.45
    scene.world = world
    for at, energy, size, tint in (((-2.5, -3.5, 4.0), 330, 1.4, (1, 0.92, 0.8)), ((3.5, -2.0, 0.6), 45, 2.5, (0.8, 0.88, 1))):
        light = bpy.data.lights.new("l", "AREA")
        light.energy, light.size, light.color = energy, size, tint
        ob = bpy.data.objects.new("l", light)
        ob.location = at
        ob.rotation_euler = (-V(at)).to_track_quat("-Z", "Y").to_euler()
        bpy.context.collection.objects.link(ob)
    cam = bpy.data.cameras.new("c")
    cam.type, cam.ortho_scale = "ORTHO", 3.2
    eye = bpy.data.objects.new("c", cam)
    eye.location = (3.0, -8.0, 3.1)
    eye.rotation_euler = (V((0, 0, -0.02)) - eye.location).to_track_quat("-Z", "Y").to_euler()
    bpy.context.collection.objects.link(eye)
    scene.camera = eye
    scene.render.engine = "CYCLES"
    scene.cycles.device, scene.cycles.samples = "CPU", 160
    scene.render.film_transparent = True
    scene.view_settings.view_transform = "Standard"
    scene.render.resolution_x, scene.render.resolution_y = CELLS[0] * CELL, CELLS[1] * CELL
    scene.render.image_settings.file_format, scene.render.image_settings.color_mode = "PNG", "RGBA"
    scene.render.filepath = OUT
    bpy.ops.render.render(write_still=True)


main()
