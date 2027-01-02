"""The UI's icons as small models (plan talk-tile-icons): a gold coin and a sealed scroll, the party bar's
food and gold (plan hud-icons-rendered), its spellbook button (plan hud-spellbook-rendered), the minimap's zoom, the notes, rendered to pictures by tools/ui_icons.py. Not game models: nothing is exported (no .glb, no .md3).

    CLI:  blender -b --python tools/blender/models/ui_icons.py -- OUT_DIR [--only coin,quest] [--size 512]
          [--masks DIR]: the spellbook's book and stone (plan hud-spellbook-rendered), their masks painted by
          tools/ui_icons.py (spell_books.py, rune_stones.py)
          writes OUT_DIR/<icon>.png, transparent background (tools/ui_icons.py runs it, crops and scales)
    MCP:  p = ".../tools/blender/models/ui_icons.py"; g = {"__file__": p, "__name__": "ui_icons"}
          exec(open(p).read(), g); g["build"]("coin")

Blender space: Z up, the camera orthographic on -Y, looking slightly down (the 3/4 view: each model is turned for it).
The shapes are thick and plain: an icon is shown about 25 pixels high.
A new icon: a function here in ICONS, its name in docs/ui.md.
HEAPS: the gold in an open chest (plan chest-screen), seen from higher up, by the same tool into the inventory pictures.
"""

import math
import os
import random
import sys

import bpy
from mathutils import Vector as V

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))  # spell_books, rune_stones (the spellbook)

COLL = "ui_icons"
ELEVATION = math.radians(20)  # the camera's look down
COIN_HALF = 0.15  # half a coin's thickness, its radius 1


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


def coin_at(rotation, location=(0, 0, 0)):
    """A gold coin, an equal-armed cross stamped on its face (up, before the rotation), a raised edge."""
    gold = material("gold", (0.95, 0.56, 0.09), 0.34, 0.85)
    dark = material("gold_field", (0.62, 0.30, 0.03), 0.5, 0.7)  # the sunk field, so the stamp reads when small
    h = COIN_HALF
    body = lathe("coin", [(0, -h), (0.95, -h), (1.0, -h + 0.05), (1.0, h - 0.05), (0.96, h), (0.80, h),
                          (0.76, h - 0.07)], gold)
    field = lathe("field", [(0.78, h - 0.07), (0, h - 0.07)], dark)
    stamp = cross("stamp", 0.52, 0.30, h - 0.08, h + 0.02, gold, 0.03)
    turned([body, field, stamp], rotation).location = location


def coin():
    """One gold coin turned so its rim shows."""
    # Its face to the camera, then turned to the side: the thickness shows on the left.
    coin_at((68, 0, 34))


def gold():
    """The party's gold: a low stack of three coins, a fourth leaning on it with its face to the viewer."""
    for i, (x, y) in enumerate(((0, 0), (0.09, 0.03), (-0.05, 0))):
        coin_at((0, 0, 20 + 25 * i), (x, y, COIN_HALF + i * (2 * COIN_HALF + 0.015)))
    coin_at((66, 0, 16), (0.62, -1.35, 0.95))


def floured(name, rgb, flour):
    """A crust: `rgb`, flour in patches where it faces up."""
    m = material(name, rgb, 0.95)
    nodes, links = m.node_tree.nodes, m.node_tree.links
    noise = nodes.new("ShaderNodeTexNoise")
    noise.inputs["Scale"].default_value, noise.inputs["Detail"].default_value = 3.2, 1.5
    links.new(nodes.new("ShaderNodeTexCoord").outputs["Object"], noise.inputs["Vector"])
    normal = nodes.new("ShaderNodeSeparateXYZ")
    links.new(nodes.new("ShaderNodeNewGeometry").outputs["Normal"], normal.inputs["Vector"])
    add = nodes.new("ShaderNodeMath")  # up-facing + noise, cut sharply
    links.new(normal.outputs["Z"], add.inputs[0])
    links.new(noise.outputs["Fac"], add.inputs[1])
    ramp = nodes.new("ShaderNodeMapRange")
    ramp.inputs["From Min"].default_value, ramp.inputs["From Max"].default_value = 1.14, 1.24
    links.new(add.outputs["Value"], ramp.inputs["Value"])
    mix = nodes.new("ShaderNodeMix")
    mix.data_type = "RGBA"
    mix.inputs["A"].default_value, mix.inputs["B"].default_value = (*rgb, 1), (*flour, 1)
    links.new(ramp.outputs["Result"], mix.inputs["Factor"])
    links.new(mix.outputs["Result"], nodes["Principled BSDF"].inputs["Base Color"])
    return m


