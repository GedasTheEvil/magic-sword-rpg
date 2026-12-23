"""Writes a building's detail map (plan building-detail-textures): <name>.detail beside its .md3, which tiling picture
each face gets from close by and in which direction, from the materials' detail() (tools/blender/models/common.py), and
<name>_e.png beside its texture where it has fieldstones (their distance to the joint). The .md3 and the texture stay as
they are: refuses when the script's mesh or UVs no longer match the committed .md3.

    python3 tools/blender/detail_maps.py <model.py> NAME... [--no-bake]     # --no-bake: the .detail only (quick)

The file (little endian; src/model/detail_map.cpp reads it): "DTL1", the corners' count, 10 rows (layer 0 to 9) of 6
floats: the joint's colour, 1 when it is a factor on the wall's colour, the layer's mean brightness in this building's
texture, the factor that keeps it with the picture's joints; then per triangle corner, in the .md3's order: u, v (float, in pictures), the layer (float).
Blender: tools/render.sh. Needs numpy and PIL.
"""

import json
import os
import struct
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)
import rebake  # noqa: E402

ROWS = 10
DETAILS = os.path.join(HERE, "..", "..", "media", "textures", "detail")


def grain_axes(mesh):
    """Per vertex of a loose part (a log, a board) the way it is longest, and whether it is clearly longer that way."""
    import numpy as np

    co = np.array([v.co for v in mesh.vertices])
    parent = list(range(len(co)))

    def find(a):
        while parent[a] != a:
            parent[a] = parent[parent[a]]
            a = parent[a]
        return a

    for e in mesh.edges:
        a, b = find(e.vertices[0]), find(e.vertices[1])
        parent[a] = b
    roots = np.array([find(i) for i in range(len(co))])
    out = {}
    for r in np.unique(roots):
        pts = co[roots == r]
        _, s, vt = np.linalg.svd(pts - pts.mean(0), full_matrices=False)
        out[r] = (vt[0], len(s) > 1 and s[0] > 1.6 * s[1])
    return [out[r] for r in roots]


def longest(mesh, polygon):
    """The way a face's longest edge runs (a frame's side), None when it is about as wide as long."""
    vs = [mesh.vertices[v].co for v in mesh.polygons[polygon].vertices]
    edges = sorted((b - a for a, b in zip(vs, vs[1:] + vs[:1])), key=lambda e: -e.length)
    across = max((e.length for e in edges if abs(e.normalized().dot(edges[0].normalized())) < 0.8), default=0.0)
    return edges[0].normalized() if len(vs) == 4 and edges[0].length > 1.5 * across else None


def corners(obj, C):
    """[(u, v, layer number)] per triangle corner and each layer's settings."""
    from mathutils import Vector as V

    mesh = obj.data
    mesh.calc_loop_triangles()
    pattern = mesh.uv_layers["pattern"].data
    specs = [json.loads(m["detail"]) if "detail" in m else None for m in mesh.materials]
    grain = grain_axes(mesh)
    out, used = [], {}
    unit = {a: V([float(a == k) for k in "xyz"]) for a in "xyz"}
    for tri in mesh.loop_triangles:
        spec = specs[tri.material_index]
        co = [mesh.vertices[v].co for v in tri.vertices]
        n = mesh.polygons[tri.polygon_index].normal
        if spec is None:
            out += [(0.0, 0.0, 0)] * 3
            continue
        layer, axis, cell = spec["layer"], spec["axis"], spec["cell"]
        if layer in ("brick", "header", "tile") or (layer == "plank" and axis is None):
            sizes = cell if isinstance(cell, list) else (cell, 1.0)
            uv = [(pattern[k].uv[0] / sizes[0], pattern[k].uv[1] / sizes[1]) for k in tri.loops]
        elif layer == "plank" and abs(n[" xyz".index(axis) - 1]) < 0.7:  # the boards' faces, their seams at whole steps
            up = max((a for a in "xyz" if a != axis), key=lambda a: abs(unit[a].cross(n).length))
            uv = [(p.dot(unit[axis]) / cell, p.dot(unit[up])) for p in co]
        else:
            if layer in ("wood", "plank", "paint"):
                layer = "paint" if layer == "paint" else "wood"
                way, long = grain[tri.vertices[0]]
                d = V(way) if long else longest(mesh, tri.polygon_index) or unit[axis or "z"]
                along = d - n * d.dot(n)
                if along.length < 0.5:  # a sawn end
                    layer = "plaster"
            if layer not in ("wood", "paint"):
                a = max("xyz", key=lambda a: abs(n["xyz".index(a)]))
                along = unit["y" if a == "z" else "z"]
                along = along - n * along.dot(n)
            along = along.normalized()
            across = along.cross(n).normalized()
            uv = [(p.dot(across), p.dot(along)) for p in co]
        number, size = C.DETAIL[layer]
        used[number] = spec
        out += [(u / size[0], v / size[1], number) for u, v in uv]
    return out, used


