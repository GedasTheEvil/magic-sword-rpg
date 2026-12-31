"""The spell scrolls' inventory pictures (plan spell-scroll-looks, design/magic.md Spell scrolls): one scroll per school
and rank, rolled parchment, a ribbon in the school's colour, a wax seal with the school's symbol pressed in from a
mask. Rendered by tools/spell_scrolls.py; not a game model (nothing is exported).

    CLI:  blender -b --python tools/blender/models/spell_scrolls.py -- OUT_DIR MASK_DIR [--only scroll_fire,...]
          [--size 512]: OUT_DIR/<name>.png (size x size/2), transparent background. MASK_DIR/<name>.png is the
          seal's mask, painted by tools/spell_scrolls.py: red the symbol, blue it blurred (its depth), the square over
          x and z in -SEAL_R..SEAL_R of the seal's face.
    MCP:  p = ".../tools/blender/models/spell_scrolls.py"; g = {"__file__": p, "__name__": "spell_scrolls"}
          exec(open(p).read(), g); g["build"]("scroll_fire_master", "/tmp/masks")

Blender space: Z up, the roll lying along X, the seal on its front to -Y (the camera's side), the roll turned so its
left end shows its spiral. The roll is one sheet wound round X, its loose edge lifting toward the ends.
The ranks (RANKS): normal plain rough parchment, a thin ribbon, the wax seal; expert finer parchment, a broad ribbon,
wooden rods; master vellum, gilt rods with knobs, a gilt rim round the seal; grandmaster gold rods set with amber, a
brocade ribbon, a gold seal case. A touch per school (`touch`): fire a singed edge, water damp stains, earth sand,
spirit gilt letters at the loose edge, body herbs between the turns.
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
from spell_books import prism  # noqa: E402

R_IN, R_OUT, TURNS, SHEET = 0.10, 0.36, 3.6, 0.014  # the roll's spiral, the sheet's thickness
SEAL_R = 0.33  # the seal's mask's half side (the seal a little smaller)
END = math.radians(100)  # where the sheet's loose edge lies round X (0 the back, 90 the top, 180 the front)
# The seal's wax per school (sRGB): the school's dark rim (tools/textures/spells.py SCHOOLS), spirit's darker.
WAX = {"fire": (130, 34, 14), "air": (44, 86, 140), "water": (18, 50, 112), "earth": (80, 54, 26),
       "spirit": (120, 86, 22), "mind": (76, 32, 108), "body": (112, 22, 34)}
RIBBON = dict(SCHOOLS, spirit=(222, 180, 70))  # spirit's pale yellow is lost on parchment
GOLD, AMBER = (255, 190, 88), (230, 110, 12)
# rank: the roll's length, the parchment (sRGB), its roughness, its blotches, the ribbon's width, the rods (None,
# "wood", "gilt", "gold")
RANKS = {
    "normal": (2.1, (206, 180, 128), 0.85, 0.5, 0.07, None),
    "expert": (1.86, (222, 204, 160), 0.7, 0.3, 0.2, "wood"),
    "master": (1.8, (236, 226, 198), 0.6, 0.15, 0.2, "gilt"),
    "grandmaster": (1.74, (240, 232, 212), 0.55, 0.1, 0.24, "gold"),
}


def spiral(t):
    """(angle, radius) of the sheet at t, 0 its inner edge, 1 its loose edge."""
    a = END - 2 * math.pi * TURNS * (1 - t)
    return a, R_IN + (R_OUT - R_IN) * t


def roll_mesh(rank, mat):
    """The sheet wound round X, given its thickness; its loose edge lifts more toward the ends. UV: (t, x)."""
    length = RANKS[rank][0]
    nt, nx, flap = 360, 48, 24
    rows = []  # (t, angle, radius) along the sheet; the flap goes on past the spiral's end, lifting
    for i in range(nt + 1):
        t = i / nt
        rows.append((t, *spiral(t), 0.0))
    for i in range(1, flap + 1):
        s = i / flap
        rows.append((1 + 0.06 * s, END + 0.5 * s, R_OUT + 0.01 * s, s * s))
    verts, uvs = [], []
    for k in range(nx + 1):
        x = -length / 2 + length * k / nx
        lift = 0.12 * (abs(x) / (length / 2)) ** 1.5
        for t, a, r, s in rows:
            r = r + lift * s
            verts.append((x, r * math.cos(a), r * math.sin(a)))
            uvs.append((t, k / nx))
    m = len(rows)
    faces = [(k * m + i, k * m + i + 1, (k + 1) * m + i + 1, (k + 1) * m + i) for k in range(nx) for i in range(m - 1)]
    obj = item_stage.mesh_object("roll", verts, faces, mat)
    uv = obj.data.uv_layers.new(name="UVMap")
    for poly in obj.data.polygons:
        for li in poly.loop_indices:
            uv.data[li].uv = uvs[obj.data.loops[li].vertex_index]
    solid = obj.modifiers.new("sheet", "SOLIDIFY")
    solid.thickness, solid.offset = SHEET, 0
    return obj


def parchment(school, rank):
    """The sheet: parchment or vellum, its blotches, the school's touch (`touch`)."""
    _, rgb, rough, blotch, _, _ = RANKS[rank]
    m = item_stage.material("parchment", item_stage.linear(rgb), rough)
    nodes, links = m.node_tree.nodes, m.node_tree.links
    shader = nodes["Principled BSDF"]
    coord = nodes.new("ShaderNodeTexCoord")
    obj = coord.outputs["Object"]
    noise = node(nodes, "ShaderNodeTexNoise", Scale=3.0, Detail=6.0, Roughness=0.6)
    links.new(obj, noise.inputs["Vector"])
    dark = tuple(c * (1 - 0.3 * blotch) for c in rgb)
    colour = mix(nodes, links, (*item_stage.linear(dark), 1), (*item_stage.linear(rgb), 1), noise.outputs["Fac"])
    uv = nodes.new("ShaderNodeSeparateXYZ")
    links.new(nodes.new("ShaderNodeUVMap").outputs["UV"], uv.inputs["Vector"])
    roughness, metal = rough, 0.0

    def ramp(socket, lo, hi):
        r = node(nodes, "ShaderNodeMapRange")
        r.inputs["From Min"].default_value, r.inputs["From Max"].default_value = lo, hi
        links.new(socket, r.inputs["Value"])
        return r.outputs["Result"]

    def times(a, b):
        t = nodes.new("ShaderNodeMath")
        t.operation = "MULTIPLY"
        for i, v in enumerate((a, b)):
            if isinstance(v, bpy.types.NodeSocket):
                links.new(v, t.inputs[i])
            else:
                t.inputs[i].default_value = v
        return t.outputs[0]

    def plus(a, b):
        t = nodes.new("ShaderNodeMath")
        t.operation = "MAXIMUM"
        links.new(a, t.inputs[0])
        links.new(b, t.inputs[1])
        return t.outputs[0]

    ends = nodes.new("ShaderNodeMath")  # 0 in the middle of the roll, 1 at its ends
    ends.operation = "ABSOLUTE"
    half = nodes.new("ShaderNodeMath")
    half.operation = "MULTIPLY_ADD"
    links.new(uv.outputs["Y"], half.inputs[0])
    half.inputs[1].default_value, half.inputs[2].default_value = 2.0, -1.0
    links.new(half.outputs[0], ends.inputs[0])
    # The edges browned a little: the loose edge, the ends.
    edge = plus(ramp(uv.outputs["X"], 0.97, 1.06), ramp(ends.outputs[0], 0.9, 1.0))
    brown = tuple(c * 0.72 for c in rgb)
    colour = mix(nodes, links, colour, (*item_stage.linear(brown), 1), times(edge, noise.outputs["Fac"]))
    if school == "fire":  # singed: the loose edge and the ends burnt brown to black, ragged
        burn = plus(ramp(uv.outputs["X"], 0.95, 1.04), ramp(ends.outputs[0], 0.88, 1.0))
        jag = node(nodes, "ShaderNodeTexNoise", Scale=18.0, Detail=4.0)
        links.new(obj, jag.inputs["Vector"])
        burn = ramp(times(burn, plus(jag.outputs["Fac"], burn)), 0.25, 0.7)
        singe = mix(nodes, links, (*item_stage.linear((96, 52, 22)), 1), (*item_stage.linear((26, 16, 10)), 1),
                    ramp(burn, 0.5, 1.0))
        colour = mix(nodes, links, colour, singe, burn)
    if school == "water":  # damp stains: soft blotches, a darker tide line round each
        wet = node(nodes, "ShaderNodeTexNoise", Scale=4.5, Detail=2.0)
        links.new(obj, wet.inputs["Vector"])
        stain = times(ramp(wet.outputs["Fac"], 0.58, 0.64), 0.6)
        tide = times(ramp(wet.outputs["Fac"], 0.56, 0.59), ramp(wet.outputs["Fac"], 0.63, 0.6))
        colour = mix(nodes, links, colour, (*item_stage.linear(tuple(c * 0.8 for c in rgb)), 1), stain)
        colour = mix(nodes, links, colour, (*item_stage.linear(tuple(c * 0.62 for c in rgb)), 1), times(tide, 0.7))
    if school == "earth":  # sand: fine grains on the sheet
        grains = node(nodes, "ShaderNodeTexNoise", Scale=90.0, Detail=1.0)
        links.new(obj, grains.inputs["Vector"])
        colour = mix(nodes, links, colour, (*item_stage.linear((150, 116, 70)), 1), ramp(grains.outputs["Fac"], 0.6, 0.64))
    if school == "spirit":  # gilt letters at the loose edge: rows of small marks
        marks = node(nodes, "ShaderNodeTexBrick", Scale=1.0, **{"Mortar Size": 0.25})
        stretch = nodes.new("ShaderNodeCombineXYZ")
        lines = nodes.new("ShaderNodeMath")
        lines.operation = "MULTIPLY"
        links.new(uv.outputs["X"], lines.inputs[0])
        lines.inputs[1].default_value = 260.0
        across = nodes.new("ShaderNodeMath")
        across.operation = "MULTIPLY"
        links.new(uv.outputs["Y"], across.inputs[0])
        across.inputs[1].default_value = 90.0
        links.new(across.outputs[0], stretch.inputs["X"])
        links.new(lines.outputs[0], stretch.inputs["Y"])
        links.new(stretch.outputs["Vector"], marks.inputs["Vector"])
        jitter = node(nodes, "ShaderNodeTexNoise", Scale=40.0)
        links.new(stretch.outputs["Vector"], jitter.inputs["Vector"])
        letter = times(ramp(marks.outputs["Fac"], 0.5, 0.4), ramp(jitter.outputs["Fac"], 0.42, 0.5))
        band = times(ramp(uv.outputs["X"], 0.985, 1.0), ramp(ends.outputs[0], 0.85, 0.75))
        gilt = times(letter, band)
        colour = mix(nodes, links, colour, (*item_stage.linear(GOLD), 1), gilt)
        roughness = mix(nodes, links, rough, 0.3, gilt, "FLOAT")
        metal = gilt
    links.new(colour, shader.inputs["Base Color"])
    if isinstance(roughness, bpy.types.NodeSocket):
        links.new(roughness, shader.inputs["Roughness"])
    if isinstance(metal, bpy.types.NodeSocket):
        links.new(metal, shader.inputs["Metallic"])
    fine = node(nodes, "ShaderNodeTexNoise", Scale=50.0, Detail=4.0)
    links.new(obj, fine.inputs["Vector"])
    bump = node(nodes, "ShaderNodeBump", Strength=0.15 + 0.3 * blotch, Distance=0.005)
    links.new(fine.outputs["Fac"], bump.inputs["Height"])
    links.new(bump.outputs["Normal"], shader.inputs["Normal"])
    return m