def loaf(width, height, depth, at, turn):
    """Half a round loaf of black bread: a dark crust floured on top, its cut face to the viewer."""
    crust = floured("crust", (0.075, 0.028, 0.012), (0.74, 0.57, 0.37))
    crumb = material("crumb", (0.42, 0.150, 0.042), 0.95)
    # The cut's outline: a flat base with round corners, a high dome.
    outline = []
    for i in range(48):
        a = 2 * math.pi * i / 48
        c, z = math.cos(a), math.sin(a)
        outline.append((width / 2 * math.copysign(abs(c) ** 0.8, c), height * (0.3 + (0.7 * z if z > 0 else 0.3 * z))))
    n, rings = len(outline), 10
    verts, faces = [], [tuple(range(n))]
    for j in range(rings):
        t = j / (rings - 0.5)
        k = math.sqrt(1 - t * t)
        verts += [(x * k, depth * t, z * k) for x, z in outline]
    for j in range(rings - 1):
        faces += [(j * n + i, (j + 1) * n + i, (j + 1) * n + (i + 1) % n, j * n + (i + 1) % n) for i in range(n)]
    faces.append(tuple(range((rings - 1) * n, rings * n))[::-1])
    body = mesh_object("loaf", verts, faces, crust)
    mid = 0.45 * height
    face = [(x * 0.87, -0.01, mid + (z - mid) * 0.85) for x, z in outline]
    cut = mesh_object("crumb", face, [tuple(range(n))], crumb)
    turned([body, cut], turn).location = at


def lasiniai(width, height, depth, at, turn):
    """A slab of smoked back fat: white, a thin dark rind on top, two red streaks one over the other, thicker than real
    ones (side by side they look like a mouth)."""
    fat = material("fat", (0.95, 0.90, 0.80), 0.5)
    rind = material("rind", (0.10, 0.028, 0.006), 0.6)
    meat = material("meat", (0.55, 0.035, 0.03), 0.6)
    w, d = width / 2, depth / 2
    n = 24

    def arch(x):  # the back's curve: the slab is lower at its ends
        return height * (1 - 0.16 * (x / w) ** 2 + 0.02 * math.sin(9 * x))

    def strip(name, x0, x1, low, high, y0, y1, mat, bevel=0.0):
        """A band between two curves of x, from y0 back to y1."""
        xs = [x0 + (x1 - x0) * i / n for i in range(n + 1)]
        outline = [(x, low(x)) for x in xs] + [(x, high(x)) for x in reversed(xs)]
        m = len(outline)
        verts = [(x, y, z) for y in (y0, y1) for x, z in outline]
        faces = [tuple(range(m)), tuple(range(m, 2 * m))[::-1]]
        faces += [(i, m + i, m + (i + 1) % m, (i + 1) % m) for i in range(m)]
        return mesh_object(name, verts, faces, mat, bevel)

    slab = strip("fat", -w, w, lambda x: 0, lambda x: arch(x) - 0.08 * height, -d, d, fat, 0.05)
    top = strip("rind", -w - 0.02, w + 0.02, lambda x: arch(x) - 0.16 * height, arch, -d - 0.02, d, rind, 0.03)

    def streak(x0, x1, z, thick):
        """Pointed at both ends, along the back's curve."""
        def half(x):
            return thick * height / 2 * math.sqrt(max(0.02, 1 - ((2 * x - x0 - x1) / (x1 - x0)) ** 2))
        return strip("meat", x0, x1, lambda x: arch(x) - z * height - half(x), lambda x: arch(x) - z * height + half(x),
                     -d - 0.012, -d + 0.05, meat)

    meats = [streak(-0.92 * w, 0.20 * w, 0.36, 0.14), streak(-0.30 * w, 0.92 * w, 0.64, 0.14)]
    turned([slab, top, *meats], (0, 0, turn)).location = at


