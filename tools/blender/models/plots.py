"""What stands on a building plot besides its building (plan map-stages; design.md Maps, Plots): the same for every
building. Static decor as village.py, whose materials, building parts, bake and export it uses: real metres, origin on
the ground at the plot's middle, the front to -Y here (+z in the game's frame). All within the plot, 13 m a side.

    CLI:  tools/render.sh -b --python tools/blender/models/plots.py -- [--export] [--bake] [--only plot_ruin] [--review OUT_DIR]

* plot_ruin: a house burnt 35 years ago: its ring of sill stones 7.4 x 5.4 m, gaps in it, grass over the floor, the
  heap of the hearth, three black stumps of its posts, a rotten beam. Boxes: the heap, the stumps.
* plot_scaffold: a house going up: walls 7 x 5 m of fresh logs to 1.6 m with the door's gap, the corner posts and a
  ridge beam already up, a scaffold of poles and planks along the front and the left, a ladder, a pile of logs, a chopping
  block. Boxes: the walls with the scaffold, the pile.
* plot_burnt: the same house burnt down lately: charred walls broken off at all heights, fallen rafters, ash, embers dead.
  Box: the walls.
"""

import math
import os
import random
import sys

import bpy
from mathutils import Vector as V

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import common  # noqa: E402
import village  # noqa: E402
from village import LOG_R, box, log, log_walls, sill_stones, stone  # noqa: E402
from common import REPO, ellipsoid  # noqa: E402

SINK = village.SINK
W, D = 7.0, 5.0

village.COL.update({
    "char": (0.045, 0.040, 0.037), "char_dark": (0.02, 0.018, 0.017), "char_pale": (0.12, 0.11, 0.105),
    "fresh": (0.50, 0.36, 0.20), "fresh_dark": (0.30, 0.20, 0.11), "fresh_pale": (0.66, 0.50, 0.31),
    "ash": (0.20, 0.19, 0.18),
})
village_materials = village.materials


def materials():
    M = village_materials()
    for col in ("char", "fresh"):
        M.update({col + "_" + a: village.wood_material(a, col) for a in "xyz"})
    M.update({"fresh_planks_" + a: village.planks_material(a, "fresh", "fresh_planks") for a in "xy"})
    M["ash"] = village.flat_material("ash", "ash", 0.35)
    common.detail(M["ash"], "turf")
    return M


def wood_as(M, col):
    """The materials with the logs of colour `col`: village.py's parts take them by the wood's names."""
    return {**M, **{"wood_" + a: M[col + "_" + a] for a in "xyz"}}


def build_plot_ruin(b, M):
    rnd = random.Random(4)
    w, d = 7.4, 5.4
    n = 34
    for k in range(n):  # the ring, some of it gone
        if k in (0, 1, 9, 19, 20, 27):
            continue
        s = (k + rnd.uniform(-0.2, 0.2)) / n * 2 * (w + d)
        if s < w:
            p = (s - w / 2, -d / 2)
        elif s < w + d:
            p = (w / 2, s - w - d / 2)
        elif s < 2 * w + d:
            p = (w / 2 - (s - w - d), d / 2)
        else:
            p = (-w / 2, d / 2 - (s - 2 * w - d))
        r = rnd.uniform(0.24, 0.36)
        stone(b, M, (p[0] + rnd.uniform(-0.12, 0.12), p[1] + rnd.uniform(-0.12, 0.12), 0.05), (r * 1.3, r * 1.1, r * 0.8), 400 + k)
    b.add(ellipsoid((0, 0, -0.1), (3.5, 2.5, 0.26), n=20, rings=6), M["turf"], "root", "floor")
    for k in range(16):  # the hearth's heap
        a, r = rnd.uniform(0, 2 * math.pi), rnd.uniform(0.0, 0.75)
        s = rnd.uniform(0.2, 0.34)
        stone(b, M, (1.5 + r * math.cos(a), 0.9 + r * math.sin(a), 0.12 + 0.75 * (1 - r / 0.75) * rnd.uniform(0.6, 1)), (s * 1.2, s, s * 0.85), 500 + k)
    for (x, y, h), lean in (((-3.5, -2.5, 1.5), 0.12), ((3.55, 2.45, 1.05), -0.1), ((-3.45, 2.5, 0.7), 0.05)):
        b.add(log((x, y, -SINK), (x + lean, y - lean / 2, h), 0.15), M["char_z"], "root", "stump")
        b.add(log((x + lean * 0.9, y - lean * 0.45, h - 0.15), (x + lean * 1.4, y - lean * 0.7, h + 0.22), 0.07, n=6), M["char_z"], "root", "stump")
    b.add(log((-2.9, 1.7, 0.16), (0.3, 0.5, 0.2), 0.14), M["char_x"], "root", "beam")
    b.add(log((-1.6, -1.6, 0.14), (-0.2, -0.4, 0.17), 0.1), M["char_x"], "root", "beam")