def tube(name, x0, x1, r, mat, n=48, bevel=0.0, y=0.0, z=0.0):
    """A cylinder along X, closed."""
    rim = [(r * math.cos(2 * math.pi * i / n), r * math.sin(2 * math.pi * i / n)) for i in range(n)]
    verts = [(x0, y + a, z + b) for a, b in rim] + [(x1, y + a, z + b) for a, b in rim]
    faces = [(i, n + i, n + (i + 1) % n, (i + 1) % n) for i in range(n)]
    faces += [tuple(range(n)), tuple(reversed(range(n, 2 * n)))]
    obj = item_stage.mesh_object(name, verts, faces, mat)
    if bevel:
        b = obj.modifiers.new("soft", "BEVEL")
        b.width, b.segments, b.limit_method = bevel, 3, "ANGLE"
    return obj


def sphere(name, at, r, mat, scale=(1, 1, 1)):
    bpy.ops.mesh.primitive_uv_sphere_add(radius=r, location=at, segments=32, ring_count=16)
    obj = bpy.context.active_object
    obj.scale = scale
    return adopt(obj, mat)


def adopt(obj, mat):
    """An operator's new object into the stage, smooth."""
    obj.data.materials.append(mat)
    bpy.ops.object.shade_smooth()
    for c in obj.users_collection:
        c.objects.unlink(obj)
    item_stage.collection().objects.link(obj)
    return obj