def apple(r, at):
    """A red apple, a short stem and one green leaf."""
    red = material("apple", (0.68, 0.018, 0.012), 0.3)
    brown = material("stem", (0.10, 0.045, 0.015), 0.8)
    green = material("leaf", (0.13, 0.42, 0.03), 0.5)
    profile = []
    for i in range(33):
        a = math.pi * i / 32  # from the base to the top, a dent at both ends
        rad = math.sin(a) * (1 + 0.10 * -math.cos(a))
        profile.append((r * rad, r * (0.92 - 0.95 * math.cos(a) - 0.30 * math.exp(-((rad / 0.28) ** 2)) * -math.cos(a))))
    body = lathe("apple", profile, red)
    stem = lathe("stem", [(0, 0), (0.09 * r, 0), (0.11 * r, 0.6 * r), (0, 0.6 * r)], brown, n=16)
    stem.location, stem.rotation_euler = (0, 0, 1.5 * r), (0, math.radians(-12), 0)
    # The leaf: a pointed oval, folded a little along its middle, held to the viewer.
    n = 12
    verts, faces = [], []
    for i in range(n + 1):
        t = i / n
        half = 0.30 * r * math.sin(math.pi * t) ** 0.8
        for side in (-1, 0, 1):
            verts.append((1.0 * r * t, -0.12 * r * abs(side), side * half + 0.25 * r * math.sin(math.pi * t * 0.6)))
    for i in range(n):
        for k in (0, 1):
            faces.append((3 * i + k, 3 * i + 3 + k, 3 * i + 4 + k, 3 * i + 1 + k))
    leaf = mesh_object("leaf", verts, faces, green)
    leaf.modifiers.new("solid", "SOLIDIFY").thickness = 0.05 * r
    leaf.location = (-0.02 * r, -0.05 * r, 1.85 * r)
    turned([body, stem, leaf], (8, 0, 0)).location = at


def food():
    """The party's food: half a loaf of black bread behind, lasiniai (smoked back fat) front left, an apple front right."""
    loaf(2.2, 1.55, 1.5, (0.05, 0.6, 0.22), (22, 0, -14))
    lasiniai(1.55, 1.0, 0.6, (-0.46, -0.55, 0), 12)
    apple(0.54, (0.74, -0.95, 0))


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


def spellbook():
    """The party bar's spellbook button: a spell book standing behind, a rune stone leaning on it in front at its lower
    right, as spells come from both. Which ones: the masks tools/ui_icons.py painted (book_*.png, rune_*.png)."""
    import item_stage
    import rune_stones
    import spell_books
    item_stage.clear()  # their collection
    book, rune = (next(n[:-4] for n in sorted(os.listdir(MASKS)) if n.startswith(k)) for k in ("book_", "rune_"))
    spell_books.book(book, MASKS)
    stone = rune_stones.stone(rune, MASKS)
    stone.scale = (0.55,) * 3
    stone.location = (0.8, -0.4, -0.4)


