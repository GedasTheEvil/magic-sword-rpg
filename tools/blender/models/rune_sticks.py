"""The rune sticks' inventory pictures (plan rune-stick-looks, design/magic.md Spell scrolls): one stick per school and
rank, the school's wood and shape, a flat peeled face with the school's symbol and the rank's signs painted and cut
into it from a mask. Rendered by tools/rune_sticks.py; not a game model (nothing is exported).

    CLI:  blender -b --python tools/blender/models/rune_sticks.py -- OUT_DIR MASK_DIR [--only rune_stick_fire,...]
          [--size 256]: OUT_DIR/<name>.png (size x 2 size), transparent background. MASK_DIR/<name>.png is the
          face's mask, painted by tools/rune_sticks.py: red the symbol, green the signs, blue both blurred (the cuts'
          depth), alpha the symbol's outline, over x in -MASK_W/2..MASK_W/2 and z in -MASK_H/2..MASK_H/2 of the
          straight stick (its UV).
    MCP:  p = ".../tools/blender/models/rune_sticks.py"; g = {"__file__": p, "__name__": "rune_sticks"}
          exec(open(p).read(), g); g["build"]("rune_stick_earth_master", "/tmp/masks")

Blender space: Z up, the stick upright, its face to -Y (the camera's side), leaning a little.
The woods (WOODS): fire charred at the top, air thin and light with a slight twist, water dark alder, earth a knotted
bent root, spirit pale ash with a bird cut at its head, mind black elder, body honey-coloured lime. The ranks (FINISH):
normal a raw branch, bark at the ends, the signs burnt in; expert peeled and smoothed, cord round the ends; master
oiled old wood, silver rings, silver in the cuts; grandmaster near-black polished wood, gold rings, an amber knob, gold
in the cuts.
"""

import math
import os
import random
import sys

import bpy

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import item_stage  # noqa: E402
from item_stage import mix, node  # noqa: E402
from rune_stones import SCHOOLS  # noqa: E402
from spell_books import prism, ring  # noqa: E402

L = 1.8  # the stick's length
MASK_W, MASK_H = 0.5, 1.6  # the face's mask (tools/rune_sticks.py FACE_W, FACE_H)
FACE_HALF = 0.36 / 2  # half the flat face's width
FACE_Z = 0.74  # the face from -FACE_Z to FACE_Z
# A school's dark rim colour for the symbol's outline (tools/textures/spells.py SCHOOLS, the rim).
RIMS = {"fire": (110, 30, 10), "air": (40, 80, 130), "water": (15, 45, 100), "earth": (70, 48, 22),
        "spirit": (130, 100, 30), "mind": (70, 30, 100), "body": (100, 20, 30)}
# school: the wood (sRGB), its bark, the radius, its twist (ridges' depth), its bend, knots
WOODS = {
    "fire": ((190, 150, 104), (82, 62, 46), 0.30, 0.0, 0.0, 0),
    "air": ((206, 192, 166), (150, 146, 138), 0.25, 0.014, 0.0, 0),
    "water": ((134, 72, 44), (60, 46, 40), 0.30, 0.0, 0.02, 0),
    "earth": ((128, 92, 56), (64, 46, 30), 0.31, 0.0, 0.10, 5),
    "spirit": ((214, 200, 168), (128, 120, 104), 0.30, 0.0, 0.0, 0),
    "mind": ((58, 50, 48), (34, 30, 30), 0.30, 0.0, 0.03, 1),
    "body": ((214, 166, 92), (104, 84, 64), 0.30, 0.0, 0.0, 0),
}
# rank: the wood's brightness, its roughness, the grain's bump, bark at the ends, the face's lightening, the cuts' fill
# (sRGB, roughness, metal; None: the symbol's outline only), the end rings
FINISH = {
    "normal": (1.0, 0.8, 0.5, True, 0.12, ((52, 32, 18), 0.94, 0.0), None),
    "expert": (1.0, 0.5, 0.25, False, 0.1, ((52, 32, 18), 0.82, 0.0), "cord"),
    "master": (0.42, 0.32, 0.15, False, 0.12, ((222, 224, 230), 0.22, 1.0), "silver"),
    "grandmaster": (0.16, 0.12, 0.05, False, 0.1, ((255, 196, 92), 0.2, 1.0), "gold"),
}
METALS = {"silver": (214, 216, 222), "gold": (255, 186, 80)}


