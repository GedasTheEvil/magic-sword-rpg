"""Writes a building's detail map (plan building-detail-textures): <name>.detail beside its .md3, which tiling picture
each face gets from close by and in which direction, from the materials' detail() (tools/blender/models/common.py), and
<name>_e.png beside its texture where it has fieldstones (their distance to the joint). The .md3 and the texture stay as
they are: refuses when the script's mesh or UVs no longer match the committed .md3.

    python3 tools/blender/detail_maps.py <model.py> NAME... [--no-bake]     # --no-bake: the .detail only (quick)

The file (little endian; src/model/detail_map.cpp reads it): "DTL1", the corners' count, 16 rows (layer 0 to 15) of 6
floats: the joint's colour, 1 when it is a factor on the wall's colour, the layer's mean brightness in this building's
texture, the factor that keeps it with the picture's joints; then per triangle corner, in the .md3's order: u, v (float,
in pictures), the layer (float); a window's pane has no layer (0) and in u how strongly it glows at night (panes(); plan
night-lights); then a byte a triangle, 1 where its back can be seen: the game draws the others' fronts
only (all 1: the whole building from both sides).
Blender: tools/render.sh. Needs numpy and PIL.
"""

import json
import math
import os
import struct
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)
import rebake  # noqa: E402

ROWS = 16
OPEN = 0.15  # a mesh with more of its backs seen is no closed body: drawn from both sides as a whole
DETAILS = os.path.join(HERE, "..", "..", "media", "textures", "detail")


def parts(mesh):
    """Per vertex the number of the loose part (a log, a board, a roof slab) it belongs to."""
    parent = list(range(len(mesh.vertices)))

    def find(a):
        while parent[a] != a:
            parent[a] = parent[parent[a]]
            a = parent[a]
        return a

    for e in mesh.edges:
        parent[find(e.vertices[0])] = find(e.vertices[1])
    return [find(i) for i in range(len(parent))]


def grain_axes(mesh, part):
    """Per loose part the way it is longest, and whether it is clearly longer that way."""
    import numpy as np

    co, roots = np.array([v.co for v in mesh.vertices]), np.array(part)
    out = {}
    for r in np.unique(roots):
        pts = co[roots == r]
        _, s, vt = np.linalg.svd(pts - pts.mean(0), full_matrices=False)
        out[r] = (vt[0], len(s) > 1 and s[0] > 1.6 * s[1])
    return out


def longest(mesh, polygon):
    """The way a face's longest edge runs (a frame's side), None when it is about as wide as long."""
    vs = [mesh.vertices[v].co for v in mesh.polygons[polygon].vertices]
    edges = sorted((b - a for a, b in zip(vs, vs[1:] + vs[:1])), key=lambda e: -e.length)
    across = max((e.length for e in edges if abs(e.normalized().dot(edges[0].normalized())) < 0.8), default=0.0)
    return edges[0].normalized() if len(vs) == 4 and edges[0].length > 1.5 * across else None


def sides(mesh, part):
    """Per polygon the mean normal of its side: the faces of its part that look about the same way (an eighth of a turn,
    a third of a quarter up). A bumpy roof slab or a round tower's side lies on one plane, without steps between its faces."""
    from mathutils import Vector as V

    def side(p):
        n = p.normal
        up = 2 if abs(n.z) > 0.94 else 1 if abs(n.z) > 0.35 else 0
        turn = 0 if up == 2 else round(math.degrees(math.atan2(n.y, n.x)) / 45) % 8
        return part[p.vertices[0]], up, turn, n.z > 0

    total = {}
    for p in mesh.polygons:
        total[side(p)] = total.get(side(p), V()) + p.normal * p.area
    return [total[side(p)].normalized() for p in mesh.polygons]


def gradients(co, uv):
    """Of a triangle's coordinates uv: the ways they grow in space, per metre (None: no area)."""
    e1, e2 = co[1] - co[0], co[2] - co[0]
    a, b, c = e1.dot(e1), e1.dot(e2), e2.dot(e2)
    det = a * c - b * b
    if det < 1e-12:
        return None
    r1, r2 = (e1 * c - e2 * b) / det, (e2 * a - e1 * b) / det
    return [r1 * (uv[1][k] - uv[0][k]) + r2 * (uv[2][k] - uv[0][k]) for k in (0, 1)]