def zoom():
    """The minimap's zoom (plan minimap-zoom): a reading glass, an iron ring round a pale lens, a wooden handle lower
    right. Thick: it is shown about 30 pixels high."""
    iron = material("iron", (0.30, 0.31, 0.34), 0.35, 0.8)
    wood = material("handle", (0.36, 0.15, 0.05), 0.6)
    lens = material("lens", (0.50, 0.72, 0.86), 0.12)
    n, r, thick = 32, 0.95, 0.17
    ring = lathe("ring", [(r + thick * math.cos(2 * math.pi * i / n), thick * math.sin(2 * math.pi * i / n))
                          for i in range(n + 1)], iron)
    glass = lathe("glass", [(0, -0.04), (r, -0.04), (r, 0.04), (0.5, 0.10), (0, 0.12)], lens)
    collar = lathe("collar", [(0, 0), (0.17, 0), (0.17, 0.35), (0, 0.35)], iron)
    handle = lathe("grip", [(0, 0.3), (0.17, 0.3), (0.24, 0.5), (0.25, 1.25), (0.2, 1.4), (0, 1.43)], wood)
    for part in (collar, handle):  # out of the ring, along -Y turned to the lower right
        part.rotation_euler = (math.radians(90), 0, math.radians(42))
        part.location = (1.05 * math.sin(math.radians(42)), -1.05 * math.cos(math.radians(42)), 0)
    turned([ring, glass, collar, handle], (70, 0, 0))


def notes():
    """The party's notes (plan party-notes): a parchment sheet written over, a goose quill lying across it."""
    paper = material("parchment", (0.80, 0.60, 0.33), 0.85)
    ink = material("ink", (0.05, 0.03, 0.02), 0.8)
    white = material("feather", (0.90, 0.89, 0.84), 0.7)
    shaft = material("shaft", (0.62, 0.45, 0.22), 0.5)

    def slab(name, outline, z0, z1, mat, bevel=0.0):
        n = len(outline)
        verts = [(x, y, z) for z in (z0, z1) for x, y in outline]
        faces = [tuple(range(n))[::-1], tuple(range(n, 2 * n))]
        faces += [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)]
        return mesh_object(name, verts, faces, mat, bevel)

    rng = random.Random(4)
    edge = [(-0.95, y / 6 * 1.25) for y in range(-6, 7)][::-1] + [(0.95, y / 6 * 1.25) for y in range(-6, 7)]
    sheet = slab("sheet", [(x + rng.uniform(-0.03, 0.03), y) for x, y in edge], 0, 0.06, paper, 0.01)
    rows = []
    for i, (left, right) in enumerate(((-0.7, 0.35), (-0.7, 0.7), (-0.7, 0.6), (-0.7, 0.7), (-0.7, 0.2))):
        y = 0.88 - 0.42 * i
        rows.append(slab("row", [(left, y - 0.06), (right, y - 0.06), (right, y + 0.06), (left, y + 0.06)], 0.05, 0.08,
                         ink))
    # The quill: the vane pointed at both ends, wider above, along its own X; the bare shaft runs on to the nib.
    m = 20
    vane = [(0.1 + 1.75 * i / m, 0.30 * math.sin(math.pi * (i / m) ** 0.7) ** 0.8) for i in range(m + 1)]
    feather = slab("vane", [(x, -h) for x, h in vane] + [(x, 0.7 * h) for x, h in reversed(vane[1:-1])], 0.14, 0.18, white)
    quill = slab("shaft", [(-1.0, 0), (-0.75, -0.05), (1.7, -0.03), (1.7, 0.03), (-0.75, 0.05)], 0.16, 0.24, shaft)
    for part in (feather, quill):
        part.rotation_euler = (0, 0, math.radians(52))
        part.location = (0.25, -0.25, 0)
    turned([sheet, *rows, feather, quill], (72, 0, 0))


# ---------------------------------------------------------------- the gold in a chest (plan chest-screen)


