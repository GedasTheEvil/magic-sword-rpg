"""The spell books' inventory pictures (plan spell-book-looks, design/magic.md Learning): one binding per rank, the
leather in the school's colour, the school's symbol on the cover. Rendered by tools/spell_books.py; not a game model
(nothing is exported).

    CLI:  blender -b --python tools/blender/models/spell_books.py -- OUT_DIR MASK_DIR [--only book_fire_expert,...]
          [--size 512]: OUT_DIR/<name>.png, transparent background. MASK_DIR/<name>.png is the front cover's mask,
          painted by tools/spell_books.py: red the symbol, green the tooled lines, blue the symbol blurred (its
          depth), the picture over the cover's x in -W/2..W/2 and z in -H/2..H/2.
    MCP:  p = ".../tools/blender/models/spell_books.py"; g = {"__file__": p, "__name__": "spell_books"}
          exec(open(p).read(), g); g["build"]("book_fire_master", "/tmp/masks")

Blender space: Z up, the book closed and upright, its front cover to -Y (the camera's side), the spine at -X; the
book turns its spine a little to the camera, seen from above, so the spine and the page block's top show.
The ranks (the binding): normal plain worn leather, the symbol pressed in and painted, a strap with a wooden toggle;
expert better leather, raised bands on the spine, silver corners, the symbol inlaid in silver, a blind-tooled frame;
master tooled leather, gilt frame lines, gilt corners and bands, a clasp, gilt page edges; grandmaster a treasure
binding: a gold frame with amber in gold bosses, the symbol in gold relief, two clasps.
"""

import math
import os
import sys

import bpy

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import item_stage  # noqa: E402
from item_stage import mix, node  # noqa: E402

W, H, T, BOARD = 1.30, 1.80, 0.40, 0.05  # the cover's width and height, the book's thickness, a board's
SQUARE = 0.04  # how far the boards stand over the page block
# A school's leather (sRGB, muted), the paint of its pressed symbol on a normal book.
LEATHER = {
    "fire": ((168, 54, 24), (250, 172, 96)),
    "air": ((72, 112, 152), (226, 240, 252)),
    "water": ((30, 62, 132), (130, 190, 250)),
    "earth": ((108, 74, 40), (232, 204, 150)),
    "spirit": ((226, 210, 160), (150, 100, 28)),
    "mind": ((92, 46, 124), (220, 180, 245)),
    "body": ((124, 24, 40), (250, 150, 150)),
}
# rank: the leather's roughness, its grain, how worn (mixed to a dull brown), the pages
RANKS = {
    "normal": (0.78, 0.5, 0.22, (206, 190, 152)),
    "expert": (0.58, 0.3, 0.06, (226, 214, 184)),
    "master": (0.48, 0.25, 0.0, None),
    "grandmaster": (0.42, 0.2, 0.0, None),
}
SILVER, GOLD = (212, 214, 220), (255, 190, 88)
# Spirit's leather is pale: gilt and silver do not show on it, darker metals do.
DARK_METAL = {"silver": (96, 98, 106), "gold": (150, 96, 34)}


def metal(school, kind):
    rgb = DARK_METAL[kind] if school == "spirit" else (SILVER if kind == "silver" else GOLD)
    return item_stage.material(kind, item_stage.linear(rgb), 0.26 if kind == "gold" else 0.3, 1.0)


def box(name, x0, x1, y0, y1, z0, z1, mat, bevel=0.012):
    verts = [(x, y, z) for x in (x0, x1) for y in (y0, y1) for z in (z0, z1)]
    faces = [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)]
    obj = item_stage.mesh_object(name, verts, faces, mat, smooth=False)
    if bevel:
        b = obj.modifiers.new("soft", "BEVEL")
        b.width, b.segments = bevel, 3
        b.harden_normals = False
        for p in obj.data.polygons:
            p.use_smooth = True
    return obj


def ring(name, cx, cy, rx, ry, z0, z1, mat, n=48, bevel=0.0):
    """An upright elliptic cylinder round (cx, cy)."""
    rim = [(cx + rx * math.cos(2 * math.pi * i / n), cy + ry * math.sin(2 * math.pi * i / n)) for i in range(n)]
    verts = [(x, y, z0) for x, y in rim] + [(x, y, z1) for x, y in rim]
    faces = [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)]
    faces += [tuple(reversed(range(n))), tuple(range(n, 2 * n))]
    obj = item_stage.mesh_object(name, verts, faces, mat)
    if bevel:
        b = obj.modifiers.new("soft", "BEVEL")
        b.width, b.segments, b.limit_method = bevel, 3, "ANGLE"
    return obj