def amber():
    m = item_stage.material("amber", item_stage.linear(AMBER), 0.04)
    shader = m.node_tree.nodes["Principled BSDF"]
    shader.inputs["Emission Color"].default_value = (*item_stage.linear((255, 130, 20)), 1)
    shader.inputs["Emission Strength"].default_value = 0.35
    shader.inputs["Coat Weight"].default_value = 1.0
    return m


def rods(rank):
    """The rods through the roll, their knobs out at both ends."""
    length, _, _, _, _, kind = RANKS[rank]
    if kind is None:
        return
    mat = {"wood": item_stage.material("rod", item_stage.linear((112, 72, 40)), 0.55),
           "gilt": item_stage.material("gilt", item_stage.linear(GOLD), 0.3, 1.0),
           "gold": item_stage.material("gold", item_stage.linear(GOLD), 0.2, 1.0)}[kind]
    reach = length / 2 + 0.1
    tube("rod", -reach, reach, 0.07, mat, bevel=0.01)
    for side in (-1, 1):
        x = side * (reach + 0.06)
        if kind == "wood":
            sphere("knob", (x, 0, 0), 0.1, mat, (0.8, 1, 1))
        else:
            tube("collar", side * reach - 0.03, side * reach + 0.03, 0.12, mat, bevel=0.015)
            sphere("knob", (x + side * 0.02, 0, 0), 0.12, mat, (0.9, 1, 1))
        if kind == "gold":  # a stone set in the knob, to the front, and one in its end
            sphere("stone", (x + side * 0.02, -0.11, 0), 0.06, amber(), (1, 0.6, 1))
            sphere("stone", (x + side * 0.12, 0, 0), 0.06, amber(), (0.6, 1, 1))


