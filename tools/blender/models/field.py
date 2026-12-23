"""Procedural field decor (plan object-collision): the low and tall things of the outdoor region the party walks round,
steps onto or jumps over. Static decor, as trees.py: real metres, origin on the ground at the middle of the footprint.

    MCP:  p = ".../tools/blender/models/field.py"; g = {"__file__": p, "__name__": "field"}
          exec(open(p).read(), g); g["build"](bake=False)      # then g["export"](objs)
    CLI:  blender -b --python tools/blender/models/field.py -- [--export] [--bake] [--only stump,rock_low] [--review OUT_DIR]

Blender space: Z up, metres; the engine draws decor at file scale. What each is for (BodyTuning, src/world/body.h: a
step of 0.5 m, a jump 1 m up and 3 m across), its collision box the one round its model (decor.tsv, no box column):

* stump: an oak's sawn stump, 0.65 m high, ~0.8 m wide: over the step, under the jump.
* rock_flat: a flat slab, 0.35 m high, 1.6 x 1.2 m: stepped onto.
* rock_low: a rounded boulder, 0.6 m high, ~1 m wide: jumped over.
* rock_tall: a standing stone, 2.2 m high: blocks.
* fence: a piece of split-rail fence along x, 2 m long, 0.9 m high, two posts and two rails: jumped over.

The parts reach a little below the ground (SINK) so they never float on a slope. Closed, opaque meshes; textures RGB,
albedo x ambient occlusion, no metal (trees.py).

Files: media/models/decor/<name>.md3, media/textures/decor/<name>.png (512).
"""

import importlib
import math
import os
import random
import sys

import bpy
from mathutils import Vector as V

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import common  # noqa: E402
import trees  # noqa: E402

importlib.reload(common)
importlib.reload(trees)
from common import REPO, Builder, ellipsoid, tube  # noqa: E402
from trees import colour_ramp, fresh, lumpy, multiply, noise_ramp, normal_z  # noqa: E402

COLL = "field_new"
MODELS = ["stump", "rock_flat", "rock_low", "rock_tall", "fence"]
TEX_SIZE = 512
SPACING = 3.0  # spread along X in the scene (bake/review only; export is at the origin)
SINK = 0.15  # below the ground

COL = {
    "rock": (0.36, 0.35, 0.33),
    "rock_dark": (0.16, 0.16, 0.15),
    "rock_pale": (0.55, 0.54, 0.50),
    "lichen": (0.42, 0.45, 0.25),
    "wood": (0.40, 0.33, 0.24),
    "wood_dark": (0.18, 0.14, 0.10),
    "wood_pale": (0.58, 0.50, 0.38),
}


# ---------------------------------------------------------------- materials


def rock_material():
    """Grey stone, blotched darker in the cracks, with patches of lichen on the tops."""
    mat, nt = fresh("field_rock")
    coord = nt.nodes.new("ShaderNodeTexCoord")
    grain = noise_ramp(nt, coord, 3.5, 6.0, (0.38, 0.0), (0.62, 1.0), rough=0.7)
    out = colour_ramp(nt, grain.outputs["Color"], [(0.0, COL["rock_dark"]), (0.5, COL["rock"]), (1.0, COL["rock_pale"])])
    lichen = noise_ramp(nt, coord, 1.6, 3.0, (0.55, 0.0), (0.62, 1.0))
    top = colour_ramp(nt, normal_z(nt), [(0.6, (0.0,) * 3), (0.9, (1.0,) * 3)])
    mix = nt.nodes.new("ShaderNodeMix")
    mix.data_type = "RGBA"
    amount = multiply(nt, lichen.outputs["Color"], [top])
    sep = nt.nodes.new("ShaderNodeSeparateColor")
    nt.links.new(amount, sep.inputs[0])
    nt.links.new(sep.outputs[0], mix.inputs["Factor"])
    nt.links.new(out, mix.inputs["A"])
    mix.inputs["B"].default_value = (*COL["lichen"], 1)
    nt.links.new(mix.outputs["Result"], nt.nodes["Principled BSDF"].inputs["Base Color"])
    common.relief(nt, (grain.outputs["Color"], 0.03))
    common.detail(mat, "rock")
    return mat


