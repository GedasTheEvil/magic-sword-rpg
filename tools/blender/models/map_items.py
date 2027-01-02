"""The things found on a map or bought of a fisherman (plan map-items): an apple, three fish, a lucky horseshoe. As mine.py, whose
picture it uses: real metres, lying on the ground at the origin.

    CLI:  tools/render.sh -b --python tools/blender/models/map_items.py -- [--export] [--only apple,...] [--review OUT_DIR]

* apple, dried_fish (split flat, headless, its ribs showing), smoked_fish (whole, brown, a cord through its tail), salted_fish (whole,
  silver, grains of salt on it): their inventory pictures alone (media/textures/inventory/misc/).
* lucky_horseshoe: its picture, and the decor model that lies in the grass (misc.tsv `lies`).
"""

import importlib
import math
import os
import random
import sys

import bpy
from mathutils import Matrix
from mathutils import Vector as V

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import common  # noqa: E402
import flora  # noqa: E402
import mine  # noqa: E402
import proving_grounds as pg  # noqa: E402

importlib.reload(common)
from common import REPO, ellipsoid, transform, tube  # noqa: E402

UP = V((0, 0, 1))
SHOE = 1.5  # the horseshoe a good half larger than life: it is to be seen in the grass
# The metres an item's picture shows; its one cell.
PICTURES = {"apple": 0.098, "dried_fish": 0.30, "smoked_fish": 0.30, "salted_fish": 0.30, "lucky_horseshoe": 0.20 * SHOE}
DECOR = ("lucky_horseshoe",)  # the ones with a model in the game


def materials():
    return {
        "apple": pg.material("mi_apple", (0.60, 0.44, 0.07), (0.62, 0.10, 0.04), (0.45, 0.03, 0.025), 14.0, (1, 1, 0.5)),
        "stalk": pg.material("mi_stalk", (0.08, 0.05, 0.03), (0.16, 0.10, 0.05), (0.25, 0.17, 0.09), 60.0),
        "leaf": pg.material("mi_leaf", (0.07, 0.17, 0.04), (0.15, 0.32, 0.07), (0.28, 0.46, 0.13), 40.0),
        "dried": pg.material("mi_dried", (0.36, 0.24, 0.11), (0.66, 0.50, 0.28), (0.84, 0.71, 0.47), 30.0, (1, 3, 1)),
        "rib": pg.material("mi_rib", (0.17, 0.09, 0.04), (0.30, 0.18, 0.08), (0.42, 0.27, 0.13), 40.0),
        "smoked": pg.material("mi_smoked", (0.12, 0.045, 0.012), (0.40, 0.17, 0.04), (0.72, 0.42, 0.12), 26.0, (1, 2, 1)),
        "smoked_fin": pg.material("mi_smoked_fin", (0.06, 0.025, 0.01), (0.17, 0.07, 0.02), (0.32, 0.15, 0.05), 40.0, (1, 4, 1)),
        "cord": pg.material("mi_cord", (0.40, 0.32, 0.20), (0.62, 0.52, 0.35), (0.78, 0.68, 0.49), 90.0),
        "silver": pg.material("mi_silver", (0.17, 0.23, 0.28), (0.42, 0.48, 0.52), (0.72, 0.76, 0.77), 26.0, (1, 2, 1)),
        "silver_fin": pg.material("mi_silver_fin", (0.11, 0.15, 0.19), (0.24, 0.30, 0.35), (0.40, 0.46, 0.50), 40.0, (1, 4, 1)),
        "salt": pg.material("mi_salt", (0.80, 0.82, 0.84), (0.93, 0.94, 0.95), (1.0, 1.0, 1.0), 80.0),
        "eye": pg.material("mi_eye", (0.01, 0.01, 0.01), (0.02, 0.02, 0.02), (0.04, 0.04, 0.04), 50.0),
        "iron": pg.material("mi_iron", (0.30, 0.29, 0.29), (0.55, 0.54, 0.53), (0.78, 0.77, 0.75), 40.0),
        "rust": pg.material("mi_rust", (0.10, 0.04, 0.02), (0.20, 0.09, 0.045), (0.30, 0.15, 0.08), 60.0),
    }


