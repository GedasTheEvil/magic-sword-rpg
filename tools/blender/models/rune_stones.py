"""The rune stones' inventory pictures (plan rune-stone-looks, design/magic.md Learning): one stone per rank, the same
for every school, the school's symbol painted into its cuts and the rank's signs cut beside it. Rendered by
tools/rune_stones.py; not a game model (nothing is exported).

    CLI:  blender -b --python tools/blender/models/rune_stones.py -- OUT_DIR MASK_DIR [--only rune_fire_expert,...]
          [--size 512]: OUT_DIR/<name>.png, transparent background. MASK_DIR/<name>.png is the face's mask, painted
          by tools/rune_stones.py: red the symbol, green the signs, blue both blurred (the cuts' depth), the square
          over x and z in -MASK_HALF..MASK_HALF of the stone's front.
    MCP:  p = ".../tools/blender/models/rune_stones.py"; g = {"__file__": p, "__name__": "rune_stones"}
          exec(open(p).read(), g); g["build"]("rune_fire_master", "/tmp/masks")

Blender space: Z up, the stone upright in the X-Z plane, its face to -Y (the camera's side), turned a little.
The ranks (the stone, the signs' fill): normal a rough grey river stone, the symbol alone; expert ground smooth dark
slate, a soft sheen, chalk in the cut; master polished dark stone with fine pale veins, a regular shape, silver in the
cuts; grandmaster near-black, mirror polish, amber veins and an amber inset in a gold bezel, gold in the cuts.
"""

import math
import os
import random
import sys

import bpy

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import item_stage  # noqa: E402

MASK_HALF = 1.0
# A school's colour (tools/textures/spells.py SCHOOLS, the fill), sRGB.
SCHOOLS = {"fire": (214, 84, 30), "air": (120, 180, 230), "water": (40, 110, 200), "earth": (140, 104, 60),
           "spirit": (235, 210, 120), "mind": (160, 90, 200), "body": (200, 60, 70)}
# rank: (seed, width, height, outline's squareness, its egg (narrower below), wobble, chips, face's flatness, thickness)
SHAPES = {
    "normal": (11, 0.94, 1.02, 2.0, 0.00, 0.06, 2, 2.0, 0.42),
    "expert": (12, 0.90, 1.06, 2.5, 0.04, 0.015, 0, 2.6, 0.30),
    "master": (13, 0.86, 1.08, 3.0, 0.08, 0.0, 0, 3.2, 0.30),
    "grandmaster": (14, 0.84, 1.10, 2.6, 0.16, 0.0, 0, 3.6, 0.32),
}
# rank: the signs' fill (sRGB), its roughness, its metal
FILLS = {"normal": ((40, 38, 34), 0.9, 0.0), "expert": ((222, 214, 192), 0.7, 0.0),
         "master": ((222, 224, 230), 0.22, 1.0), "grandmaster": ((255, 196, 92), 0.2, 1.0)}


def outline(rank, n=128):
    """The stone's outline, (x, z) at n even angles."""
    seed, w, h, sq, egg, wobble, chips, _, _ = SHAPES[rank]
    rng = random.Random(seed)
    waves = [(k, wobble * rng.uniform(0.4, 1.0), rng.uniform(0, 2 * math.pi)) for k in range(2, 6)]
    cuts = [(rng.uniform(0, 2 * math.pi), rng.uniform(0.86, 0.92)) for _ in range(chips)]
    pts = []
    for i in range(n):
        a = 2 * math.pi * i / n
        c, s = math.cos(a), math.sin(a)
        r = (abs(c) ** sq + abs(s) ** sq) ** (-1 / sq)  # a superellipse: 2 an ellipse, higher squarer
        r *= 1 + sum(amp * math.cos(k * a + ph) for k, amp, ph in waves)
        for at, d in cuts:  # a chip: a flat chord off the edge
            r = min(r, d / max(0.05, math.cos(a - at)))
        x, z = r * c * w, r * s * h
        pts.append((x * (1 - egg * (0.5 - 0.5 * s)), z))
    return pts


def lens_height(rank, t):
    """The face's height over the edge at t (0 the middle, 1 the edge)."""
    _, _, _, _, _, _, _, k, thick = SHAPES[rank]
    return thick * max(0.0, 1 - t**k) ** (1 / k)