def inner(opts):
    """Inside Blender: the .md3 files, the corners and the edge pictures into opts' temp dir."""
    import inspect

    import bpy

    p = os.path.abspath(opts["model"])
    g = {"__file__": p, "__name__": os.path.splitext(os.path.basename(p))[0]}
    exec(open(p).read(), g)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    import common

    kw = {"only": list(opts["sizes"])} if "only" in inspect.signature(g["build"]).parameters else {}
    objs = {n: o for n, o in g["build"](bake=False, **kw).items() if n in opts["sizes"]}
    g["export"](objs, models_dir=opts["dir"])
    for name, obj in objs.items():
        data, used = corners(obj, common)
        with open(os.path.join(opts["dir"], name + ".json"), "w") as f:
            json.dump({"corners": data, "used": used}, f)
        if opts["bake"] and any("edge" in m.node_tree.nodes for m in obj.data.materials):
            common.bake_edges(obj, os.path.join(opts["dir"], name + "_e.png"), opts["sizes"][name], name)


def rows(texture, uvs, data, used):
    """The header's rows, measured on the building's own texture."""
    import numpy as np
    from PIL import Image

    rgb = np.asarray(Image.open(texture).convert("RGB"), dtype=float) / 255
    size = rgb.shape[0]
    uv, d = np.array(uvs).reshape(-1, 3, 2), np.array(data, dtype=float).reshape(-1, 3, 3)
    linear = lambda c: np.where(c <= 0.04045, c / 12.92, ((c + 0.055) / 1.055) ** 2.4)  # noqa: E731
    srgb = lambda c: np.where(c <= 0.0031308, c * 12.92, 1.055 * np.maximum(c, 0) ** (1 / 2.4) - 0.055)  # noqa: E731
    out = [[0.0, 0.0, 0.0, 1.0, 1.0, 1.0] for _ in range(ROWS)]
    out[5][5] = 1.08  # a fieldstone's joints, drawn sharp, are darker than the baked ones: measured on the castle's wall
    rng = np.random.default_rng(1)
    for number, spec in used.items():
        if number not in (2, 3, 4, 6):  # no joints
            continue
        t = np.nonzero(d[:, 0, 2] == number)[0]
        e1, e2 = uv[t, 1] - uv[t, 0], uv[t, 2] - uv[t, 0]
        area = np.abs(e1[:, 0] * e2[:, 1] - e1[:, 1] * e2[:, 0])
        pick = t[rng.choice(len(t), 40000, p=area / area.sum())]
        w = rng.dirichlet((1, 1, 1), len(pick))[..., None]
        at, cell = (uv[pick] * w).sum(1), (d[pick] * w).sum(1)
        x = np.clip((at[:, 0] * size).astype(int), 0, size - 1)
        y = np.clip(((1 - at[:, 1]) * size).astype(int), 0, size - 1)
        seen = rgb[y, x]
        lum = seen @ (0.3, 0.59, 0.11)
        joint, body = np.array(spec["joint"]), np.array(spec["body"])
        nu, nv, shift = {2: (5, 1, 0.0), 3: (4, 8, 0.5), 4: (4, 8, 0.5), 6: (4, 4, 0.5)}[number]
        fy = cell[:, 1] * nv
        fx = cell[:, 0] * nu + np.where(np.floor(fy) % 2 == 0, shift, 0.0)
        core = np.abs(fx % 1 - 0.5) < 0.3
        if number != 2:
            core &= np.abs(fy % 1 - 0.5) < 0.2
        picture = {2: "plank", 3: "brick", 4: "brick", 6: "tile"}[number]
        gap = (np.asarray(Image.open(os.path.join(DETAILS, picture + ".png")))[..., 3] / 255.0).mean()
        middle = float(lum[core].mean())
        if number in (3, 4):  # mortar: its own colour, as weathered as the bricks' middles are
            worn = np.median(linear(seen[core & (lum > np.quantile(lum, 0.3))]).mean(1)) / body.mean()
            colour, factor = srgb(joint * min(worn, 1.0)), 0.0
            between = float(colour @ (0.3, 0.59, 0.11))
        else:
            colour, factor = srgb(joint) / srgb(body), 1.0
            between = middle * float(colour @ (0.3, 0.59, 0.11))
        gain = float(lum.mean()) / (middle * (1 - gap) + between * gap)
        out[number] = [*colour, factor, float(np.median(lum)), min(max(gain, 0.8), 1.1)]
    return out