def build_plot_scaffold(b, M):
    F = wood_as(M, "fresh")
    h = 1.6
    log_walls(b, F, W, D, h, holes={"front": [(-0.5, 0.5, 0.0, 3.0)], "left": [(-0.35, 0.35, 0.95, 3.0)]}, seed=11)
    sill_stones(b, M, W, D, 11)
    for x in (-W / 2, 0.0, W / 2):  # the posts of the roof to come, its ridge beam over them
        b.add(log((x, 0, -SINK), (x, 0, 4.3), 0.12), F["wood_z"], "root", "post")
    b.add(log((-W / 2 - 0.4, 0, 4.4), (W / 2 + 0.4, 0, 4.4), 0.12), F["wood_x"], "root", "ridge")
    for s in (-1, 1):  # the first rafters
        for x in (-W / 2, -W / 2 + 1.4):
            b.add(log((x, 0, 4.45), (x, s * (D / 2 + 0.1), h), 0.07, n=6), F["wood_y"], "root", "rafter")
    y0, y1 = -D / 2 - 0.45, -D / 2 - 1.35  # the scaffold along the front
    for x in (-3.6, -1.4, 1.4, 3.6):
        for y in (y0, y1):
            b.add(log((x, y, -SINK), (x, y, 3.0 if y == y1 else 2.3), 0.06, n=6), M["wood_z"], "root", "pole")
        b.add(log((x, y0 + 0.12, 1.95), (x, y1 - 0.2, 1.95), 0.05, n=6), M["wood_y"], "root", "pole")
    b.add(log((-3.9, y1, 1.85), (3.9, y1, 1.85), 0.05, n=6), M["wood_x"], "root", "pole")
    b.add(log((-3.9, y1, 2.8), (3.9, y1, 2.8), 0.045, n=6), M["wood_x"], "root", "rail")
    b.add(log((-3.6, y1, 0.1), (-1.4, y1, 1.85), 0.045, n=6), M["wood_x"], "root", "brace")
    b.add(log((3.6, y1, 0.1), (1.4, y1, 1.85), 0.045, n=6), M["wood_x"], "root", "brace")
    for k, y in enumerate((y0 - 0.12, y0 - 0.43, y0 - 0.74)):
        b.add(box((0.1 * (k - 1), y, 2.03), (7.6, 0.28, 0.05)), F["fresh_planks_x"], "root", "plank")
    for x in (2.2, 2.65):  # the ladder up to it
        b.add(log((x, y1 - 0.95, -SINK), (x, y1 - 0.02, 2.6), 0.04, n=6), M["wood_z"], "root", "ladder")
    for k in range(7):
        t = (k + 1) / 8
        b.add(log((2.17, y1 - 0.95 + 0.93 * t, 2.6 * t), (2.68, y1 - 0.95 + 0.93 * t, 2.6 * t), 0.025, n=5), M["wood_x"], "root", "rung")
    for row, count in enumerate((4, 3, 2)):  # the logs to come
        for k in range(count):
            x = 5.0 + (k - (count - 1) / 2) * 0.3
            b.add(log((x, -1.8, 0.15 + row * 0.26), (x, 2.0, 0.15 + row * 0.26), LOG_R), F["wood_y"], "root", "pile")
    b.add(log((-4.9, -1.0, -SINK), (-4.9, -1.0, 0.5), 0.27, n=10), F["wood_z"], "root", "block")
    b.add(log((-4.95, -1.05, 0.52), (-4.45, -1.35, 0.95), 0.025, n=5), M["wood_z"], "root", "axe")
    b.add(box((-4.93, -1.04, 0.56), (0.06, 0.22, 0.13)), M["iron"], "root", "axe")