def bend(school, z):
    """The axis' offset in x at z: a root bends, a branch hardly."""
    b = WOODS[school][4]
    t = z / (L / 2)
    return b * (t**3 - 0.3 * t) if school == "earth" else b * math.sin(1.7 * t)


def radius(school, z):
    """The stick's radius at z: thinner to the top; a root flares at its foot."""
    r = WOODS[school][2] * (1.04 - 0.1 * (z + L / 2) / L)
    if school == "earth":
        r *= 1 + 0.5 * max(0.0, (-L / 2 + 0.3 - z) / 0.3) ** 2
    return r


def flatness(z):
    """1 where the face is cut flat, 0 beyond it."""
    return min(1.0, max(0.0, (FACE_Z + 0.08 - abs(z)) / 0.08))


def stick_mesh(school, rank, mat):
    """The stick: rings round its bent axis, the face cut flat to -Y, a cap at each end. UV: (x, z) of the straight
    stick over the mask; the attribute "face": 1 on the flat face."""
    _, _, _, twist, _, knots = WOODS[school]
    rng = random.Random(sum(map(ord, school)))
    bumps = [(rng.uniform(0.6, 2.6), rng.choice((-1, 1)) * rng.uniform(0.1, 0.8), rng.uniform(0.025, 0.045))
             for _ in range(knots)]  # the knots: angle (from the face round), z, height; the face stays smooth
    n, nz = 64, 120
    verts, uvs, face = [], [], []
    for j in range(nz + 1):
        z = -L / 2 + L * j / nz
        r0, bx, flat = radius(school, z), bend(school, z), flatness(z)
        cut = -math.sqrt(max(0.0, r0 * r0 - FACE_HALF * FACE_HALF))
        for i in range(n):
            a = 2 * math.pi * i / n - math.pi / 2  # i 0 at the front (-Y)
            r = r0 + twist * math.cos(4 * a + 9 * z) * (1 - flat)
            for at, kz, height in bumps:
                da = math.remainder(a + math.pi / 2 - at, 2 * math.pi)
                r += height * math.exp(-(da / 0.6) ** 2 - ((z - kz) / 0.12) ** 2)
            x, y = r * math.cos(a), r * math.sin(a)
            on = flat if y < cut else 0.0
            y = y + (cut - y) * on * 0.75  # cut flatter, still a little round
            verts.append((x + bx, y, z))
            uvs.append((x / MASK_W + 0.5, z / MASK_H + 0.5))
            face.append(on)
    faces = [(j * n + i, j * n + (i + 1) % n, (j + 1) * n + (i + 1) % n, (j + 1) * n + i)
             for j in range(nz) for i in range(n)]
    for j, cz in ((0, -L / 2), (nz, L / 2)):  # the cut ends
        verts.append((bend(school, cz), 0, cz))
        uvs.append((0.5, cz / MASK_H + 0.5))
        face.append(0.0)
        c = len(verts) - 1
        faces += [(c, j * n + (i + 1) % n, j * n + i) if j == 0 else (c, j * n + i, j * n + (i + 1) % n)
                  for i in range(n)]
    obj = item_stage.mesh_object("stick", verts, faces, mat)
    mesh = obj.data
    uv = mesh.uv_layers.new(name="UVMap")
    attr = mesh.attributes.new("face", "FLOAT", "POINT")
    for k, v in enumerate(face):
        attr.data[k].value = v
    for poly in mesh.polygons:
        for li in poly.loop_indices:
            uv.data[li].uv = uvs[mesh.loops[li].vertex_index]
    return obj