def wood_material():
    """Weathered grey-brown wood: grain along the length (z of a post, x of a rail: stretched both ways)."""
    mat, nt = fresh("field_wood")
    coord = nt.nodes.new("ShaderNodeTexCoord")
    grain = noise_ramp(nt, coord, 3.0, 5.0, (0.4, 0.0), (0.6, 1.0), stretch=(1.5, 12, 1.5), rough=0.6)
    out = colour_ramp(nt, grain.outputs["Color"], [(0.0, COL["wood_dark"]), (0.45, COL["wood"]), (1.0, COL["wood_pale"])])
    blotch = noise_ramp(nt, coord, 1.4, 3.0, (0.35, 0.8), (0.65, 1.1))
    out = multiply(nt, out, [blotch.outputs["Color"]])
    nt.links.new(out, nt.nodes["Principled BSDF"].inputs["Base Color"])
    return mat


def cut_material():
    """The sawn top of the stump: pale wood in rings round the middle."""
    mat, nt = fresh("field_cut")
    coord = nt.nodes.new("ShaderNodeTexCoord")
    wave = nt.nodes.new("ShaderNodeTexWave")
    wave.wave_type = "RINGS"
    wave.rings_direction = "Z"
    wave.inputs["Scale"].default_value = 9.0
    wave.inputs["Distortion"].default_value = 2.0
    nt.links.new(coord.outputs["Object"], wave.inputs["Vector"])
    out = colour_ramp(nt, wave.outputs["Fac"], [(0.0, COL["wood"]), (1.0, COL["wood_pale"])])
    nt.links.new(out, nt.nodes["Principled BSDF"].inputs["Base Color"])
    return mat


def materials():
    return {
        "bark": trees.bark_material("oak"),
        "cut": cut_material(),
        "rock": rock_material(),
        "wood": wood_material(),
    }


# ---------------------------------------------------------------- geometry


def build_stump(b, M):
    keys = [((0, 0, -SINK), 0.42, 0.42, 1.0), ((0, 0, 0.1), 0.38, 0.38, 0.7), ((0, 0, 0.4), 0.33, 0.33, 0.0),
            ((0, 0, 0.64), 0.32, 0.32, 0.0)]
    b.add(tube(keys, sub=2, n=12, ref=V((1, 0, 0)), shape=trees.flare, caps=(True, False)), M["bark"], "root", "bark")
    # The sawn face: a disc a hair above the bark's rim, closing the tube.
    disc = ellipsoid((0, 0, 0.64), (0.315, 0.315, 0.012), n=12, rings=4)
    b.add(disc, M["cut"], "root", "cut")


def boulder(b, M, centre, radii, seed, amp=0.12):
    geo = ellipsoid(centre, radii, n=14, rings=9)
    b.add(lumpy(geo, centre, amp, 1.6, seed, flat=0.9), M["rock"], "root", "rock")


def build_rock_flat(b, M):
    boulder(b, M, (0, 0, 0.1), (0.8, 0.6, 0.25), 3, amp=0.06)


def build_rock_low(b, M):
    boulder(b, M, (0, 0, 0.15), (0.5, 0.45, 0.45), 5)


def build_rock_tall(b, M):
    boulder(b, M, (0, 0, 0.95), (0.6, 0.45, 1.25), 9, amp=0.1)


def build_fence(b, M):
    rnd = random.Random(4)
    for x in (-0.95, 0.95):
        post = [((x, 0, -SINK), 0.06, 0.06), ((x, 0, 0.5), 0.055, 0.055), ((x + rnd.uniform(-0.02, 0.02), 0, 0.9), 0.05, 0.05)]
        b.add(tube(post, sub=2, n=7, ref=V((1, 0, 0))), M["wood"], "root", "post")
    for z in (0.4, 0.78):
        sag = rnd.uniform(0.01, 0.03)
        rail = [((-1.0, 0.02, z), 0.04, 0.035), ((0, 0.03, z - sag), 0.04, 0.035), ((1.0, 0.02, z + 0.01), 0.04, 0.035)]
        b.add(tube(rail, sub=4, n=6, ref=V((0, 0, 1))), M["wood"], "root", "rail")


BUILDERS = {"stump": build_stump, "rock_flat": build_rock_flat, "rock_low": build_rock_low, "rock_tall": build_rock_tall,
            "fence": build_fence}