def prism(name, pts, y0, y1, mat):
    """A flat plate on the front cover: the (x, z) outline from y0 out to y1."""
    n = len(pts)
    verts = [(x, y0, z) for x, z in pts] + [(x, y1, z) for x, z in pts]
    faces = [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)]
    faces += [tuple(range(n)), tuple(reversed(range(n, 2 * n)))]
    obj = item_stage.mesh_object(name, verts, faces, mat, smooth=False)
    b = obj.modifiers.new("soft", "BEVEL")
    b.width, b.segments, b.limit_method = 0.006, 2, "ANGLE"
    return obj


def cabochon(name, x, y, z, r, mat):
    bpy.ops.mesh.primitive_uv_sphere_add(radius=r, location=(x, y, z), segments=32, ring_count=16)
    obj = bpy.context.active_object
    obj.scale = (1, 0.5, 1)
    obj.data.materials.append(mat)
    bpy.ops.object.shade_smooth()
    for c in obj.users_collection:
        c.objects.unlink(obj)
    item_stage.collection().objects.link(obj)
    return obj


def leather_material(school, rank, mask):
    """The leather, the cover's mask painted and pressed into the front."""
    rough, grain, worn, _ = RANKS[rank]
    hide, paint = LEATHER[school]
    base = tuple(c * (1 - worn) + d * worn for c, d in zip(hide, (110, 92, 70)))
    m = item_stage.material("leather", item_stage.linear(base), rough)
    nodes, links = m.node_tree.nodes, m.node_tree.links
    shader = nodes["Principled BSDF"]
    tc = nodes.new("ShaderNodeTexCoord")
    coord = tc.outputs["Object"]
    noise = node(nodes, "ShaderNodeTexNoise", Scale=4.0, Detail=6.0, Roughness=0.6)
    links.new(coord, noise.inputs["Vector"])
    dark = tuple(c * 0.72 for c in base)
    light = tuple(min(255, c * 1.12) for c in base)
    ground = mix(nodes, links, (*item_stage.linear(dark), 1), (*item_stage.linear(light), 1), noise.outputs["Fac"])
    # The mask, seen from the front: (x, z) to (u, v).
    xyz = nodes.new("ShaderNodeSeparateXYZ")
    links.new(coord, xyz.inputs["Vector"])
    uv = nodes.new("ShaderNodeCombineXYZ")
    links.new(xyz.outputs["X"], uv.inputs["X"])
    links.new(xyz.outputs["Z"], uv.inputs["Y"])
    place = nodes.new("ShaderNodeMapping")
    place.inputs["Location"].default_value = (0.5, 0.5, 0)
    place.inputs["Scale"].default_value = (1 / W, 1 / H, 1)
    links.new(uv.outputs["Vector"], place.inputs["Vector"])
    tex = nodes.new("ShaderNodeTexImage")
    tex.image = bpy.data.images.load(mask)
    tex.image.colorspace_settings.name = "Non-Color"
    tex.interpolation, tex.extension = "Cubic", "CLIP"
    links.new(place.outputs["Vector"], tex.inputs["Vector"])
    front = nodes.new("ShaderNodeSeparateXYZ")  # the front cover only: the mask goes through the book
    links.new(tc.outputs["Normal"], front.inputs["Vector"])
    facing = node(nodes, "ShaderNodeMapRange")
    facing.inputs["From Min"].default_value, facing.inputs["From Max"].default_value = -0.6, -0.9
    links.new(front.outputs["Y"], facing.inputs["Value"])
    parts = nodes.new("ShaderNodeSeparateColor")
    links.new(tex.outputs["Color"], parts.inputs["Color"])

    def faced(socket):
        times = nodes.new("ShaderNodeMath")
        times.operation = "MULTIPLY"
        links.new(socket, times.inputs[0])
        links.new(facing.outputs["Result"], times.inputs[1])
        return times.outputs[0]

    symbol, lines, depth = (faced(parts.outputs[c]) for c in ("Red", "Green", "Blue"))
    metal_kind = {"normal": None, "expert": "silver", "master": "gold", "grandmaster": "gold"}[rank]
    if metal_kind:
        sym_rgb = DARK_METAL[metal_kind] if school == "spirit" else (SILVER if metal_kind == "silver" else GOLD)
        sym_rough, sym_metal = (0.35, 0.5) if metal_kind == "silver" else (0.3, 1.0)  # full metal silver greys
    else:
        sym_rgb, sym_rough, sym_metal = paint, 0.7, 0.0
    # The tooled lines: gilt on a master book, blind (darker leather) on the others.
    gilt = rank == "master"
    line_rgb = (DARK_METAL["gold"] if school == "spirit" else GOLD) if gilt else tuple(c * 0.55 for c in base)
    colour = mix(nodes, links, ground, (*item_stage.linear(line_rgb), 1), lines)
    colour = mix(nodes, links, colour, (*item_stage.linear(sym_rgb), 1), symbol)
    links.new(colour, shader.inputs["Base Color"])
    r = mix(nodes, links, rough, 0.3 if gilt else rough, lines, "FLOAT")
    links.new(mix(nodes, links, r, sym_rough, symbol, "FLOAT"), shader.inputs["Roughness"])
    met = mix(nodes, links, 0.0, 1.0 if gilt else 0.0, lines, "FLOAT")
    links.new(mix(nodes, links, met, sym_metal, symbol, "FLOAT"), shader.inputs["Metallic"])
    # The grain, the lines pressed in, the symbol pressed in (raised in relief on a grandmaster book).
    fine = node(nodes, "ShaderNodeTexNoise", Scale=60.0, Detail=4.0)
    links.new(coord, fine.inputs["Vector"])
    grain_bump = node(nodes, "ShaderNodeBump", Strength=grain, Distance=0.01)
    links.new(fine.outputs["Fac"], grain_bump.inputs["Height"])
    line_bump = node(nodes, "ShaderNodeBump", Strength=0.6, Distance=0.01)
    line_bump.invert = True
    links.new(lines, line_bump.inputs["Height"])
    links.new(grain_bump.outputs["Normal"], line_bump.inputs["Normal"])
    sym_bump = node(nodes, "ShaderNodeBump", Strength={"expert": 0.3}.get(rank, 0.9), Distance=0.03)
    sym_bump.invert = rank != "grandmaster"
    links.new(depth, sym_bump.inputs["Height"])
    links.new(line_bump.outputs["Normal"], sym_bump.inputs["Normal"])
    links.new(sym_bump.outputs["Normal"], shader.inputs["Normal"])
    return m