def stick_material(school, rank, mask):
    """The wood (grain, bark, char), the face lighter, the mask's symbol, outline and signs painted and cut in."""
    wood, bark, _, _, _, _ = WOODS[school]
    bright, rough, grain, barked, lift, (fill, fill_rough, fill_metal), rings = FINISH[rank]
    base = tuple(c * bright for c in wood)
    m = item_stage.material("wood", item_stage.linear(base), rough)
    nodes, links = m.node_tree.nodes, m.node_tree.links
    shader = nodes["Principled BSDF"]
    tc = nodes.new("ShaderNodeTexCoord")
    coord = tc.outputs["Object"]
    stretch = node(nodes, "ShaderNodeMapping")
    stretch.inputs["Scale"].default_value = (14.0, 14.0, 1.2)
    links.new(coord, stretch.inputs["Vector"])
    streaks = node(nodes, "ShaderNodeTexNoise", Scale=3.0, Detail=6.0, Roughness=0.6)
    links.new(stretch.outputs["Vector"], streaks.inputs["Vector"])
    dark, light = tuple(c * 0.7 for c in base), tuple(min(255, c * 1.15) for c in base)
    ground = mix(nodes, links, (*item_stage.linear(dark), 1), (*item_stage.linear(light), 1), streaks.outputs["Fac"])
    xyz = nodes.new("ShaderNodeSeparateXYZ")
    links.new(coord, xyz.inputs["Vector"])
    lumps = node(nodes, "ShaderNodeTexNoise", Scale=9.0, Detail=4.0)
    links.new(coord, lumps.inputs["Vector"])

    def along(lo, hi, absolute=False):
        """0 below lo, 1 above hi, along z (or |z|), its edge broken by noise."""
        z = xyz.outputs["Z"]
        if absolute:
            a = nodes.new("ShaderNodeMath")
            a.operation = "ABSOLUTE"
            links.new(z, a.inputs[0])
            z = a.outputs[0]
        jag = nodes.new("ShaderNodeMath")
        jag.operation = "MULTIPLY_ADD"
        links.new(lumps.outputs["Fac"], jag.inputs[0])
        jag.inputs[1].default_value, jag.inputs[2].default_value = 0.12, -0.06
        add = nodes.new("ShaderNodeMath")
        links.new(z, add.inputs[0])
        links.new(jag.outputs[0], add.inputs[1])
        ramp = node(nodes, "ShaderNodeMapRange")
        ramp.inputs["From Min"].default_value, ramp.inputs["From Max"].default_value = lo, hi
        links.new(add.outputs[0], ramp.inputs["Value"])
        return ramp.outputs["Result"]

    roughness, bumpiness = rough, grain
    if barked:  # a raw branch: the bark peeled off the front only, between the ends
        side = nodes.new("ShaderNodeSeparateXYZ")
        links.new(tc.outputs["Normal"], side.inputs["Vector"])
        ragged = nodes.new("ShaderNodeMath")
        ragged.operation = "MULTIPLY_ADD"
        links.new(lumps.outputs["Fac"], ragged.inputs[0])
        ragged.inputs[1].default_value, ragged.inputs[2].default_value = 0.4, -0.2
        turned = nodes.new("ShaderNodeMath")
        links.new(side.outputs["Y"], turned.inputs[0])
        links.new(ragged.outputs[0], turned.inputs[1])
        sides = node(nodes, "ShaderNodeMapRange")
        sides.inputs["From Min"].default_value, sides.inputs["From Max"].default_value = -0.45, -0.3
        links.new(turned.outputs[0], sides.inputs["Value"])
        bark_at = nodes.new("ShaderNodeMath")
        bark_at.operation = "MAXIMUM"
        links.new(sides.outputs["Result"], bark_at.inputs[0])
        links.new(along(FACE_Z + 0.02, FACE_Z + 0.06, absolute=True), bark_at.inputs[1])
        bark_at = bark_at.outputs[0]
        bark_rgb = mix(nodes, links, (*item_stage.linear(tuple(c * 0.7 for c in bark)), 1),
                       (*item_stage.linear(bark), 1), lumps.outputs["Fac"])
        ground = mix(nodes, links, ground, bark_rgb, bark_at)
        roughness = mix(nodes, links, rough, 0.95, bark_at, "FLOAT")
        bumpiness = mix(nodes, links, grain, 1.0, bark_at, "FLOAT")
    # The face: the wood under the bark, lighter.
    face = nodes.new("ShaderNodeAttribute")
    face.attribute_name = "face"
    panel = tuple(c + (240 - c) * lift for c in (min(255, c * 1.15) for c in base))
    ground = mix(nodes, links, ground, (*item_stage.linear(panel), 1), face.outputs["Fac"])
    if school == "fire":  # charred at the top
        char = along(0.45, 0.78)
        ember = mix(nodes, links, (*item_stage.linear((22, 16, 13)), 1), (*item_stage.linear((60, 28, 14)), 1),
                    lumps.outputs["Fac"])
        ground = mix(nodes, links, ground, ember, char)
        roughness = mix(nodes, links, roughness, 0.95, char, "FLOAT")
    # The mask on the face.
    uv = nodes.new("ShaderNodeUVMap")
    uv.uv_map = "UVMap"
    tex = nodes.new("ShaderNodeTexImage")
    tex.image = bpy.data.images.load(mask)
    tex.image.colorspace_settings.name = "Non-Color"
    tex.image.alpha_mode = "CHANNEL_PACKED"
    tex.interpolation, tex.extension = "Cubic", "CLIP"
    links.new(uv.outputs["UV"], tex.inputs["Vector"])
    parts = nodes.new("ShaderNodeSeparateColor")
    links.new(tex.outputs["Color"], parts.inputs["Color"])

    def faced(socket):
        times = nodes.new("ShaderNodeMath")
        times.operation = "MULTIPLY"
        links.new(socket, times.inputs[0])
        links.new(face.outputs["Fac"], times.inputs[1])
        return times.outputs[0]

    symbol, signs, depth = (faced(parts.outputs[c]) for c in ("Red", "Green", "Blue"))
    outline = faced(tex.outputs["Alpha"])
    edge_rgb = METALS[rings] if rings in METALS else RIMS[school]
    edge_rough, edge_metal = (0.25, 1.0) if rings in METALS else (0.7, 0.0)
    colour = mix(nodes, links, ground, (*item_stage.linear(edge_rgb), 1), outline)
    colour = mix(nodes, links, colour, (*item_stage.linear(fill), 1), signs)
    colour = mix(nodes, links, colour, (*item_stage.linear(SCHOOLS[school]), 1), symbol)
    links.new(colour, shader.inputs["Base Color"])
    r = mix(nodes, links, roughness, edge_rough, outline, "FLOAT")
    r = mix(nodes, links, r, fill_rough, signs, "FLOAT")
    links.new(mix(nodes, links, r, 0.55, symbol, "FLOAT"), shader.inputs["Roughness"])
    met = mix(nodes, links, 0.0, edge_metal, outline, "FLOAT")
    met = mix(nodes, links, met, fill_metal, signs, "FLOAT")
    links.new(mix(nodes, links, met, 0.0, symbol, "FLOAT"), shader.inputs["Metallic"])
    fine = node(nodes, "ShaderNodeBump", Strength=grain, Distance=0.01)
    if isinstance(bumpiness, bpy.types.NodeSocket):
        links.new(bumpiness, fine.inputs["Strength"])
    links.new(streaks.outputs["Fac"], fine.inputs["Height"])
    cut = node(nodes, "ShaderNodeBump", Strength=0.8, Distance=0.03)
    cut.invert = True
    links.new(depth, cut.inputs["Height"])
    links.new(fine.outputs["Normal"], cut.inputs["Normal"])
    links.new(cut.outputs["Normal"], shader.inputs["Normal"])
    return m


