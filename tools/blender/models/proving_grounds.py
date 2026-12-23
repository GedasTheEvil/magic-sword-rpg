"""The fire proving grounds' own things (plan fire-proving-grounds): what the Fire Bolt changes, the fire keepers' posts
and the Proof of fire. Static decor, real metres, origin on the floor at the middle.

    CLI:  blender -b --python tools/blender/models/proving_grounds.py -- [--export] [--only fire_bowl,...] [--review OUT_DIR]

* dry_roots: oak roots grown through the ceiling and across a passage 3 m wide and 2.7 m high, dry as tinder; seen
  from both sides (along Y). Its box in decor.tsv shuts the passage.
* dry_roots_burnt: what is left of them: charred stubs in the ceiling and a low heap of ash and ends; no box.
* fire_bowl: a clay bowl of charcoal on a drum of field stones, 1 m high; lit and cold are two rows of decor.tsv.
* keeper_post: a fire keeper's oak post, 1.9 m, a sun cut into its head, zigzags down its shaft, its foot charred.
* proof_stone: the granite block the Proof lies on, 0.8 m high.
* proof_of_fire: the quest item as it lies: a drop of amber as big as a fist, a flame caught in it, in a ring of bronze wire,
  on its back. --export also renders its inventory picture (media/textures/inventory/quest/proof_of_fire.png, 1 x 1 cell).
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
import flora  # noqa: E402
import trees  # noqa: E402

importlib.reload(common)
importlib.reload(trees)
importlib.reload(flora)
from common import REPO, Builder, ellipsoid, tube  # noqa: E402
from flora import gnarl, limb  # noqa: E402
from trees import colour_ramp, fresh, lumpy, multiply, noise_ramp, revolve  # noqa: E402

COLL = "proving_new"
MODELS = ["dry_roots", "dry_roots_burnt", "fire_bowl", "keeper_post", "proof_stone", "proof_of_fire"]
GROUP = ("decor", "dungeons")
TEX_SIZE = {"dry_roots": 1024, "proof_of_fire": 256}
AO = {"proof_of_fire": 0.02, "fire_bowl": 0.3}
W, H = 3.0, 2.7  # the passage the roots fill
PROOF = 1.4  # the Proof's size over the numbers in build_proof_of_fire


def material(name, dark, mid, pale, scale=6.0, stretch=(1, 1, 1)):
    """A colour from dark in the hollows of a noise to pale on its ridges."""
    mat, nt = fresh(name)
    coord = nt.nodes.new("ShaderNodeTexCoord")
    f = noise_ramp(nt, coord, scale, 6.0, (0.36, 0.0), (0.64, 1.0), stretch=stretch, rough=0.65)
    out = colour_ramp(nt, f.outputs["Color"], [(0.0, dark), (0.5, mid), (1.0, pale)])
    blotch = noise_ramp(nt, coord, scale * 0.3, 3.0, (0.35, 0.75), (0.65, 1.15))
    nt.links.new(multiply(nt, out, [blotch.outputs["Color"]]), nt.nodes["Principled BSDF"].inputs["Base Color"])
    return mat


def materials():
    return {
        "root": material("pg_root", (0.10, 0.065, 0.04), (0.27, 0.19, 0.12), (0.46, 0.36, 0.25), 9.0, (3, 3, 1)),
        "root_pale": material("pg_root_pale", (0.20, 0.14, 0.09), (0.42, 0.32, 0.21), (0.60, 0.49, 0.34), 14.0),
        "char": material("pg_char", (0.010, 0.009, 0.008), (0.035, 0.030, 0.027), (0.12, 0.105, 0.095), 14.0),
        "ash": material("pg_ash", (0.10, 0.095, 0.09), (0.30, 0.285, 0.265), (0.50, 0.48, 0.45), 9.0),
        "stone": material("pg_stone", (0.15, 0.14, 0.13), (0.30, 0.28, 0.255), (0.44, 0.41, 0.36), 11.0),
        "clay": material("pg_clay", (0.16, 0.07, 0.04), (0.33, 0.155, 0.09), (0.45, 0.24, 0.15), 12.0),
        "oak": material("pg_oak", (0.10, 0.065, 0.035), (0.25, 0.165, 0.095), (0.38, 0.27, 0.165), 7.0, (6, 6, 0.6)),
        "ochre": material("pg_ochre", (0.30, 0.06, 0.02), (0.46, 0.12, 0.04), (0.56, 0.19, 0.07), 20.0),
        "amber": material("pg_amber", (0.55, 0.17, 0.015), (0.85, 0.36, 0.04), (1.0, 0.60, 0.14), 45.0),
        "flame": material("pg_flame", (1.0, 0.50, 0.06), (1.0, 0.76, 0.22), (1.0, 0.95, 0.62), 60.0),
        "bronze": material("pg_bronze", (0.20, 0.11, 0.035), (0.44, 0.27, 0.09), (0.68, 0.47, 0.19), 80.0),
    }


def wander(rnd, a, b, sway, n=5):
    """Points from a to b, straying off the line by up to `sway` metres in the middle."""
    pts = []
    for k in range(n + 1):
        t = k / n
        s = sway * math.sin(math.pi * t)
        pts.append(a.lerp(b, t) + V((rnd.uniform(-s, s), rnd.uniform(-s, s) * 0.45, rnd.uniform(-s, s))))
    return pts


def build_dry_roots(b, M):
    rnd = random.Random(1201)
    hw = W / 2 + 0.12

    def root(mat, start, end, r0, r1, sway, k, n=7, tag="root"):
        pts = wander(rnd, start, end, sway, 5)
        for p in pts[1:-1]:
            p.x, p.y, p.z = min(max(p.x, -hw), hw), min(max(p.y, -0.36), 0.36), min(max(p.z, 0.0), H)
        keys = [(p, r0 + (r1 - r0) * i / 5, r0 + (r1 - r0) * i / 5) for i, p in enumerate(pts)]
        b.add(gnarl(tube(keys, sub=2, n=n, ref=V((0, 1, 0))), min(0.35 * r0, 0.04), 3.0, k), mat, "root", tag)

    # The thick ones: out of the ceiling and the upper walls, aslant and across each other down to the floor.
    for k in range(13):
        x = -hw + (k + 0.5) * 2 * hw / 13 + rnd.uniform(-0.1, 0.1)
        start = V((x, rnd.uniform(-0.26, 0.26), H + 0.12))
        end = V((min(max(x + rnd.choice((-1, 1)) * rnd.uniform(0.3, 1.3), -hw), hw), rnd.uniform(-0.28, 0.28), -0.12))
        root(M["root"], start, end, rnd.uniform(0.09, 0.16), rnd.uniform(0.045, 0.07), 0.24, k, tag="trunk")
    # Thinner ones from wall to floor and wall to wall, any way but level.
    for k in range(22):
        side = 1 if k % 2 else -1
        z = rnd.uniform(0.5, H)
        start = V((side * hw, rnd.uniform(-0.3, 0.3), z))
        end = V((-side * rnd.uniform(-0.6, hw), rnd.uniform(-0.3, 0.3), max(z - rnd.uniform(0.5, 2.2), -0.05)))
        root(M["root" if k % 3 else "root_pale"], start, end, rnd.uniform(0.035, 0.065), 0.015, 0.25, 20 + k, n=6)
    # The hair between: thin, pale, brittle.
    for k in range(150):
        a = V((rnd.uniform(-hw, hw), rnd.uniform(-0.32, 0.32), rnd.uniform(0.15, H)))
        d = V((rnd.uniform(-0.8, 0.8), rnd.uniform(-0.25, 0.25), rnd.uniform(-1.3, 0.2)))
        end = a + d.normalized() * rnd.uniform(0.4, 1.0)
        end.x, end.z = min(max(end.x, -hw), hw), max(end.z, 0.0)
        limb(b, M["root_pale"], wander(rnd, a, end, 0.12, 3), rnd.uniform(0.011, 0.024), 0.004, n=3)


def build_dry_roots_burnt(b, M):
    rnd = random.Random(1213)
    hw = W / 2 + 0.1
    for k in range(9):  # the stubs in the ceiling
        x = -hw + (k + 0.5) * 2 * hw / 9 + rnd.uniform(-0.1, 0.1)
        top = V((x, rnd.uniform(-0.2, 0.2), H + 0.12))
        long = rnd.uniform(0.2, 0.55)
        end = top + V((rnd.uniform(-0.12, 0.12), rnd.uniform(-0.08, 0.08), -0.12 - long))
        limb(b, M["char"], wander(rnd, top, end, 0.05, 3), rnd.uniform(0.07, 0.11), 0.025, n=6)
    for side in (-1, 1):  # and out of the walls
        for k in range(5):
            a = V((side * hw, rnd.uniform(-0.2, 0.2), 0.3 + k * 0.5))
            limb(b, M["char"], wander(rnd, a, a + V((-side * rnd.uniform(0.12, 0.35), 0, -0.06)), 0.03, 2), 0.05, 0.015, n=5)
    for k in range(5):  # ash along the floor, kept low: walked over
        c = V((-1.2 + 0.6 * k + rnd.uniform(-0.1, 0.1), rnd.uniform(-0.1, 0.1), -0.03))
        r = V((rnd.uniform(0.42, 0.6), rnd.uniform(0.28, 0.42), rnd.uniform(0.08, 0.12)))
        b.add(lumpy(ellipsoid(c, r, n=12, rings=6), c, 0.12, 4.0, k), M["ash"], "root", "heap")
    for k in range(16):  # burnt ends lying in it
        a = V((rnd.uniform(-1.4, 1.4), rnd.uniform(-0.35, 0.35), 0.06))
        yaw = rnd.uniform(0, math.pi)
        e = a + V((math.cos(yaw), math.sin(yaw) * 0.6, rnd.uniform(-0.02, 0.05))) * rnd.uniform(0.2, 0.5)
        limb(b, M["char"], wander(rnd, a, e, 0.03, 2), rnd.uniform(0.02, 0.045), 0.012, n=5)


def build_fire_bowl(b, M):
    rnd = random.Random(1223)
    for ring, (z, r, n) in enumerate(((0.10, 0.36, 8), (0.31, 0.33, 7), (0.51, 0.30, 7))):  # three courses of field stones
        for k in range(n):
            a = 2 * math.pi * (k + 0.5 * (ring % 2)) / n
            c = V((r * math.cos(a), r * math.sin(a), z))
            size = V((0.155, 0.155, 0.12)) * rnd.uniform(0.92, 1.1)
            b.add(lumpy(ellipsoid(c, size, n=9, rings=6), c, 0.12, 5.0, ring * 10 + k), M["stone"], "root", "stone")
    b.add(tube([(V((0, 0, 0.0)), 0.28, 0.28), (V((0, 0, 0.62)), 0.26, 0.26)], sub=1, n=12, ref=V((1, 0, 0))), M["clay"], "root", "core")
    # The bowl: out from its foot, a thick rim, in again to the coals (trees.revolve goes from the top down).
    b.add(revolve([(0.0, 0.84), (0.33, 0.86), (0.39, 0.93), (0.43, 0.97), (0.47, 0.95), (0.45, 0.88), (0.36, 0.72), (0.20, 0.60),
                   (0.0, 0.58)], 24), M["clay"], "root", "bowl")
    band = [V((0.443 * math.cos(2 * math.pi * k / 24), 0.443 * math.sin(2 * math.pi * k / 24), 0.845 + (0.018 if k % 2 else -0.018)))
            for k in range(24)]
    b.add(tube([(p, 0.012, 0.012) for p in band], sub=1, n=5, ref=V((0, 0, 1)), closed=True), M["ochre"], "root", "sign")
    for k in range(26):  # the charcoal
        a, d = math.radians(k * 137.5), 0.34 * math.sqrt((k + 0.5) / 26)
        c = V((d * math.cos(a), d * math.sin(a), 0.90 + 0.05 * (1 - d / 0.34) + rnd.uniform(-0.01, 0.02)))
        ax = V((rnd.uniform(-1, 1), rnd.uniform(-1, 1), rnd.uniform(-0.3, 0.3))).normalized()
        lump = ellipsoid(c, (0.042, 0.042, rnd.uniform(0.05, 0.08)), n=5, rings=3, axis=ax, ref=V((0, 0, 1)))
        b.add(lumpy(lump, c, 0.35, 14.0, k), M["char"], "root", "coal")


def build_keeper_post(b, M):
    def squared(th, a=0.0):
        return 0.86 + 0.14 * abs(math.cos(2 * th)) ** 0.5

    b.add(tube([(V((0, 0, -0.1)), 0.15, 0.15), (V((0, 0, 0.35)), 0.145, 0.145)], sub=2, n=12, ref=V((1, 0, 0)), shape=squared),
          M["char"], "root", "foot")
    b.add(tube([(V((0, 0, 0.33)), 0.146, 0.146), (V((0, 0, 1.0)), 0.135, 0.135), (V((0, 0, 1.38)), 0.12, 0.12),
                (V((0, 0, 1.46)), 0.075, 0.075), (V((0, 0, 1.54)), 0.09, 0.09)], sub=2, n=12, ref=V((1, 0, 0)), shape=squared),
          M["oak"], "root", "shaft")
    c = V((0, 0, 1.70))  # the head: a disc, a sun on either side
    b.add(tube([(c - V((0, 0.07, 0)), 0.21, 0.21), (c + V((0, 0.07, 0)), 0.21, 0.21)], sub=1, n=20, ref=V((1, 0, 0))), M["oak"], "root", "head")
    for side in (-1, 1):
        y = side * 0.074
        for r in (0.055, 0.105):
            ring = [(c + V((r * math.cos(2 * math.pi * k / 18), y, r * math.sin(2 * math.pi * k / 18))), 0.010, 0.010) for k in range(18)]
            b.add(tube(ring, sub=1, n=5, ref=V((0, 1, 0)), closed=True), M["ochre"], "root", "sign")
        for k in range(10):
            d = V((math.cos(2 * math.pi * k / 10), 0, math.sin(2 * math.pi * k / 10)))
            b.add(tube([(c + d * 0.13 + V((0, y, 0)), 0.009, 0.009), (c + d * 0.185 + V((0, y, 0)), 0.007, 0.007)], sub=1, n=5,
                       ref=V((0, 1, 0))), M["ochre"], "root", "sign")
        for z in (0.62, 0.80, 0.98, 1.16):
            pts = [(V((-0.075 + 0.03 * k, side * 0.128, z + (0.035 if k % 2 else -0.035))), 0.009, 0.009) for k in range(6)]
            b.add(tube(pts, sub=1, n=5, ref=V((0, 1, 0))), M["ochre"], "root", "sign")


def build_proof_stone(b, M):
    def block(th, a=0.0):
        return 0.8 * min(1.3, 1 / max(abs(math.cos(th)), abs(math.sin(th))))

    keys = [(V((0, 0, -0.1)), 0.42, 0.42), (V((0, 0, 0.3)), 0.38, 0.38), (V((0, 0, 0.72)), 0.35, 0.35), (V((0, 0, 0.8)), 0.31, 0.31)]
    b.add(gnarl(tube(keys, sub=3, n=20, ref=V((1, 0, 0)), shape=block), 0.015, 3.0, 7), M["stone"], "root", "block")
    for side in (0, 1, 2, 3):  # a zigzag round it
        a = side * math.pi / 2
        out, along = V((math.sin(a), -math.cos(a), 0)), V((math.cos(a), math.sin(a), 0))
        pts = [(out * 0.302 + along * (-0.20 + 0.05 * k) + V((0, 0, 0.55 + (0.04 if k % 2 else -0.04))), 0.012, 0.012) for k in range(9)]
        b.add(tube(pts, sub=1, n=5, ref=out), M["ochre"], "root", "sign")


def build_proof_of_fire(b, M):
    # Lying on its back: its face up (+Z), its point to +Y. 0.10 long before PROOF.
    small = Builder()

    def drop(t):
        return 0.036 * math.sin(math.pi * min(t, 1.0) ** 0.72) ** 0.8

    def face(x, y):  # the amber's face over (x, y)
        half = drop((y + 0.045) / 0.10)
        return 0.022 + 0.55 * half * math.sqrt(max(0.0, 1 - (x / half) ** 2))

    keys = [(V((0, -0.045 + 0.10 * t, 0.022)), max(drop(t), 0.002), max(drop(t) * 0.55, 0.0015)) for t in
            (0.0, 0.08, 0.2, 0.35, 0.5, 0.65, 0.8, 0.92, 1.0)]
    small.add(tube(keys, sub=2, n=18, ref=V((0, 0, 1))), M["amber"], "root", "drop")
    # The flame, just proud of the amber's face: three tongues.
    for x, y0, y1, r in ((0.0, -0.030, 0.030, 0.0125), (-0.013, -0.028, 0.004, 0.0075), (0.014, -0.028, 0.010, 0.008)):
        pts = [(V((x + 0.003 * math.sin(5 * t), y0 + (y1 - y0) * t, face(x, y0 + (y1 - y0) * t))),
                max(r * math.sin(math.pi * min(0.12 + 0.88 * t, 1.0)) ** 0.9 * (1 - 0.35 * t), 0.0008), 0.0035 * (1 - 0.6 * t)) for t in
               (0.0, 0.15, 0.35, 0.55, 0.75, 0.9, 1.0)]
        small.add(tube(pts, sub=2, n=10, ref=V((0, 0, 1))), M["flame"], "root", "flame")
    ring = []
    for k in range(28):  # the bronze wire round its edge
        a = 2 * math.pi * k / 28
        u = 0.5 - 0.5 * math.cos(a)
        ring.append((V(((1 if a < math.pi else -1) * (drop(u) + 0.002), -0.045 + 0.10 * u, 0.022)), 0.0032, 0.0032))
    small.add(tube(ring, sub=1, n=7, ref=V((0, 0, 1)), closed=True), M["bronze"], "root", "wire")
    loop = [(V((0.009 * math.cos(2 * math.pi * k / 14), 0.064 + 0.009 * math.sin(2 * math.pi * k / 14), 0.022)), 0.0026, 0.0026) for k in range(14)]
    small.add(tube(loop, sub=1, n=6, ref=V((0, 0, 1)), closed=True), M["bronze"], "root", "wire")
    small.verts = [V(v) * PROOF for v in small.verts]
    b.verts, b.faces, b.fuv, b.fmat, b.mats, b.weights, b.tags = (
        small.verts, small.faces, small.fuv, small.fmat, small.mats, small.weights, small.tags)


BUILDERS = {
    "dry_roots": build_dry_roots,
    "dry_roots_burnt": build_dry_roots_burnt,
    "fire_bowl": build_fire_bowl,
    "keeper_post": build_keeper_post,
    "proof_stone": build_proof_stone,
    "proof_of_fire": build_proof_of_fire,
}


def build(only=None, exporting=False):
    coll = common.clear_collection(COLL)
    M = materials()
    objs = {}
    for name in MODELS:
        if only and name not in only:
            continue
        b = Builder()
        BUILDERS[name](b, M)
        obj = common.finish_mesh(b, coll, name)
        obj.data.set_sharp_from_angle(angle=math.radians(60))
        common.uv_unwrap(obj, b.tags, boost={"trunk": ((0, 0, 1.4), 1.3), "flame": ((0, 0, 0), 1.6)})
        out = os.path.join(REPO, "media", "textures", *GROUP) if exporting else bpy.app.tempdir
        os.makedirs(out, exist_ok=True)
        for other in objs.values():
            other.hide_render = True  # no shade from the others: all stand at the origin
        tex = common.bake_texture(obj, os.path.join(out, name + ".png"), TEX_SIZE.get(name, 512), name, ao_distance=AO.get(name, 0.6))
        common.use_baked_material(obj, tex)
        obj["texture"] = tex.name
        objs[name] = obj
        (x0, x1), (y0, y1), (z0, z1) = trees.extents(obj)
        print("{}: {} tris, x {:.2f}..{:.2f}, y {:.2f}..{:.2f}, z {:.2f}..{:.2f} (m)".format(
            name, common.tri_count(obj), x0, x1, y0, y1, z0, z1))
    for obj in objs.values():
        obj.hide_render = False
    return objs


def picture(obj, objs, path):
    """The item's inventory picture: from straight above, its point up, on a clear ground, one cell (64 px)."""
    scene = bpy.context.scene
    scene.render.engine = "BLENDER_WORKBENCH"
    scene.display.shading.light = "STUDIO"
    scene.display.shading.color_type = "TEXTURE"
    scene.render.film_transparent = True
    scene.render.resolution_x = scene.render.resolution_y = 64
    scene.render.image_settings.color_mode = "RGBA"
    cam = bpy.data.objects.new("proof_cam", bpy.data.cameras.new("proof_cam"))
    scene.collection.objects.link(cam)
    cam.data.type = "ORTHO"
    cam.data.ortho_scale = 0.128 * PROOF
    cam.data.clip_start = 0.01
    cam.location = (0, 0.012 * PROOF, 1)
    scene.camera = cam
    for o in objs.values():
        o.hide_render = o is not obj
    scene.render.filepath = path
    bpy.ops.render.render(write_still=True)
    for o in objs.values():
        o.hide_render = False
    scene.render.film_transparent = False


def main():
    args = sys.argv[sys.argv.index("--") + 1:]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    only = args[args.index("--only") + 1].split(",") if "--only" in args else None
    exporting = "--export" in args
    objs = build(only, exporting)
    if "--review" in args:
        flora.review(args[args.index("--review") + 1], objs)
    if exporting:
        flora.export(objs, os.path.join(REPO, "media", "models", *GROUP))
        if "proof_of_fire" in objs:
            picture(objs["proof_of_fire"], objs, os.path.join(REPO, "media", "textures", "inventory", "quest", "proof_of_fire.png"))


if __name__ == "__main__" and "--" in sys.argv:
    main()