def pages_material(school, rank):
    """The page block's edges: stacked pages, yellowed paper or gilt."""
    paper = RANKS[rank][3]
    if paper:
        m = item_stage.material("pages", item_stage.linear(paper), 0.85)
        dark = tuple(c * 0.78 for c in paper)
    else:
        rgb = DARK_METAL["gold"] if school == "spirit" else GOLD
        m = item_stage.material("pages", item_stage.linear(rgb), 0.32, 1.0)
        dark = tuple(c * 0.8 for c in rgb)
    nodes, links = m.node_tree.nodes, m.node_tree.links
    coord = nodes.new("ShaderNodeTexCoord").outputs["Object"]
    wave = node(nodes, "ShaderNodeTexWave", Scale=60.0, Distortion=2.0, Detail=2.0)
    wave.bands_direction = "Y"
    links.new(coord, wave.inputs["Vector"])
    base = nodes["Principled BSDF"].inputs["Base Color"].default_value[:]
    colour = mix(nodes, links, (*item_stage.linear(dark), 1), base, wave.outputs["Fac"])
    links.new(colour, nodes["Principled BSDF"].inputs["Base Color"])
    bump = node(nodes, "ShaderNodeBump", Strength=0.25, Distance=0.004)
    links.new(wave.outputs["Fac"], bump.inputs["Height"])
    links.new(bump.outputs["Normal"], nodes["Principled BSDF"].inputs["Normal"])
    return m


def strap(z, rank, school, hide):
    """A strap from the back over the fore-edge onto the front: a wooden toggle on a normal book, a clasp above."""
    x1, front = W / 2, -T / 2
    half = 0.09
    band = item_stage.material("strap", item_stage.linear(tuple(c * 0.6 for c in hide)), 0.7)
    box("strap_front", x1 - 0.36, x1 + 0.01, front - 0.014, front + 0.004, z - half, z + half, band, 0.006)
    box("strap_edge", x1 - 0.004, x1 + 0.018, front - 0.014, T / 2 + 0.014, z - half, z + half, band, 0.006)
    if rank == "normal":
        wood = item_stage.material("toggle", item_stage.linear((150, 112, 68)), 0.7)
        bar = ring("toggle", 0, 0, 0.04, 0.04, -0.16, 0.16, wood, 16, bevel=0.015)
        bar.location = (x1 - 0.31, front - 0.05, z)
        return
    gold = metal(school, "gold")
    prism("clasp", [(x1 - 0.34, z - 0.1), (x1 - 0.2, z - 0.1), (x1 - 0.14, z), (x1 - 0.2, z + 0.1), (x1 - 0.34, z + 0.1)],
          front - 0.032, front - 0.004, gold)
    cabochon("clasp_pin", x1 - 0.27, front - 0.034, z, 0.03, gold)