def end_rings(school, kind, parent):
    """Two bands at each end: cord wound three times, or metal rings."""
    if kind == "cord":
        mat = item_stage.material("cord", item_stage.linear((150, 118, 78)), 0.9)
    else:
        mat = item_stage.material(kind, item_stage.linear(METALS[kind]), 0.24, 1.0)
    for side in (-1, 1):
        z = side * (FACE_Z + 0.06)
        if kind == "cord":
            for k in range(3):
                zz = z + side * k * 0.042
                bpy.ops.mesh.primitive_torus_add(major_radius=radius(school, zz) + 0.004, minor_radius=0.024,
                                                 location=(bend(school, zz), 0, zz), major_segments=48,
                                                 minor_segments=12)
                adopt(bpy.context.active_object, mat, parent)
        else:
            r = radius(school, z) + 0.02
            o = ring(kind, bend(school, z), 0, r, r, z - 0.05, z + 0.05, mat, 48, bevel=0.015)
            o.parent = parent


def adopt(obj, mat, parent):
    """An operator's new object into the stage, smooth, under parent."""
    obj.data.materials.append(mat)
    bpy.ops.object.shade_smooth()
    for c in obj.users_collection:
        c.objects.unlink(obj)
    item_stage.collection().objects.link(obj)
    obj.parent = parent