def ribbon(school, rank):
    """The ribbon round the middle, its two tails hanging from under the seal."""
    width, brocade = RANKS[rank][4], rank == "grandmaster"
    m = item_stage.material("ribbon", item_stage.linear(RIBBON[school]), 0.4)
    if brocade:  # gold thread woven in a pattern
        nodes, links = m.node_tree.nodes, m.node_tree.links
        shader = nodes["Principled BSDF"]
        weave = node(nodes, "ShaderNodeTexWave", Scale=26.0, Distortion=4.0, Detail=1.0)
        weave.wave_type = "RINGS"
        links.new(nodes.new("ShaderNodeTexCoord").outputs["Object"], weave.inputs["Vector"])
        thread = node(nodes, "ShaderNodeMapRange")
        thread.inputs["From Min"].default_value, thread.inputs["From Max"].default_value = 0.7, 0.8
        links.new(weave.outputs["Fac"], thread.inputs["Value"])
        links.new(mix(nodes, links, (*item_stage.linear(RIBBON[school]), 1), (*item_stage.linear(GOLD), 1),
                      thread.outputs["Result"]), shader.inputs["Base Color"])
        links.new(thread.outputs["Result"], shader.inputs["Metallic"])
    tube("ribbon", -width / 2, width / 2, R_OUT + SHEET + 0.006, m, n=96, bevel=0.004)
    y = -(R_OUT + SHEET + 0.02)
    for side in (-1, 1):
        x = side * 0.03
        pts = [(x - width / 2, -0.05), (x + width / 2, -0.05), (x + side * 0.12 + width / 2, -0.52),
               (x + side * 0.12, -0.47), (x + side * 0.12 - width / 2, -0.52)]
        if side < 0:
            pts = [(-a, b) for a, b in pts][::-1]
        prism("tail", pts, y - 0.008, y, m)