def stone_mesh(rank, mat):
    """A lens: the outline at the middle, the face domed to -Y, the back flatter to +Y."""
    rim = outline(rank)
    n, rings = len(rim), 18
    ts = [math.sin(math.pi / 2 * j / rings) for j in range(1, rings + 1)]  # denser to the edge
    verts = [(0, -lens_height(rank, 0), 0)]
    for t in ts:  # the front, from the middle out
        verts += [(x * t, -lens_height(rank, t), z * t) for x, z in rim]
    for t in reversed(ts[:-1]):  # the back, from the edge in
        verts += [(x * t, 0.6 * lens_height(rank, t), z * t) for x, z in rim]
    verts.append((0, 0.6 * lens_height(rank, 0), 0))
    count = 2 * rings - 1
    last = len(verts) - 1
    faces = [(0, 1 + (i + 1) % n, 1 + i) for i in range(n)]
    for j in range(count - 1):
        a, b = 1 + j * n, 1 + (j + 1) * n
        faces += [(a + i, a + (i + 1) % n, b + (i + 1) % n, b + i) for i in range(n)]
    a = 1 + (count - 1) * n
    faces += [(a + i, a + (i + 1) % n, last) for i in range(n)]
    obj = item_stage.mesh_object("stone", verts, faces, mat)
    obj.modifiers.new("smooth", "SUBSURF").levels = 1
    if rank == "normal":  # a river stone's lumps
        tex = bpy.data.textures.new("lumps", "CLOUDS")
        tex.noise_scale, tex.noise_depth = 0.6, 2
        disp = obj.modifiers.new("lumps", "DISPLACE")
        disp.texture, disp.strength, disp.mid_level = tex, 0.05, 0.5
        obj.modifiers.new("fine", "SUBSURF").levels = 1
    return obj


def node(nodes, kind, **inputs):
    n = nodes.new(kind)
    for key, value in inputs.items():
        n.inputs[key].default_value = value
    return n


def mix(nodes, links, a, b, factor, data_type="RGBA"):
    """b over a by factor (each a socket or a value). The Mix node's sockets by index: 0 the factor, 2 and 3 the
    floats, 6 and 7 the colours."""
    m = nodes.new("ShaderNodeMix")
    m.data_type = data_type
    ia, ib, out = (6, 7, 2) if data_type == "RGBA" else (2, 3, 0)
    for i, value in ((0, factor), (ia, a), (ib, b)):
        if isinstance(value, bpy.types.NodeSocket):
            links.new(value, m.inputs[i])
        else:
            m.inputs[i].default_value = value
    return m.outputs[out]


def veins(nodes, links, coord, scale, width):
    """Thin lines through the stone: where a distorted noise crosses its middle. 0..1."""
    noise = node(nodes, "ShaderNodeTexNoise", Scale=scale, Detail=2.0, Distortion=1.2)
    links.new(coord, noise.inputs["Vector"])
    off = node(nodes, "ShaderNodeMath")
    off.operation = "SUBTRACT"
    links.new(noise.outputs["Fac"], off.inputs[0])
    off.inputs[1].default_value = 0.5
    absolute = nodes.new("ShaderNodeMath")
    absolute.operation = "ABSOLUTE"
    links.new(off.outputs[0], absolute.inputs[0])
    ramp = node(nodes, "ShaderNodeMapRange")
    ramp.inputs["From Min"].default_value, ramp.inputs["From Max"].default_value = width, 0.0
    links.new(absolute.outputs[0], ramp.inputs["Value"])
    return ramp.outputs["Result"]


STONES = {  # rank: (dark, light, roughness, grain's bump, veins' colour, their scale and width)
    "normal": ((92, 90, 84), (150, 146, 136), 0.85, 0.35, None),
    "expert": ((44, 48, 56), (70, 74, 84), 0.42, 0.08, None),
    "master": ((22, 24, 28), (34, 36, 42), 0.14, 0.02, ((170, 172, 178), 1.6, 0.007)),
    "grandmaster": ((7, 7, 8), (12, 11, 11), 0.05, 0.0, ((220, 110, 16), 1.3, 0.009)),
}