def amber_knob(school, parent):
    """The grandmaster's amber on the top end, in a gold cup."""
    z = L / 2
    r = radius(school, z)
    gold = item_stage.material("cup", item_stage.linear(METALS["gold"]), 0.22, 1.0)
    cup = ring("cup", bend(school, z), 0, r + 0.025, r + 0.025, z - 0.06, z + 0.06, gold, 48, bevel=0.02)
    cup.parent = parent
    amber = item_stage.material("amber", item_stage.linear((230, 110, 12)), 0.04)
    shader = amber.node_tree.nodes["Principled BSDF"]
    shader.inputs["Emission Color"].default_value = (*item_stage.linear((255, 130, 20)), 1)
    shader.inputs["Emission Strength"].default_value = 0.35
    shader.inputs["Coat Weight"].default_value = 1.0
    bpy.ops.mesh.primitive_uv_sphere_add(radius=r * 0.95, location=(bend(school, z), 0, z + 0.1), segments=48,
                                         ring_count=24)
    knob = bpy.context.active_object
    knob.scale = (1, 1, 0.85)
    adopt(knob, amber, parent)


def bird(school, mat, parent):
    """Spirit's bird cut at the head: a flat carved bird standing on the top end."""
    z, x = L / 2 - 0.02, bend(school, L / 2)
    outline = [(-0.27, 0.12), (-0.12, 0.2), (0.04, 0.24), (0.1, 0.33), (0.17, 0.33), (0.26, 0.28), (0.18, 0.25),
               (0.18, 0.18), (0.12, 0.06), (0.04, 0.0), (-0.1, 0.0), (-0.16, 0.06)]
    o = prism("bird", [(x + u, z + v) for u, v in outline], -0.06, 0.06, mat)
    o.parent = parent


def build(name, mask_dir):
    """The stick `rune_stick_<school>[_<rank>]` alone in the scene."""
    item_stage.clear()
    parts = name.split("_")
    rank = parts[-1] if parts[-1] in FINISH else "normal"
    school = parts[-2] if rank != "normal" else parts[-1]
    mat = stick_material(school, rank, os.path.join(mask_dir, name + ".png"))
    obj = stick_mesh(school, rank, mat)
    rings = FINISH[rank][6]
    if rings:
        end_rings(school, rings, obj)
    if rank == "grandmaster":
        amber_knob(school, obj)
    if school == "spirit":
        bird(school, mat, obj)
    obj.rotation_euler = (math.radians(-6), math.radians(-4), math.radians(22))  # leaning back and right, turned
    return obj


def main(argv):
    out, masks = argv[0], argv[1]
    size = int(argv[argv.index("--size") + 1]) if "--size" in argv else 256
    names = argv[argv.index("--only") + 1].split(",")
    for name in names:
        build(name, masks)
        item_stage.render(os.path.join(out, name + ".png"), size, width=2.4, elevation=8.0, height=2 * size)


if __name__ == "__main__" and "--" in sys.argv:
    main(sys.argv[sys.argv.index("--") + 1:])