def corners(school, kind, size):
    """Metal corners on the front cover's two outer corners."""
    mat = metal(school, kind)
    x1, z1, y = W / 2 + 0.006, H / 2 + 0.006, -T / 2
    for sz in (1, -1):
        prism("corner", [(x1, sz * z1), (x1 - size, sz * z1), (x1, sz * (z1 - size))], y - 0.016, y + 0.004, mat)


def spine_bands(count, mat):
    span = H * 0.72
    for k in range(count):
        z = -span / 2 + span * k / (count - 1)
        ring("band", -W / 2, 0, 0.118, T / 2 + 0.014, z - 0.03, z + 0.03, mat, bevel=0.012)


def treasure(school):
    """The grandmaster's gold frame round the cover, a boss with an amber at each corner and mid side."""
    gold = metal(school, "gold")
    amber = item_stage.material("amber", item_stage.linear((230, 110, 12)), 0.04)
    shader = amber.node_tree.nodes["Principled BSDF"]
    shader.inputs["Emission Color"].default_value = (*item_stage.linear((255, 130, 20)), 1)
    shader.inputs["Emission Strength"].default_value = 0.3
    shader.inputs["Coat Weight"].default_value = 1.0
    y, out = -T / 2, 0.026
    x0, x1, z0, z1, bar = -W / 2 + 0.06, W / 2 - 0.03, -H / 2 + 0.04, H / 2 - 0.04, 0.08
    for name, a, b, c, d in (("top", x0, x1, z1 - bar, z1), ("bottom", x0, x1, z0, z0 + bar),
                             ("left", x0, x0 + bar, z0, z1), ("right", x1 - bar, x1, z0, z1)):
        box("frame_" + name, a, b, y - out, y + 0.004, c, d, gold, 0.01)
    for x, z in ((x0, z0), (x1, z0), (x0, z1), (x1, z1), ((x0 + x1) / 2, z0), ((x0 + x1) / 2, z1)):
        cx, cz = x + (bar / 2 if x == x0 else -bar / 2 if x == x1 else 0), z + (bar / 2 if z == z0 else -bar / 2)
        box("boss", cx - 0.08, cx + 0.08, y - out - 0.014, y - out + 0.004, cz - 0.08, cz + 0.08, gold, 0.02)
        cabochon("amber", cx, y - out - 0.016, cz, 0.055, amber)


def build(name, mask_dir):
    """The book `book_<school>_<rank>` alone in the scene, under an empty that poses it."""
    item_stage.clear()
    return book(name, mask_dir)


def book(name, mask_dir):
    """The book `book_<school>_<rank>` added to the scene (also the party bar's spellbook icon, tools/blender/models/
    ui_icons.py), under an empty that poses it."""
    _, school, rank = name.split("_")
    before = set(item_stage.collection().objects)
    hide = LEATHER[school][0]
    leather = leather_material(school, rank, os.path.join(mask_dir, name + ".png"))
    x0, x1, y, z = -W / 2, W / 2, T / 2, H / 2
    box("front", x0, x1, -y, -y + BOARD, -z, z, leather)
    box("back", x0, x1, y - BOARD, y, -z, z, leather)
    box("pages", x0 + 0.02, x1 - SQUARE, -y + BOARD - 0.002, y - BOARD + 0.002, -z + SQUARE, z - SQUARE,
        pages_material(school, rank), 0.004)
    ring("spine", x0, 0, 0.10, y, -z, z, leather, bevel=0.012)
    if rank == "normal":
        strap(0.0, rank, school, hide)
    if rank == "expert":
        spine_bands(3, leather)
        corners(school, "silver", 0.26)
    if rank == "master":
        spine_bands(4, metal(school, "gold"))
        corners(school, "gold", 0.3)
        strap(0.0, rank, school, hide)
    if rank == "grandmaster":
        spine_bands(5, metal(school, "gold"))
        treasure(school)
        for zz in (-0.45, 0.45):
            strap(zz, rank, school, hide)
    pose = bpy.data.objects.new("pose", None)
    item_stage.collection().objects.link(pose)
    for o in list(item_stage.collection().objects):
        if o is not pose and o.parent is None and o not in before:
            o.parent = pose
    pose.rotation_euler = (0, 0, math.radians(22))  # upright, the spine turned to the camera; seen from above
    return pose


def main(argv):
    out, masks = argv[0], argv[1]
    size = int(argv[argv.index("--size") + 1]) if "--size" in argv else 512
    names = argv[argv.index("--only") + 1].split(",")
    for name in names:
        build(name, masks)
        item_stage.render(os.path.join(out, name + ".png"), size, width=2.6, elevation=22.0)


if __name__ == "__main__" and "--" in sys.argv:
    main(sys.argv[sys.argv.index("--") + 1:])