def fitted(mesh, tri, pattern, cell):
    """A thin face whose "pattern" uv is a mere unit square (an arch's inside, a slab's edge): whole courses along it,
    half or whole bricks across it."""
    poly = mesh.polygons[tri.polygon_index]
    ks = list(poly.loop_indices)
    if len(ks) != 4:
        return None
    vs = [mesh.vertices[mesh.loops[k].vertex_index].co for k in ks]
    long_, wide = ((vs[1] - vs[0]).length + (vs[2] - vs[3]).length) / 2, ((vs[2] - vs[1]).length + (vs[3] - vs[0]).length) / 2
    turned = long_ < wide
    at = dict(zip(ks, ((0, 0), (1, 0), (1, 1), (0, 1))))
    courses, bricks = max(1, round(max(long_, wide) / cell[1])), max(1, round(2 * min(long_, wide) / cell[0])) / 2
    out = []
    for k in tri.loops:
        s, w = at[k][::-1] if turned else at[k]
        out.append((w * bricks, s * courses))
    return out


PANE_FOOT, PANE_HEAD = 1.0, 0.55  # a lit pane's glow at its foot and its head: the hearth and the candles are below


def panes(mesh, part):
    """Per triangle of a window's pane (a dark material: "pane", "glass"; upright, on a part as high as a window) its corners'
    glow at night (plan night-lights); not a chimney's mouth nor the dark strip under a floor."""
    z = {}
    for v in mesh.vertices:
        lo, hi = z.get(part[v.index], (v.co.z, v.co.z))
        z[part[v.index]] = min(lo, v.co.z), max(hi, v.co.z)
    out = {}
    for tri in mesh.loop_triangles:
        lo, hi = z[part[tri.vertices[0]]]
        if (not mesh.materials[tri.material_index].name.split(".")[0].endswith(("pane", "glass"))
                or abs(mesh.polygons[tri.polygon_index].normal.z) > 0.7 or hi - lo < 0.15 or hi < 0.8):
            continue
        out[tri.index] = [PANE_FOOT + (PANE_HEAD - PANE_FOOT) * (mesh.vertices[v].co.z - lo) / (hi - lo) for v in tri.vertices]
    return out


def corners(obj, C):
    """[(u, v, layer number)] per triangle corner, each layer's settings, the square metres a material without one covers."""
    from mathutils import Vector as V

    mesh = obj.data
    mesh.calc_loop_triangles()
    pattern = mesh.uv_layers["pattern"].data
    specs = [json.loads(m["detail"]) if "detail" in m else None for m in mesh.materials]
    part = parts(mesh)
    grain, plane, glow = grain_axes(mesh, part), sides(mesh, part), panes(mesh, part)
    out, used, bare = [], {}, {}
    unit = {a: V([float(a == k) for k in "xyz"]) for a in "xyz"}
    for tri in mesh.loop_triangles:
        spec = specs[tri.material_index]
        co = [mesh.vertices[v].co for v in tri.vertices]
        n = mesh.polygons[tri.polygon_index].normal
        if spec is None:
            name = mesh.materials[tri.material_index].name
            bare[name] = bare.get(name, 0.0) + tri.area
            out += [(g, 0.0, 0) for g in glow.get(tri.index, (0.0, 0.0, 0.0))]
            continue
        layer, axis, cell, uv = spec["layer"], spec["axis"], spec["cell"], None
        if layer in ("brick", "header", "tile", "shingle") or (layer == "plank" and axis is None):
            sizes = cell if isinstance(cell, list) else (cell, 1.0)
            if spec["rows"]:  # from above, as the material's own coordinates
                uv = [(p.x, p.y) if spec["rows"] == "x" else (-p.y, p.x) for p in co]
            else:
                uv = [tuple(pattern[k].uv) for k in tri.loops]
            grow = gradients(co, uv)
            lengths = [g.length for g in grow] if grow else (0, 0)
            square = min(lengths) > 0 and abs(grow[0].normalized().dot(grow[1].normalized())) < 0.3
            uv = [(u / sizes[0], v / sizes[1]) for u, v in uv]
            if not (square and min(lengths) > (0.5 if spec["rows"] else 0.8) and max(lengths) < 1.25):
                uv = fitted(mesh, tri, pattern, sizes) if layer in ("brick", "header") else None
                layer = {"brick": "brick" if uv else "clay", "header": "brick" if uv else "clay", "tile": "clay"}.get(layer, "wood")
            elif layer in ("tile", "shingle") and grow[1].z > 0:  # their v runs down the slope; the odd rows stay odd
                uv = [(u, 1 - v) for u, v in uv]
        elif layer == "plank" and abs(n[" xyz".index(axis) - 1]) < 0.7:  # the boards' faces, their seams at whole steps
            up = max((a for a in "xyz" if a != axis), key=lambda a: abs(unit[a].cross(n).length))
            uv = [(p.dot(unit[axis]) / cell, p.dot(unit[up])) for p in co]
        if uv is None:
            m = n
            if layer in ("wood", "plank", "paint"):
                layer = "paint" if layer == "paint" else "wood"
                way, long = grain[part[tri.vertices[0]]]
                d = V(way) if long else longest(mesh, tri.polygon_index) or unit[axis or "z"]
                along = d - n * d.dot(n)
                if along.length < 0.5 and long:  # a sawn end: weak fibres, on a coned one out from its middle
                    layer = "paint"
                if along.length < (0.01 if long else 0.5):  # no way along it: a flat end, a piece without a longer side
                    along = min((unit[a] - n * unit[a].dot(n) for a in "xyz"), key=lambda v: -round(v.length, 2))
            if layer not in ("wood", "paint"):
                m = plane[tri.polygon_index]
                if m.dot(n) < 0.5:
                    m = n
                along = unit["y" if abs(m.z) > 0.94 else "z"]
                along = along - m * along.dot(m)
            along = along.normalized()
            across = along.cross(m).normalized()
            uv = [(p.dot(across), p.dot(along)) for p in co]
        number, size = C.DETAIL[layer]
        if spec["layer"] == layer or number not in used:
            used[number] = spec
        out += [(u / size[0], v / size[1], number) for u, v in uv]
    return out, used, bare