def seal(school, rank, mask):
    """The wax seal on the front, the mask's symbol pressed in, lighter than the wax; a gilt rim (master), a gold case
    (grandmaster)."""
    rng = random.Random(sum(map(ord, school)))
    y0 = -(R_OUT + SHEET + 0.03)
    r, n = SEAL_R * 0.92, 72
    waves = [(k, rng.uniform(0.01, 0.025), rng.uniform(0, 2 * math.pi)) for k in (3, 5, 7)]
    rim = [(r * (1 + sum(a * math.cos(k * t + p) for k, a, p in waves)) * math.cos(t),
            r * (1 + sum(a * math.cos(k * t + p) for k, a, p in waves)) * math.sin(t))
           for t in (2 * math.pi * i / n for i in range(n))]
    m = item_stage.material("wax", item_stage.linear(WAX[school]), 0.32)
    nodes, links = m.node_tree.nodes, m.node_tree.links
    shader = nodes["Principled BSDF"]
    coord = nodes.new("ShaderNodeTexCoord").outputs["Object"]
    xyz = nodes.new("ShaderNodeSeparateXYZ")
    links.new(coord, xyz.inputs["Vector"])
    uv = nodes.new("ShaderNodeCombineXYZ")
    links.new(xyz.outputs["X"], uv.inputs["X"])
    links.new(xyz.outputs["Z"], uv.inputs["Y"])
    place = nodes.new("ShaderNodeMapping")
    place.inputs["Location"].default_value = (0.5, 0.5, 0)
    place.inputs["Scale"].default_value = (0.5 / SEAL_R, 0.5 / SEAL_R, 1)
    links.new(uv.outputs["Vector"], place.inputs["Vector"])
    tex = nodes.new("ShaderNodeTexImage")
    tex.image = bpy.data.images.load(mask)
    tex.image.colorspace_settings.name = "Non-Color"
    tex.interpolation, tex.extension = "Cubic", "CLIP"
    links.new(place.outputs["Vector"], tex.inputs["Vector"])
    parts = nodes.new("ShaderNodeSeparateColor")
    links.new(tex.outputs["Color"], parts.inputs["Color"])
    light = tuple(min(255, c * 0.6 + 100) for c in SCHOOLS[school])
    links.new(mix(nodes, links, (*item_stage.linear(WAX[school]), 1), (*item_stage.linear(light), 1),
                  parts.outputs["Red"]), shader.inputs["Base Color"])
    press = node(nodes, "ShaderNodeBump", Strength=0.9, Distance=0.02)
    press.invert = True
    links.new(parts.outputs["Blue"], press.inputs["Height"])
    links.new(press.outputs["Normal"], shader.inputs["Normal"])
    # A flat disc, its front domed a little: the rim at y0, the face out to -0.06.
    rings = 8
    verts = [(0, y0 - 0.07, 0)]
    for j in range(rings, 0, -1):
        s = j / rings
        verts += [(x * s, y0 - 0.03 - 0.035 * (1 - s * s), z * s) for x, z in rim]
    verts += [(x, y0 + 0.02, z) for x, z in rim]
    faces = [(0, 1 + i, 1 + (i + 1) % n) for i in range(n)]
    for j in range(rings):
        a, b = 1 + j * n, 1 + (j + 1) * n
        faces += [(a + i, b + i, b + (i + 1) % n, a + (i + 1) % n) for i in range(n)]
    item_stage.mesh_object("seal", verts, faces, m)
    if rank in ("master", "grandmaster"):
        gold = item_stage.material("gilt", item_stage.linear(GOLD), 0.26, 1.0)
        bpy.ops.mesh.primitive_torus_add(major_radius=r + 0.03, minor_radius=0.03 if rank == "master" else 0.045,
                                         location=(0, y0 - 0.035, 0), rotation=(math.pi / 2, 0, 0),
                                         major_segments=72, minor_segments=16)
        adopt(bpy.context.active_object, gold)
    if rank == "grandmaster":  # the case: a gold back plate standing out round the seal, four ambers on it
        gold = item_stage.material("gold", item_stage.linear(GOLD), 0.2, 1.0)
        bpy.ops.mesh.primitive_cylinder_add(radius=r + 0.1, depth=0.04, location=(0, y0 + 0.0, 0),
                                            rotation=(math.pi / 2, 0, 0), vertices=72)
        case = adopt(bpy.context.active_object, gold)
        case.modifiers.new("soft", "BEVEL").width = 0.012
        for k in range(4):
            t = math.pi / 4 + k * math.pi / 2
            sphere("stone", ((r + 0.07) * math.cos(t), y0 - 0.03, (r + 0.07) * math.sin(t)), 0.035, amber(),
                   (1, 0.6, 1))