def build_plot_burnt(b, M):
    C = wood_as(M, "char")
    rnd = random.Random(9)
    # Broken off at all heights: each stretch of wall ends at its own.
    holes = {}
    for wall, half in (("front", W / 2), ("back", W / 2), ("left", D / 2), ("right", D / 2)):
        a = -half - 0.4
        cuts = []
        while a < half + 0.4:
            step = rnd.uniform(0.7, 1.3)
            low = {"front": 0.5, "back": 1.4, "left": 1.0, "right": 0.7}[wall]
            cuts.append((a, a + step, low * rnd.uniform(0.6, 1.5) + 0.15, 9.0))
            a += step
        holes[wall] = cuts
    holes["front"].append((-0.6, 0.6, 0.0, 9.0))
    log_walls(b, C, W, D, 2.3, holes=holes, seed=12)
    sill_stones(b, M, W, D, 12)
    b.add(ellipsoid((0, 0, -0.08), (3.4, 2.4, 0.3), n=20, rings=6), M["ash"], "root", "ash")
    for p0, p1, r in (((-3.0, -1.2, 0.2), (0.4, 2.3, 1.7), 0.1), ((-1.0, 2.2, 1.5), (0.9, -1.4, 0.2), 0.09), ((2.6, 2.3, 1.3), (1.4, -1.7, 0.2), 0.1),
                      ((-2.7, 1.2, 0.25), (2.9, 0.5, 0.35), 0.13), ((0.4, -1.0, 0.2), (2.9, -1.9, 0.3), 0.09), ((-2.2, -4.3, 0.1), (-0.9, -2.7, 0.55), 0.09)):
        b.add(log(p0, p1, r), C["wood_x"], "root", "rafter")
    for x, y, h in ((-W / 2, 0, 3.1), (W / 2, 0, 2.2)):
        b.add(log((x, y, -SINK), (x + 0.1, y, h), 0.12), C["wood_z"], "root", "post")
        b.add(log((x + 0.08, y, h - 0.15), (x + 0.16, y, h + 0.35), 0.06, n=5), C["wood_z"], "root", "post")
    for k in range(10):
        a, r = rnd.uniform(0, 2 * math.pi), rnd.uniform(0.3, 1.9)
        c = V((r * 1.3 * math.cos(a), r * math.sin(a), 0.24))
        d = V((math.cos(a * 3), math.sin(a * 3), rnd.uniform(-0.1, 0.25))) * rnd.uniform(0.25, 0.5)
        b.add(log(c - d, c + d, rnd.uniform(0.05, 0.09), n=6), C["wood_x"], "root", "chunk")


BUILDERS = {"plot_ruin": build_plot_ruin, "plot_scaffold": build_plot_scaffold, "plot_burnt": build_plot_burnt}
# village.py's build, bake, export and review, on this script's models.
village.COLL = "plots_new"
village.BUILDERS, village.MODELS = BUILDERS, list(BUILDERS)
village.materials = materials
village.TEX_SIZE = {}
village.BOOST = {}
village.SHARP = {}
build, export, review = village.build, village.export, village.review


if __name__ == "__main__" and "--" in sys.argv:
    args = sys.argv[sys.argv.index("--") + 1 :]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    only = args[args.index("--only") + 1].split(",") if "--only" in args else None
    exporting = "--export" in args
    tex_dir = os.path.join(REPO, "media", "textures", "decor", "buildings")
    objs = build(bake=exporting or "--bake" in args, tex_dir=tex_dir if exporting else None, only=only)
    if "--review" in args:
        review(args[args.index("--review") + 1], objs)
    if exporting:
        export(objs, os.path.join(REPO, "media", "models", "decor", "buildings"))