def main(args):
    names = [a for a in args[1:] if not a.startswith("--")]
    if not names:
        sys.exit(__doc__)
    import shutil

    from md3 import read_md3
    from PIL import Image

    textures = {n: rebake.committed("textures", n + ".png") for n in names}
    with tempfile.TemporaryDirectory(prefix="detail_maps_") as tmp:
        opts = {"model": args[0], "dir": tmp, "bake": "--no-bake" not in args,
                "sizes": {n: Image.open(p).size[0] for n, p in textures.items()}}
        run = subprocess.run([rebake.RENDER, "-b", "--python", os.path.abspath(__file__), "--", "--inner", json.dumps(opts)],
                             capture_output=True, text=True)
        if run.returncode != 0 or "Traceback" in run.stderr + run.stdout:
            sys.exit(run.stdout[-3000:] + run.stderr[-3000:] + "\ndetail_maps: the Blender run failed")
        failed = False
        for n in names:
            md3 = rebake.committed("models", n + ".md3")
            c = rebake.compare_md3(os.path.join(tmp, n + ".md3"), md3)
            made = json.load(open(os.path.join(tmp, n + ".json")))
            uvs = read_md3(md3)[2]
            if c["moved"] or c["uv"] or len(uvs) != len(made["corners"]):
                print("%s: the script's model is not the committed .md3 (%s): export it first" % (n, c["why"]))
                failed = True
                continue
            used = {int(k): v for k, v in made["used"].items()}
            table = rows(textures[n], uvs, made["corners"], used)
            to = md3[:-4] + ".detail"
            with open(to, "wb") as f:
                f.write(struct.pack("<4si", b"DTL1", len(uvs)))
                f.write(struct.pack("<%df" % (6 * ROWS), *(x for row in table for x in row)))
                f.write(struct.pack("<%df" % (3 * len(uvs)), *(x for corner in made["corners"] for x in corner)))
            print("%s: %d corners, %d kB, layers %s" % (to, len(uvs), os.path.getsize(to) // 1024, sorted(used)))
            for k in sorted(used):
                print("  %d %s" % (k, " ".join("%.2f" % x for x in table[k])))
            if os.path.exists(os.path.join(tmp, n + "_e.png")):
                shutil.copy(os.path.join(tmp, n + "_e.png"), textures[n][:-4] + "_e.png")
        if failed:
            sys.exit(1)


if __name__ == "__main__":
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]
    if argv[:1] == ["--inner"]:
        inner(json.loads(argv[1]))
    else:
        main(argv)