# ---------------------------------------------------------------- build and export


def build(bake=True, tex_dir=None, only=None):
    """Returns {name: obj}; each obj gets obj["texture"] = image name when baked."""
    if bpy.context.object and bpy.context.object.mode != "OBJECT":
        bpy.ops.object.mode_set(mode="OBJECT")
    coll = common.clear_collection(COLL)
    M = materials()
    objs = {}
    for k, name in enumerate(MODELS):
        if only and name not in only:
            continue
        b = Builder()
        BUILDERS[name](b, M)
        obj = common.finish_mesh(b, coll, name)
        obj.data.set_sharp_from_angle(angle=math.radians(70))
        obj.location = (k * SPACING, 0, 0)
        common.uv_unwrap(obj, b.tags)
        if bake:
            out = tex_dir or bpy.app.tempdir or "/tmp"
            tex = common.bake_texture(obj, os.path.join(out, "%s.png" % name), TEX_SIZE, name, ao_distance=0.4)
            common.use_baked_material(obj, tex)
            obj["texture"] = tex.name
        objs[name] = obj
    for name, obj in objs.items():
        (x0, x1), (y0, y1), (z0, z1) = trees.extents(obj)
        print("{}: {} verts, {} tris, x {:.2f}..{:.2f}, y {:.2f}..{:.2f}, z {:.2f}..{:.2f} (m)".format(
            name, len(obj.data.vertices), common.tri_count(obj), x0, x1, y0, y1, z0, z1))
    return objs


def export(objs, models_dir=None):
    models_dir = models_dir or os.path.join(REPO, "media", "models", "decor")
    os.makedirs(models_dir, exist_ok=True)
    p = os.path.join(REPO, "tools", "blender", "md3_export.py")
    g = {"__file__": p, "__name__": "md3_export"}
    exec(open(p).read(), g)
    for name, obj in objs.items():
        loc = obj.location.copy()
        obj.location = (0, 0, 0)
        bpy.context.view_layer.update()
        g["export_md3"](obj, os.path.join(models_dir, "%s.md3" % name), 0, 0)
        obj.location = loc
    bpy.context.view_layer.update()


def review(out_dir, objs):
    """Workbench renders of each: from eye height (1.6 m) 4 m away, and from above at 35 degrees."""
    os.makedirs(out_dir, exist_ok=True)
    scene = bpy.context.scene
    scene.render.engine = "BLENDER_WORKBENCH"
    scene.display.shading.light = "STUDIO"
    scene.display.shading.color_type = "TEXTURE"
    scene.render.resolution_x, scene.render.resolution_y = 480, 360
    cam = bpy.data.objects.get("field_cam") or bpy.data.objects.new("field_cam", bpy.data.cameras.new("field_cam"))
    if cam.name not in scene.collection.objects:
        scene.collection.objects.link(cam)
    scene.camera = cam
    cam.data.lens = 35
    for name, obj in objs.items():
        target = obj.location + V((0, 0, 0.5))
        for yaw, elev in ((20, 15), (40, 35)):
            d = V((math.sin(math.radians(yaw)) * math.cos(math.radians(elev)), -math.cos(math.radians(yaw)) * math.cos(math.radians(elev)),
                   math.sin(math.radians(elev))))
            cam.location = target + d * 4.0
            cam.rotation_euler = (-d).to_track_quat("-Z", "Y").to_euler()
            for o in objs.values():
                o.hide_render = o is not obj
            scene.render.filepath = os.path.join(out_dir, "{}_{}_{}.png".format(name, yaw, elev))
            bpy.ops.render.render(write_still=True)
            print("review ->", scene.render.filepath)
    for o in objs.values():
        o.hide_render = False


if __name__ == "__main__" and "--" in sys.argv:
    args = sys.argv[sys.argv.index("--") + 1 :]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    only = args[args.index("--only") + 1].split(",") if "--only" in args else None
    exporting = "--export" in args
    tex_dir = os.path.join(REPO, "media", "textures", "decor")
    if exporting:
        os.makedirs(tex_dir, exist_ok=True)
    objs = build(bake=exporting or "--bake" in args or "--review" in args, tex_dir=tex_dir if exporting else None, only=only)
    if "--review" in args:
        review(args[args.index("--review") + 1], objs)
    if exporting:
        export(objs)