def pile(seed, layers, spread, flat):
    """Coins lying about in a heap: (coins, radius) a layer, from the floor up; `spread` widens it along X. `flat`: the
    most a coin tilts, degrees."""
    rng = random.Random(seed)
    for level, (count, radius) in enumerate(layers):
        turn = rng.uniform(0, 2 * math.pi)
        for k in range(count):
            # A sunflower's places: even over the layer, no ring to see.
            r = radius * math.sqrt((k + 0.5) / count) * rng.uniform(0.92, 1.08)
            a = turn + k * 2.39996
            at = (r * math.cos(a) * spread, r * math.sin(a), 0.12 + level * 0.30 + rng.uniform(0, 0.12))
            lean = min(flat, 8 + 6 * level)
            coin_at((rng.uniform(-lean, lean), rng.uniform(-lean, lean), rng.uniform(0, 90)), at)


HEAPS = {  # name: (what builds it, the camera's width, its look down in degrees)
    "gold_few": (lambda: pile(5, [(6, 1.9), (2, 0.7)], 1.0, 14), 7.0, 58),
    "gold_heap": (lambda: pile(6, [(30, 4.0), (18, 2.9), (10, 1.8), (4, 0.8)], 1.75, 26), 19.0, 50),
    "gold_hoard": (lambda: pile(7, [(64, 6.0), (48, 5.0), (34, 4.0), (22, 3.0), (12, 2.0), (5, 1.0)], 1.35, 30), 22.0, 50),
}

ICONS = {"coin": coin, "quest": quest, "food": food, "gold": gold, "spellbook": spellbook, "zoom": zoom, "notes": notes}
MASKS = ""  # --masks: the cover's and the face's masks of the spellbook's book and stone


# ---------------------------------------------------------------- the picture


def build(name):
    """The icon alone in the scene."""
    for data in (bpy.data.objects, bpy.data.meshes, bpy.data.materials, bpy.data.lights, bpy.data.cameras):
        for block in list(data):
            data.remove(block)
    if COLL not in bpy.data.collections:
        bpy.context.scene.collection.children.link(bpy.data.collections.new(COLL))
    (HEAPS[name][0] if name in HEAPS else ICONS[name])()


def light(name, at, size, energy):
    data = bpy.data.lights.new(name, "AREA")
    data.size, data.energy = size, energy
    obj = bpy.data.objects.new(name, data)
    obj.location = at
    obj.rotation_euler = (-V(at)).to_track_quat("-Z", "Y").to_euler()
    bpy.data.collections[COLL].objects.link(obj)


def render(path, size, width=4.0, elevation=ELEVATION):
    scene = bpy.context.scene
    cam = bpy.data.objects.new("camera", bpy.data.cameras.new("camera"))
    bpy.data.collections[COLL].objects.link(cam)
    cam.data.type, cam.data.ortho_scale = "ORTHO", width  # room for the groups: tools/ui_icons.py crops
    cam.location = (0, -20 * math.cos(elevation), 20 * math.sin(elevation))
    cam.rotation_euler = (math.pi / 2 - elevation, 0, 0)
    scene.camera = cam
    # Soft, from the top left, as the item pictures; as much farther off and brighter as the thing is larger.
    far = max(1.0, width / 6)
    light("key", (-3 * far, -4 * far, 5 * far), 3.0 * far, 420 * far**2)
    light("fill", (4 * far, -5 * far, far - 1), 5.0 * far, 90 * far**2)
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
    global MASKS
    out = argv[0]
    MASKS = argv[argv.index("--masks") + 1] if "--masks" in argv else ""
    size = int(argv[argv.index("--size") + 1]) if "--size" in argv else 512
    names = argv[argv.index("--only") + 1].split(",") if "--only" in argv else list(ICONS)
    for name in names:
        build(name)
        _, width, look = HEAPS.get(name, (None, 4.0, math.degrees(ELEVATION)))
        render(os.path.join(out, name + ".png"), size, width, math.radians(look))


if __name__ == "__main__" and "--" in sys.argv:
    main(sys.argv[sys.argv.index("--") + 1:])