def herbs(rank):
    """Body's dried herbs between the turns, poking out at both ends."""
    length = RANKS[rank][0]
    rng = random.Random(5)
    green = item_stage.material("herb", item_stage.linear((96, 112, 52)), 0.8)
    for side in (-1, 1):
        for _ in range(5):
            t = rng.uniform(0.35, 0.9)
            a, r = spiral(t)
            r += (R_OUT - R_IN) / TURNS / 2
            leaf = sphere("herb", (side * (length / 2 + 0.05), r * math.cos(a), r * math.sin(a)), 0.07, green,
                          (1.6, 0.25, 0.5))
            leaf.rotation_euler = (rng.uniform(-0.8, 0.8), rng.uniform(-0.4, 0.4), side * rng.uniform(0.2, 0.6))


def build(name, mask_dir):
    """The scroll `scroll_<school>[_<rank>]` alone in the scene, posed."""
    item_stage.clear()
    parts = name.split("_")
    rank = parts[-1] if parts[-1] in RANKS else "normal"
    school = parts[-2] if rank != "normal" else parts[-1]
    before = set(item_stage.collection().objects)
    roll_mesh(rank, parchment(school, rank))
    rods(rank)
    ribbon(school, rank)
    seal(school, rank, os.path.join(mask_dir, name + ".png"))
    if school == "body":
        herbs(rank)
    pose = bpy.data.objects.new("pose", None)
    item_stage.collection().objects.link(pose)
    for o in list(item_stage.collection().objects):
        if o is not pose and o.parent is None and o not in before:
            o.parent = pose
    pose.rotation_euler = (0, 0, math.radians(24))  # the left end to the camera
    return pose


def main(argv):
    out, masks = argv[0], argv[1]
    size = int(argv[argv.index("--size") + 1]) if "--size" in argv else 512
    names = argv[argv.index("--only") + 1].split(",")
    for name in names:
        build(name, masks)
        item_stage.render(os.path.join(out, name + ".png"), size, width=2.8, elevation=24.0, height=size // 2)


if __name__ == "__main__" and "--" in sys.argv:
    main(sys.argv[sys.argv.index("--") + 1:])