def backs_met(md3):
    """In Blender. By triangle 1 when one of 120 rays from its back leaves the building over the ground: finds every
    wrongly wound face, misses what is seen through a slit."""
    import random

    from mathutils import Vector as V
    from mathutils.bvhtree import BVHTree
    from md3 import read_md3

    points = [V(p) for p in read_md3(md3)[0][0]]
    lo, hi = ([f(p[k] for p in points) for k in range(3)] for f in (min, max))
    tree = BVHTree.FromPolygons(points, [(i, i + 1, i + 2) for i in range(0, len(points), 3)], all_triangles=True)
    rng = random.Random(1)
    ways = [V([rng.gauss(0, 1) for _ in range(3)]).normalized() for _ in range(400)]

    def leaves(o, d):
        if tree.ray_cast(o, d)[0] is not None:
            return False
        if d.y >= 0 or o.y <= 0:
            return True
        x, z = (o[k] - d[k] / d.y * o.y for k in (0, 2))  # through the ground under the house: nobody looks from there
        return not (lo[0] < x < hi[0] and lo[2] < z < hi[2])

    out = []
    for i in range(0, len(points), 3):
        a, b, c = points[i:i + 3]
        back = (c - a).cross(b - a)
        seen = 0
        if back.length > 1e-9:
            back.normalize()
            for w in ((1, 1, 1), (6, 1, 1), (1, 6, 1), (1, 1, 6)):
                o = (a * w[0] + b * w[1] + c * w[2]) / sum(w) + back * 1e-3
                if any(leaves(o, d if d.dot(back) > 0 else -d) for d in rng.sample(ways, 30)):
                    seen = 1
                    break
        out.append(seen)
    return out


def open_backs(points):
    """By triangle 1 when the point behind it does not lie inside a closed body (the winding number there, the sum of
    the solid angles of all triangles): finds every open sheet, misses a wrongly wound face of a closed body."""
    import numpy as np

    p = np.array(points, dtype=np.float32).reshape(-1, 3, 3)
    front = np.cross(p[:, 1] - p[:, 0], p[:, 2] - p[:, 0])
    size = np.linalg.norm(front, axis=1)
    at = p.mean(1) - front / np.maximum(size, 1e-12)[:, None] * 1e-3
    out = np.zeros(len(p), dtype=np.uint8)
    solid = p[size > 1e-9]
    for i in range(0, len(p), 256):
        a, b, c = (solid[None, :, k] - at[i:i + 256, None] for k in range(3))
        la, lb, lc = (np.sqrt(np.einsum("ijk,ijk->ij", v, v)) for v in (a, b, c))
        dot = lambda u, v: np.einsum("ijk,ijk->ij", u, v)  # noqa: E731
        angle = np.arctan2(dot(a, np.cross(b, c)), la * lb * lc + dot(a, b) * lc + dot(b, c) * la + dot(c, a) * lb)
        out[i:i + 256] = angle.sum(1) / (2 * np.pi) < 0.9
    out[size <= 1e-9] = 0
    return out.tolist()