def build_apple(b, M):
    # Lying a little on its side, so that the stalk and its hollow show from above.
    tilt = Matrix.Rotation(math.radians(38), 3, "X")
    lift = V((0, -0.004, 0.036))

    def put(v):
        return tilt @ v + lift

    keys = [(V((0, 0, -0.030)), 0.010, 0.010), (V((0, 0, -0.033)), 0.020, 0.020), (V((0, 0, -0.022)), 0.033, 0.033),
            (V((0, 0, -0.002)), 0.040, 0.040), (V((0, 0, 0.018)), 0.038, 0.038), (V((0, 0, 0.029)), 0.027, 0.027),
            (V((0, 0, 0.031)), 0.018, 0.018), (V((0, 0, 0.0285)), 0.009, 0.009), (V((0, 0, 0.026)), 0.002, 0.002)]
    b.add(transform(tube(keys, sub=3, n=20, ref=V((0, 1, 0))), put), M["apple"], "root", "body")
    b.add(transform(tube([(V((0, 0, 0.022)), 0.0022, 0.0022), (V((0.002, 0, 0.036)), 0.002, 0.002), (V((0.008, 0.002, 0.050)), 0.0028, 0.0028)],
                         n=7), put), M["stalk"], "root", "stalk")
    leaf = [(V((0.003, 0, 0.040)), 0.001, 0.0006), (V((0.014, 0.006, 0.046)), 0.008, 0.0008), (V((0.027, 0.012, 0.046)), 0.007, 0.0008),
            (V((0.038, 0.016, 0.040)), 0.001, 0.0006)]
    b.add(transform(tube(leaf, sub=3, n=8, ref=UP), put), M["leaf"], "root", "leaf")


# A fish lies along X, its head at +X, its back to +Y; the picture shows it slantwise.
SLANT = Matrix.Rotation(math.radians(38), 3, "Z")


def slant(geo):
    return transform(geo, lambda v: SLANT @ v)


def flat(points, thick=0.0022):
    """A thin blade through (x, y, half width): a fin or a tail's lobe."""
    return slant(tube([(V((x, y, 0.014)), w, thick) for x, y, w in points], sub=3, n=8, ref=UP))


def fish(b, skin, fin, eye):
    """A whole fish, about 32 cm."""
    body = [(V((0.158, -0.002, 0.016)), 0.004, 0.003), (V((0.135, 0, 0.018)), 0.020, 0.013), (V((0.09, 0, 0.02)), 0.033, 0.018),
            (V((0.03, 0, 0.02)), 0.038, 0.019), (V((-0.04, 0, 0.018)), 0.028, 0.014), (V((-0.095, 0, 0.015)), 0.012, 0.008),
            (V((-0.115, 0, 0.014)), 0.010, 0.005)]
    b.add(slant(tube(body, sub=4, n=16, ref=UP)), skin, "root", "body")
    for way in (1, -1):  # the tail's two lobes
        b.add(flat([(-0.108, way * 0.003, 0.006), (-0.135, way * 0.017, 0.010), (-0.162, way * 0.034, 0.002)]), fin, "root", "tail")
    b.add(flat([(0.065, 0.034, 0.003), (0.03, 0.045, 0.011), (-0.01, 0.040, 0.003)]), fin, "root", "fin")
    b.add(flat([(-0.03, -0.029, 0.002), (-0.055, -0.033, 0.008), (-0.075, -0.026, 0.002)]), fin, "root", "fin")
    b.add(slant(tube([(V((0.085, -0.010, 0.038)), 0.004, 0.0015), (V((0.065, -0.016, 0.039)), 0.009, 0.0015), (V((0.045, -0.020, 0.037)), 0.003, 0.001)],
                     sub=3, n=8, ref=UP)), fin, "root", "fin")
    gill = [(V((0.108, 0.020, 0.034)), 0.0016, 0.0016), (V((0.098, 0.002, 0.0395)), 0.002, 0.002), (V((0.106, -0.019, 0.034)), 0.0016, 0.0016)]
    b.add(slant(tube(gill, sub=4, n=6, ref=UP)), fin, "root", "gill")
    b.add(slant(ellipsoid(V((0.132, 0.006, 0.0305)), (0.0045, 0.0045, 0.0025), n=10, rings=5)), eye, "root", "eye")


def build_smoked_fish(b, M):
    fish(b, M["smoked"], M["smoked_fin"], M["eye"])
    loop = [(V((-0.110, 0.013, 0.018)), 0.0022, 0.0022), (V((-0.108, 0, 0.024)), 0.0022, 0.0022), (V((-0.110, -0.013, 0.018)), 0.0022, 0.0022),
            (V((-0.128, -0.030, 0.014)), 0.0022, 0.0022), (V((-0.150, -0.052, 0.014)), 0.0022, 0.0022)]
    b.add(slant(tube(loop, sub=4, n=6, ref=UP)), M["cord"], "root", "cord")


def build_salted_fish(b, M):
    fish(b, M["silver"], M["silver_fin"], M["eye"])
    rnd = random.Random(5)
    for _ in range(46):
        x, y = rnd.uniform(-0.09, 0.115), rnd.gauss(0, 0.45)
        half = 0.037 * max(0.25, 1 - ((x - 0.035) / 0.15) ** 2)
        z = 0.02 + 0.018 * math.sqrt(max(0.0, 1 - min(1.0, abs(y)) ** 2)) * (half / 0.037)
        r = rnd.uniform(0.0018, 0.0036)
        b.add(slant(ellipsoid(V((x, y * half, z)), (r, r, r), n=5, rings=3)), M["salt"], "root", "salt")