def stone_material(rank, school, mask):
    """The stone's look, the mask's cuts painted and sunk into its face."""
    dark, light, rough, grain, vein = STONES[rank]
    fill, fill_rough, fill_metal = FILLS[rank]
    m = item_stage.material("stone_" + rank, item_stage.linear(dark), rough)
    nodes, links = m.node_tree.nodes, m.node_tree.links
    shader = nodes["Principled BSDF"]
    coord = nodes.new("ShaderNodeTexCoord").outputs["Object"]
    # The stone: a mottled ground, veins over it.
    noise = node(nodes, "ShaderNodeTexNoise", Scale=5.0, Detail=8.0, Roughness=0.6)
    links.new(coord, noise.inputs["Vector"])
    ground = mix(nodes, links, (*item_stage.linear(dark), 1), (*item_stage.linear(light), 1), noise.outputs["Fac"])
    if vein:
        rgb, scale, width = vein
        ground = mix(nodes, links, ground, (*item_stage.linear(rgb), 1), veins(nodes, links, coord, scale, width))
    # The mask, seen from the front: (x, z) to (u, v).
    xyz = nodes.new("ShaderNodeSeparateXYZ")
    links.new(coord, xyz.inputs["Vector"])
    uv = nodes.new("ShaderNodeCombineXYZ")
    links.new(xyz.outputs["X"], uv.inputs["X"])
    links.new(xyz.outputs["Z"], uv.inputs["Y"])
    place = nodes.new("ShaderNodeMapping")
    place.inputs["Location"].default_value = (0.5, 0.5, 0)
    place.inputs["Scale"].default_value = (0.5 / MASK_HALF, 0.5 / MASK_HALF, 1)
    links.new(uv.outputs["Vector"], place.inputs["Vector"])
    tex = nodes.new("ShaderNodeTexImage")
    tex.image = bpy.data.images.load(mask)
    tex.image.colorspace_settings.name = "Non-Color"
    tex.interpolation, tex.extension = "Cubic", "CLIP"
    links.new(place.outputs["Vector"], tex.inputs["Vector"])
    front = nodes.new("ShaderNodeSeparateXYZ")  # the face only: the mask goes through the stone
    links.new(nodes.new("ShaderNodeNewGeometry").outputs["Normal"], front.inputs["Vector"])
    facing = node(nodes, "ShaderNodeMapRange")
    facing.inputs["From Min"].default_value, facing.inputs["From Max"].default_value = -0.2, -0.5
    links.new(front.outputs["Y"], facing.inputs["Value"])
    parts = nodes.new("ShaderNodeSeparateColor")
    links.new(tex.outputs["Color"], parts.inputs["Color"])

    def faced(socket):
        times = nodes.new("ShaderNodeMath")
        times.operation = "MULTIPLY"
        links.new(socket, times.inputs[0])
        links.new(facing.outputs["Result"], times.inputs[1])
        return times.outputs[0]

    symbol, signs, depth = (faced(parts.outputs[c]) for c in ("Red", "Green", "Blue"))
    colour = mix(nodes, links, ground, (*item_stage.linear(fill), 1), signs)
    colour = mix(nodes, links, colour, (*item_stage.linear(SCHOOLS[school]), 1), symbol)
    links.new(colour, shader.inputs["Base Color"])
    rough_out = mix(nodes, links, rough, fill_rough, signs, "FLOAT")
    links.new(mix(nodes, links, rough_out, 0.55, symbol, "FLOAT"), shader.inputs["Roughness"])
    links.new(mix(nodes, links, 0.0, fill_metal, signs, "FLOAT"), shader.inputs["Metallic"])
    # The cuts sunk in, the grain over the face.
    fine = node(nodes, "ShaderNodeTexNoise", Scale=40.0, Detail=4.0)
    links.new(coord, fine.inputs["Vector"])
    rough_bump = node(nodes, "ShaderNodeBump", Strength=grain, Distance=0.01)
    links.new(fine.outputs["Fac"], rough_bump.inputs["Height"])
    cut = node(nodes, "ShaderNodeBump", Strength=0.8, Distance=0.03)
    cut.invert = True
    links.new(depth, cut.inputs["Height"])
    links.new(rough_bump.outputs["Normal"], cut.inputs["Normal"])
    links.new(cut.outputs["Normal"], shader.inputs["Normal"])
    return m


def inset(stone_obj, rank):
    """The grandmaster's amber in a gold bezel, high on the face."""
    _, _, h, _, _, _, _, _, _ = SHAPES[rank]
    gold = item_stage.material("bezel", item_stage.linear((255, 186, 80)), 0.22, 1.0)
    amber = item_stage.material("amber", item_stage.linear((230, 110, 12)), 0.04)
    shader = amber.node_tree.nodes["Principled BSDF"]
    shader.inputs["Emission Color"].default_value = (*item_stage.linear((255, 130, 20)), 1)
    shader.inputs["Emission Strength"].default_value = 0.35
    shader.inputs["Coat Weight"].default_value = 1.0
    z = 0.80 * h
    y = -lens_height(rank, 0.80)
    bpy.ops.mesh.primitive_torus_add(major_radius=0.13, minor_radius=0.03, location=(0, y - 0.01, z),
                                     rotation=(math.pi / 2, 0, 0))
    bezel = bpy.context.active_object
    bezel.data.materials.append(gold)
    bpy.ops.mesh.primitive_uv_sphere_add(radius=0.12, location=(0, y, z), segments=48, ring_count=24)
    bead = bpy.context.active_object
    bead.scale = (1, 0.55, 1)
    bead.data.materials.append(amber)
    for o in (bezel, bead):
        bpy.ops.object.shade_smooth()
        for c in o.users_collection:
            c.objects.unlink(o)
        item_stage.collection().objects.link(o)
        o.parent = stone_obj


def build(name, mask_dir):
    """The stone `rune_<school>_<rank>` alone in the scene."""
    _, school, rank = name.split("_")
    item_stage.clear()
    stone = stone_mesh(rank, stone_material(rank, school, os.path.join(mask_dir, name + ".png")))
    if rank == "grandmaster":
        inset(stone, rank)
    stone.rotation_euler = (math.radians(-10), 0, math.radians(14))  # leaning back a little, its right side away
    return stone


def main(argv):
    out, masks = argv[0], argv[1]
    size = int(argv[argv.index("--size") + 1]) if "--size" in argv else 512
    names = argv[argv.index("--only") + 1].split(",")
    for name in names:
        build(name, masks)
        item_stage.render(os.path.join(out, name + ".png"), size, width=2.8, elevation=8.0)


if __name__ == "__main__" and "--" in sys.argv:
    main(sys.argv[sys.argv.index("--") + 1:])