def turned(points):
    """By triangle 1 when it runs along an edge the same way as another: one of the two is wrongly wound."""
    key = [tuple(round(x, 3) for x in p) for p in points]
    ways = {}
    for i in range(len(key)):
        a, b = key[i], key[i - 2 if i % 3 == 2 else i + 1]
        if a != b:
            ways.setdefault((a, b), []).append(i // 3)
    out = [0] * (len(key) // 3)
    for same in ways.values():
        for t in same if len(same) > 1 else ():
            out[t] = 1
    return out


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
        data, used, bare = corners(obj, common)
        with open(os.path.join(opts["dir"], name + ".json"), "w") as f:
            json.dump({"corners": data, "used": used, "bare": bare,
                       "backs": backs_met(os.path.join(opts["dir"], name + ".md3"))}, f)
        if opts["bake"] and any("edge" in m.node_tree.nodes for m in obj.data.materials):
            common.bake_edges(obj, os.path.join(opts["dir"], name + "_e.png"), opts["sizes"][name], name)


# The layers with cells: the picture, its cells along u and v, the even rows' shift (src/render/detail.cpp).
CELLS = {2: ("plank", 5, 0, 0.0), 3: ("brick", 4, 8, 0.5), 4: ("net", 10, 10, 0.0), 6: ("tile", 4, 4, 0.5), 11: ("shingle", 4, 4, 0.5)}
SPREAD = 12.0  # texels, as in lighting.cpp
LUM = (0.3, 0.59, 0.11)


def rows(texture, edges, uvs, data, used):
    """The header's rows, measured on the building's own texture: the joints' colour, and the gain that keeps the mean
    brightness, from the shader's own steps (lighting.cpp, detailed) at 40000 points of the layer."""
    import numpy as np
    from PIL import Image

    img = Image.open(texture).convert("RGB")
    rgb = np.asarray(img, dtype=float) / 255
    size = rgb.shape[0]
    low = np.asarray(img.resize((size // 8, size // 8), Image.BOX), dtype=float) / 255
    edge = np.asarray(Image.open(edges).convert("L"), dtype=float) / 255 if edges and os.path.exists(edges) else None
    uv, d = np.array(uvs).reshape(-1, 3, 2), np.array(data, dtype=float).reshape(-1, 3, 3)
    linear = lambda c: np.where(c <= 0.04045, c / 12.92, ((c + 0.055) / 1.055) ** 2.4)  # noqa: E731
    srgb = lambda c: np.where(c <= 0.0031308, c * 12.92, 1.055 * np.maximum(c, 0) ** (1 / 2.4) - 0.055)  # noqa: E731
    smooth = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(np.clip((x - a) / (b - a), 0, 1))  # noqa: E731

    def read(picture, at):
        n = picture.shape[0]
        return picture[np.clip(((1 - at[:, 1]) * n).astype(int), 0, n - 1), np.clip((at[:, 0] * n).astype(int), 0, n - 1)]

    out = [[0.0, 0.0, 0.0, 1.0, 1.0, 1.0] for _ in range(ROWS)]
    rng = np.random.default_rng(1)
    for number, spec in used.items():
        t = np.nonzero(d[:, 0, 2] == number)[0]
        e1, e2 = uv[t, 1] - uv[t, 0], uv[t, 2] - uv[t, 0]
        area = np.abs(e1[:, 0] * e2[:, 1] - e1[:, 1] * e2[:, 0])
        if number not in CELLS and number != 5 or area.sum() <= 0:
            continue
        pick = t[rng.choice(len(t), 40000, p=area / area.sum())]
        w = rng.dirichlet((1, 1, 1), len(pick))[..., None]
        at, q = (uv[pick] * w).sum(1), (d[pick] * w).sum(1)[:, :2]
        seen = read(rgb, at)
        if number == 5:  # the joint 0.42 of the stone's colour, where the edge picture is dark (the stone's own there)
            if edge is None:
                continue
            e = read(edge, at)
            stone = np.median(seen[e > 0.35] @ LUM)
            near = np.where(e > 0.15, np.maximum(seen @ LUM, stone * (e < 0.35)), 0.42 * stone)
            out[5][5] = float(np.clip((seen @ LUM).mean() / near.mean(), 0.8, 1.3))
            continue
        picture, nu, nv, shift = CELLS[number]
        g1, g2 = d[pick, 1, :2] - d[pick, 0, :2], d[pick, 2, :2] - d[pick, 0, :2]
        det = g1[:, 0] * g2[:, 1] - g1[:, 1] * g2[:, 0]
        det = np.where(np.abs(det) < 1e-12, 1e-12, det)
        h1, h2 = uv[pick, 1] - uv[pick, 0], uv[pick, 2] - uv[pick, 0]
        du, dv = (h1 * g2[:, 1:] - h2 * g1[:, 1:]) / det[:, None], (h2 * g1[:, :1] - h1 * g2[:, :1]) / det[:, None]
        cu, cv = q[:, 0] * nu, q[:, 1] * nv
        s = np.where(np.floor(cv) % 2 == 0, shift, 0.0)
        tu = (np.floor(cu + s) + 0.5 - s - cu) / nu
        tv = (np.floor(cv) + 0.5 - cv) / nv if nv else 0 * cu
        mean = float(np.median(seen @ LUM))

        def cell_at(tu):
            off = (du * tu[:, None] + dv * tv[:, None]) * size
            off *= np.minimum(1, SPREAD / np.maximum(np.hypot(*off.T), 1e-3))[:, None]
            there = read(rgb, at + off / size)
            return np.where((there @ LUM)[:, None] < 0.05, seen, there)

        cell, left, right = cell_at(tu), cell_at(tu - 0.32 / nu), cell_at(tu + 0.32 / nu)
        best = np.where((left @ LUM > right @ LUM)[:, None], left, right)
        mended = best + (cell - best) * smooth(0.45, 0.62, (cell @ LUM) / np.maximum(best @ LUM, 0.01))[:, None]
        cell = np.where((cell @ LUM)[:, None] < 0.7 * mean, mended, cell)
        around = read(low, at)
        joint, body = np.array(spec["joint"]), np.array(spec["body"])
        if number in (3, 4):  # mortar: its own colour, as weathered as the bricks' middles are
            core = cell[(cell @ LUM) > np.quantile(cell @ LUM, 0.3)]
            worn = np.median(linear(core).mean(1)) / body.mean()
            colour, factor = srgb(joint * min(worn, 1.0)), 0.0
            between = colour * np.clip((around @ LUM) / mean, 0.3, 1.3)[:, None]
        else:
            colour, factor = srgb(joint) / srgb(body), 1.0
            between = cell * colour
        gap = read(np.asarray(Image.open(os.path.join(DETAILS, picture + ".png")), dtype=float)[..., 1] / 255, q % 1)[:, None]
        near = (cell + (between - cell) * gap) @ LUM
        out[number] = [*colour, factor, mean, float(np.clip((seen @ LUM).mean() / near.mean(), 0.8, 1.3))]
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
            points, _, uvs = read_md3(md3)[:3]
            if c["moved"] or c["uv"] or len(uvs) != len(made["corners"]):
                print("%s: the script's model is not the committed .md3 (%s): export it first" % (n, c["why"]))
                failed = True
                continue
            used = {int(k): v for k, v in made["used"].items()}
            made_edges, edges = os.path.join(tmp, n + "_e.png"), textures[n][:-4] + "_e.png"
            if os.path.exists(made_edges):
                shutil.copy(made_edges, edges)
            table = rows(textures[n], edges, uvs, made["corners"], used)
            backs = [max(b) for b in zip(open_backs(points[0]), turned(points[0]), made["backs"])]
            if sum(backs) > OPEN * len(backs):
                backs = [1] * len(backs)
            to = md3[:-4] + ".detail"
            with open(to, "wb") as f:
                f.write(struct.pack("<4si", b"DTL1", len(uvs)))
                f.write(struct.pack("<%df" % (6 * ROWS), *(x for row in table for x in row)))
                f.write(struct.pack("<%df" % (3 * len(uvs)), *(x for corner in made["corners"] for x in corner)))
                f.write(bytes(backs))
            print("%s: %d corners, %d kB, layers %s, %d of %d backs seen" % (
                os.path.basename(to), len(uvs), os.path.getsize(to) // 1024, sorted(used), sum(backs), len(backs)))
            for k in sorted(used):
                print("  %d %s" % (k, " ".join("%.2f" % x for x in table[k])))
            lit = sum(1 for corner in made["corners"][::3] if corner[2] == 0 and corner[0] > 0)
            print("  panes: %d triangles" % lit)
            if made["bare"]:
                print("  no detail: " + ", ".join("%s %.1f m2" % x for x in sorted(made["bare"].items())))
        if failed:
            sys.exit(1)


if __name__ == "__main__":
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]
    if argv[:1] == ["--inner"]:
        inner(json.loads(argv[1]))
    else:
        main(argv)