def build_dried_fish(b, M):
    """Split along the back and opened flat, the head off."""
    body = [(V((0.135, 0, 0.008)), 0.020, 0.004), (V((0.115, 0, 0.009)), 0.046, 0.006), (V((0.06, 0, 0.009)), 0.056, 0.006),
            (V((-0.01, 0, 0.009)), 0.043, 0.006), (V((-0.07, 0, 0.009)), 0.020, 0.005), (V((-0.112, 0, 0.009)), 0.010, 0.004)]
    b.add(slant(tube(body, sub=4, n=16, ref=UP)), M["dried"], "root", "body")
    for way in (1, -1):
        b.add(flat([(-0.105, way * 0.003, 0.006), (-0.132, way * 0.017, 0.010), (-0.160, way * 0.033, 0.002)]), M["dried"], "root", "tail")
    spine = [(V((0.128, 0, 0.0145)), 0.003, 0.002), (V((0.02, 0, 0.0155)), 0.003, 0.002), (V((-0.112, 0, 0.0135)), 0.0018, 0.0015)]
    b.add(slant(tube(spine, sub=5, n=6, ref=UP)), M["rib"], "root", "spine")
    for k in range(9):
        x = 0.108 - 0.019 * k
        reach = 0.047 * max(0.3, 1 - ((x - 0.07) / 0.17) ** 2)
        for way in (1, -1):
            rib = [(V((x, 0, 0.0150)), 0.0015, 0.0012), (V((x - 0.008, way * reach * 0.55, 0.0147)), 0.0013, 0.001),
                   (V((x - 0.020, way * reach * 0.9, 0.0125)), 0.0008, 0.0008)]
            b.add(slant(tube(rib, sub=3, n=5, ref=UP)), M["rib"], "root", "rib")


def build_lucky_horseshoe(b, M):
    """Open end to -Y; a worn iron, three nail holes a side and the groove they sit in."""
    def put(geo, *rest):
        b.add(transform(geo, lambda v: v * SHOE), *rest)

    def at(deg, r=0.062, z=0.006):
        a = math.radians(deg)
        return V((r * 0.92 * math.sin(a), r * 1.12 * math.cos(a) - (0.018 if abs(deg) > 120 else 0), z))

    degs = [-152, -132, -105, -75, -40, 0, 40, 75, 105, 132, 152]
    put(tube([(at(d), 0.0125 if abs(d) < 120 else 0.010, 0.0055) for d in degs], sub=4, n=10, ref=UP), M["iron"], "root", "shoe")
    for way in (1, -1):
        put(tube([(at(way * d, 0.064, 0.0115), 0.0036, 0.0009) for d in (38, 60, 82, 104)], sub=4, n=6, ref=UP), M["rust"], "root", "groove")
        for d in (46, 70, 94):
            put(ellipsoid(at(way * d, 0.064, 0.0120), (0.0045, 0.0060, 0.0016), n=8, rings=4), M["eye"], "root", "hole")


pg.GROUP = ("decor", "village")
pg.COLL = "map_items_new"
pg.MODELS = list(PICTURES)
pg.BUILDERS = {name: globals()["build_" + name] for name in pg.MODELS}
pg.TEX_SIZE = dict.fromkeys(pg.MODELS, 256) | {"lucky_horseshoe": 128}
pg.AO = dict.fromkeys(pg.MODELS, 0.01) | {"apple": 0.004}
pg.materials = materials


def main():
    args = sys.argv[sys.argv.index("--") + 1:]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    only = args[args.index("--only") + 1].split(",") if "--only" in args else None
    objs = {}
    for decor in (False, True):  # only the ones lying on a map leave their texture in media/
        names = [n for n in pg.MODELS if (n in DECOR) == decor and (only is None or n in only)]
        if names:
            pg.COLL = "map_items_%s" % ("decor" if decor else "pictures")
            objs |= pg.build(names, decor and "--export" in args)
    if "--review" in args:
        flora.review(args[args.index("--review") + 1], objs)
    if "--export" in args:
        flora.export({n: o for n, o in objs.items() if n in DECOR}, os.path.join(REPO, "media", "models", *pg.GROUP))
    pictures = os.path.join(REPO, "media", "textures", "inventory", "misc") if "--export" in args else None
    if pictures is None and "--review" in args:
        pictures = args[args.index("--review") + 1]
    if pictures is not None:
        for name, obj in objs.items():
            mine.picture(obj, objs, os.path.join(pictures, name + ".png"), 1, 1, PICTURES[name])


if __name__ == "__main__" and "--" in sys.argv:
    main()
