"""Top-down picture of a map (plans map-outdoor, map-indoor; design.md Maps, Tools): what an agent shows the user
after writing or changing a map. An outdoor region (region.map) or an indoor map (indoor.map), by the file in DIR.

    python3 tools/map/render.py content/maps/NAME [-o OUT.png] [--px N] [--no-labels] [--from H] [--to H] [--boxes]

Draws the surfaces in their kind's colour, shaded by the heights (light from the north-west), contour lines every
CONTOUR_METRES (darker every fifth), the water over the ground below its height, and the marks: decor (green dots),
monsters (red, the group's radius as a ring, labelled with name and count), forage spots (plan foraging: a yellow dot
each, the line labelled with its item), doors (blue squares, labelled with the target), the start (a white arrow), the edges' neighbours (written at the side). North is up. Default output:
tmp/map-<name>.png, N = 4 pixels a cell (2 m).

Indoors: the sectors filled by their floor height (dark blue low, yellow high; the scale in a corner), the higher
drawn over the lower, each labelled with its id and floor height; the walls as dark lines; the lights (orange dots,
a faint ring at their radius), the decor (green dots), the monsters (red, as outdoors) and the entrances (white arrows, labelled). --from and --to keep
the sectors whose floor reaches into that height range (the floor of a gallery without the hall under it), and the
things standing in them. Default N: 16 pixels a metre.

--boxes (plan object-collision) draws what blocks the party: each decor model's and monster's collision box, turned
as it stands, by what the body does at it (src/world/body.h): cyan stepped onto (up to STEP high), yellow jumped
over (up to JUMP_UP; a monster is never stood on, only jumped over), red blocks. The box is the table row's `box` (content/tables), else the one round its
model's frame 0 (media/models), as the game makes it (src/world/collision.h).

It reads the map leniently, only the lines it draws: the game's parsers (src/world/region.cpp, indoor.cpp) are the
authority, and `bin/game --map DIR` (or bin/tablecheck) prints their errors.
"""

import math
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

REPO = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..")
sys.path.insert(0, os.path.join(REPO, "tools"))
sys.path.insert(0, os.path.join(REPO, "tools", "blender"))
from md3 import read_md3  # noqa: E402
from glb import Glb, extents as glb_extents  # noqa: E402
from table import read_tsv  # noqa: E402
import media_paths  # noqa: E402

CELL_METRES = 2.0
CONTOUR_METRES = 5.0
# The kinds' colours: SURFACE_NAMES in src/world/region.h.
KIND_COLOURS = {
    "grass": (104, 150, 66),
    "dirt": (136, 104, 70),
    "sand": (214, 196, 140),
    "road": (176, 146, 104),
    "rock": (138, 138, 134),
    "lakebed": (86, 92, 66),
    "field": (120, 90, 56),
    "forest": (84, 76, 46),
    "moss": (98, 118, 52),
}
WATER = np.array([52, 92, 128], np.float32)
FONT_PATH = os.path.join(REPO, "media", "fonts", "DejaVuSansCondensed-Bold.ttf")
# The body (src/world/body.h): what it steps onto, what its jump clears.
STEP = 0.5
JUMP_UP = 1.0  # the jump's top: a box up to it is cleared (the feet pass AIR_STEP under its top)
GOLDEN_ANGLE = 2.39996  # a monster group's sunflower spiral (src/game/main.cpp, placeOutdoors)
BOX_COLOURS = {"step": (60, 220, 240), "jump": (250, 220, 40), "block": (240, 50, 40)}


def parse(text):
    """The lines render needs, as a dict; unknown or broken lines are skipped."""
    out = {"legend": {}, "decor": [], "monsters": [], "forage": [], "doors": [], "edges": {}, "water": None,
           "start": None}
    for number, raw in enumerate(text.splitlines(), 1):
        w = raw.split("#", 1)[0].split()
        if not w:
            continue
        try:
            k = w[0]
            opts = dict(zip(w[4::2], w[5::2])) if k in ("decor", "monster", "forage") else {}
            if k == "heights":
                out["heights"] = (w[1], float(w[3]), float(w[5]))
            elif k == "surfaces":
                out["surfaces"] = w[1]
            elif k == "surface":
                out["legend"][int(w[1])] = w[2]
            elif k == "water":
                out["water"] = float(w[1])
            elif k == "start":
                out["start"] = (float(w[1]), float(w[2]), float(w[4]) if len(w) > 4 else 0.0)
            elif k == "edge":
                out["edges"][w[1]] = (w[2], w[3])
            elif k == "chest":  # plan dungeon-chests
                yaw = float(w[w.index("yaw") + 1]) if "yaw" in w else 0.0
                out["decor"].append(("chest_shut", float(w[2]), float(w[3]), yaw))
            elif k == "decor":
                out["decor"].append((w[1], float(w[2]), float(w[3]), float(opts.get("yaw", 0))))
            elif k == "monster":
                out["monsters"].append((w[1], float(w[2]), float(w[3]), int(opts.get("count", 1)),
                                        float(opts.get("radius", 0)), number))
            elif k == "forage":
                out["forage"].append((w[1], float(w[2]), float(w[3]), int(opts.get("count", 1)),
                                      float(opts.get("radius", 0))))
            elif k == "item":  # plan promotion-quests: drawn as a forage spot
                out["forage"].append((w[1], float(w[2]), float(w[3]), 1, 0.0))
            elif k == "door":
                out["doors"].append((float(w[1]), float(w[2]), " ".join(w[3:])))
            elif k == "plot":  # plan map-stages: drawn as its ruin
                out["decor"].append(("plot_ruin", float(w[2]), float(w[3]), float(w[5])))
        except (IndexError, ValueError):
            continue
    return out


def forage_spread(x, z, count, radius):
    """A forage line's spots (forageSpread in src/world/region.cpp): a monster group's spiral."""
    if count == 1:
        return [(x, z)]
    return [(x + radius * math.sqrt((i + 0.5) / count) * math.cos(GOLDEN_ANGLE * i),
             z + radius * math.sqrt((i + 0.5) / count) * math.sin(GOLDEN_ANGLE * i)) for i in range(count)]


def load(region_dir):
    with open(os.path.join(region_dir, "region.map")) as f:
        info = parse(f.read())
    name, scale, base = info["heights"]
    grey = np.asarray(Image.open(os.path.join(region_dir, name)), np.float32)
    heights = base + grey * scale
    indices = np.asarray(Image.open(os.path.join(region_dir, info["surfaces"])))
    return info, heights, indices


# ---------------------------------------------------------------- collision boxes (plan object-collision)


def read_table(name):
    """{id: row dict} of content/tables/<name>.tsv."""
    with open(os.path.join(REPO, "content", "tables", name + ".tsv")) as f:
        header, rows = read_tsv(f.read())
    return {r[0]: dict(zip(header, r)) for r in rows}


def model_extents(path):
    """((minX, maxX), (minY, maxY), (minZ, maxZ)) of frame 0 of an .md3, in game axes (y up); of the base clip's frame 0
    of the skinned .glb beside it when there is one (plan skeletal-models), as the game loads that."""
    glb_path = os.path.splitext(path)[0] + ".glb"
    if os.path.exists(glb_path):
        g = Glb(glb_path)
        return glb_extents(g.posed("base", 0))
    frames, _, _ = read_md3(path)
    return tuple((min(v[a] for v in frames[0]), max(v[a] for v in frames[0])) for a in range(3))


def box_of(row, folder, size=None):
    """[(halfX, halfZ, offX, offZ, height), ...] of a table row, [] for `box none`: its `box` cell (boxes split by `;`,
    plan village-buildings), else the one round its model's frame 0 (a monster's centred, its largest dimension `size`
    metres, as the game's Centrify)."""
    cell = row.get("box", "")
    if cell == "none":
        return []
    if cell:
        boxes = []
        for part in cell.split(";"):
            n = [float(v) for v in part.split()]
            boxes.append((n[0] / 2, n[1] / 2, n[3] if len(n) > 3 else 0.0, n[4] if len(n) > 4 else 0.0, n[2]))
        return boxes
    (x0, x1), (y0, y1), (z0, z1) = model_extents(
        media_paths.model_stem(os.path.join(REPO, "media", "models", folder), row["model"]) + ".md3")
    if size is None:
        return [((x1 - x0) / 2, (z1 - z0) / 2, (x1 + x0) / 2, (z1 + z0) / 2, max(0.0, y1))]
    k = size / max(x1 - x0, y1 - y0, z1 - z0)
    return [((x1 - x0) / 2 * k, (z1 - z0) / 2 * k, 0.0, 0.0, (y1 - y0) * k)]


def box_corners(x, z, yaw, box):
    """The footprint's corners in the world: the model's (mx, mz) turned by yaw as the game draws it."""
    hx, hz, ox, oz, _ = box
    c, s = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
    return [(x + mx * c + mz * s, z - mx * s + mz * c)
            for mx, mz in ((ox - hx, oz - hz), (ox + hx, oz - hz), (ox + hx, oz + hz), (ox - hx, oz + hz))]


def box_kind(height, monster=False):
    """What the body does at a box this high; a monster is never stood on, only jumped over."""
    if height <= STEP and not monster:
        return "step"
    return "jump" if height <= JUMP_UP else "block"


def placed_boxes(info):
    """(corners, kind) of every decor model and monster of a parsed region with a box."""
    decor, monsters, out = read_table("decor"), read_table("monsters"), []
    cache = {}

    def cached(key, make):
        if key not in cache:
            cache[key] = make()
        return cache[key]

    for name, x, z, yaw in info["decor"]:
        if name in decor:
            for box in cached(("decor", name), lambda: box_of(decor[name], "decor")):
                out.append((box_corners(x, z, yaw, box), box_kind(box[4])))
    for name, x, z, count, radius, line in info["monsters"]:
        row = monsters.get(name)
        if not row:
            continue
        boxes = cached(("monster", name), lambda: box_of(row, "monsters", float(row.get("size") or 1)))
        for i in range(count):
            r = 0.0 if count == 1 else radius * math.sqrt((i + 0.5) / count)
            a = GOLDEN_ANGLE * i
            yaw = (line * 97 + i * 61) % 360 + float(row.get("facing") or 0)
            for box in boxes:
                out.append((box_corners(x + r * math.cos(a), z + r * math.sin(a), yaw, box), box_kind(box[4], True)))
    return out


def hillshade(h):
    """0.55..1.25 per sample: the slope lit from the north-west, 45 degrees up."""
    gz, gx = np.gradient(h, CELL_METRES)
    n = np.stack([-gx, np.ones_like(h), -gz], -1)
    n /= np.linalg.norm(n, axis=-1, keepdims=True)
    light = np.array([-1.0, 1.4, -1.0])
    light /= np.linalg.norm(light)
    return np.clip(0.35 + 0.9 * (n @ light), 0.55, 1.25)


def render(region_dir, px=4, labels=True, boxes=False):
    info, h, idx = load(region_dir)
    depth, width = h.shape
    colours = np.zeros((256, 3), np.float32)
    for i, kind in info["legend"].items():
        colours[i] = KIND_COLOURS.get(kind, (255, 0, 255))
    col = colours[idx] * hillshade(h)[..., None]
    if info["water"] is not None:
        under = np.clip((info["water"] - h) / 3.0, 0, 1)[..., None]
        col = np.where(under > 0, col * (1 - 0.75 * (0.4 + 0.6 * under)) + WATER * (0.75 * (0.4 + 0.6 * under)), col)
    # Contours: where a sample and its east or south neighbour sit in different CONTOUR_METRES bands.
    band = np.floor(h / CONTOUR_METRES)
    edge = np.zeros_like(h, bool)
    major = np.zeros_like(h, bool)
    for a, b in ((band[:, :-1], band[:, 1:]), (band[:-1, :], band[1:, :])):
        diff = a != b
        hit = np.zeros_like(h, bool)
        if a.shape[1] != h.shape[1]:
            hit[:, :-1] = diff
        else:
            hit[:-1, :] = diff
        edge |= hit
        top = np.maximum(a, b)
        m = np.zeros_like(h, bool)
        if a.shape[1] != h.shape[1]:
            m[:, :-1] = diff & (top % 5 == 0)
        else:
            m[:-1, :] = diff & (top % 5 == 0)
        major |= m
    col = np.where(edge[..., None], col * 0.72, col)
    col = np.where(major[..., None], col * 0.75, col)
    img = Image.fromarray(np.clip(col, 0, 255).astype(np.uint8)).resize((width * px, depth * px), Image.NEAREST)
    d = ImageDraw.Draw(img)
    try:
        font = ImageFont.truetype(FONT_PATH, max(10, px * 3))
    except OSError:
        font = ImageFont.load_default()
    m = px / CELL_METRES  # pixels a metre

    def label(x, y, text, fill):
        if labels:
            d.text((x + 1, y + 1), text, font=font, fill=(0, 0, 0))
            d.text((x, y), text, font=font, fill=fill)

    for _, x, z, _ in info["decor"]:
        r = max(2.0, px * 0.9)
        d.ellipse([x * m - r, z * m - r, x * m + r, z * m + r], fill=(30, 80, 30), outline=(200, 240, 160))
    if boxes:
        for corners, kind in placed_boxes(info):
            d.polygon([(cx * m, cz * m) for cx, cz in corners], outline=BOX_COLOURS[kind], width=max(1, px // 4))
    for name, x, z, count, radius, _ in info["monsters"]:
        if radius > 0:
            d.ellipse([(x - radius) * m, (z - radius) * m, (x + radius) * m, (z + radius) * m], outline=(230, 60, 50))
        r = max(3, px)
        d.ellipse([x * m - r, z * m - r, x * m + r, z * m + r], fill=(210, 40, 30), outline=(255, 255, 255))
        label(x * m + r + 2, z * m - r, name + (f" x{count}" if count > 1 else ""), (255, 200, 190))
    for name, x, z, count, radius in info["forage"]:
        r = max(2.0, px * 0.7)
        for sx, sz in forage_spread(x, z, count, radius):
            d.ellipse([sx * m - r, sz * m - r, sx * m + r, sz * m + r], fill=(250, 220, 40), outline=(60, 40, 0))
        label(x * m + radius * m + r + 2, z * m - r, name + (f" x{count}" if count > 1 else ""), (255, 240, 150))
    for x, z, target in info["doors"]:
        r = max(3, px)
        d.rectangle([x * m - r, z * m - r, x * m + r, z * m + r], fill=(40, 80, 220), outline=(255, 255, 255))
        label(x * m + r + 2, z * m - r, "door " + target, (200, 215, 255))
    if info["start"]:
        x, z, yaw = info["start"]
        a = math.radians(yaw)
        fx, fz = -math.sin(a), -math.cos(a)  # yaw 0 looks north, anticlockwise from above
        tip = (x * m + fx * px * 4, z * m + fz * px * 4)
        left = (x * m - fz * px * 1.6, z * m + fx * px * 1.6)
        right = (x * m + fz * px * 1.6, z * m - fx * px * 1.6)
        d.polygon([tip, left, right], fill=(255, 255, 255), outline=(0, 0, 0))
        label(x * m + px * 2, z * m + px * 2, "start", (255, 255, 255))
    W, H = img.size
    for side, (region, days) in info["edges"].items():
        text = f"{side}: {region} ({days} d)"
        tw = d.textlength(text, font=font)
        pos = {"north": (W // 2 - tw // 2, 4), "south": (W // 2 - tw // 2, H - px * 4 - 4), "west": (4, H // 2),
               "east": (W - tw - 6, H // 2)}.get(side)
        if pos:
            label(pos[0], pos[1], text, (255, 255, 160))
    return img


# ---------------------------------------------------------------- indoor maps

INDOOR_MARGIN = 2.0  # metres round the sectors


def pair(word):
    a, b = word.split(",")
    return float(a), float(b)


def parse_indoor(text):
    """The lines the indoor picture needs, as a dict; unknown or broken lines are skipped."""
    out = {"sectors": [], "lights": [], "decor": [], "entrances": [], "monsters": []}
    for raw in text.splitlines():
        w = raw.split("#", 1)[0].split()
        if not w:
            continue
        try:
            k = w[0]
            if k == "sector":
                cut = w.index("poly")
                opts = dict(zip(w[6:cut:2], w[7:cut:2]))
                points = [pair(p) for p in w[cut + 1:]]
                slope = pair(opts.get("floor-slope", "0,0"))
                out["sectors"].append({"id": w[1], "floor": float(w[3]), "ceil": float(w[5]), "slope": slope,
                                       "points": points})
            elif k == "light":
                out["lights"].append((float(w[1]), float(w[2]), float(w[3]), float(w[5])))
            elif k == "chest":  # plan dungeon-chests: drawn as its decor
                out["decor"].append(("chest_shut", float(w[2]), float(w[3]), float(w[4])))
            elif k == "mark":  # plan fire-proving-grounds: drawn as its decor
                out["decor"].append((w[2], float(w[3]), float(w[4]), float(w[5])))
            elif k == "decor":
                out["decor"].append((w[1], float(w[2]), float(w[3]), float(w[4])))
            elif k == "monster":  # plan bat-cave
                opts = dict(zip(w[5::2], w[6::2]))
                out["monsters"].append((w[1], float(w[2]), float(w[3]), float(w[4]), int(opts.get("count", 1)),
                                        float(opts.get("radius", 0))))
            elif k == "entrance":
                opts = dict(zip(w[5::2], w[6::2]))
                out["entrances"].append((w[1], float(w[2]), float(w[3]), float(w[4]), float(opts.get("yaw", 0))))
        except (IndexError, ValueError):
            continue
    return out


def floor_at(sector, x, z):
    x0, z0 = sector["points"][0]
    return sector["floor"] + sector["slope"][0] * (x - x0) + sector["slope"][1] * (z - z0)


def floor_range(sector):
    heights = [floor_at(sector, x, z) for x, z in sector["points"]]
    return min(heights), max(heights)


def inside(points, x, z):
    hit = False
    for (ax, az), (bx, bz) in zip(points, points[1:] + points[:1]):
        if (az > z) != (bz > z) and x < (bx - ax) * (z - az) / (bz - az) + ax:
            hit = not hit
    return hit


def height_colour(t):
    """0..1 to dark blue, teal, green, yellow."""
    stops = [(0.0, (40, 52, 110)), (0.35, (40, 120, 130)), (0.7, (110, 170, 70)), (1.0, (235, 215, 90))]
    for (t0, c0), (t1, c1) in zip(stops, stops[1:]):
        if t <= t1:
            f = (t - t0) / (t1 - t0) if t1 > t0 else 0
            return tuple(int(a + (b - a) * f) for a, b in zip(c0, c1))
    return stops[-1][1]


def render_indoor(map_dir, px=16, labels=True, lo=None, hi=None):
    with open(os.path.join(map_dir, "indoor.map")) as f:
        info = parse_indoor(f.read())
    lo = -math.inf if lo is None else lo
    hi = math.inf if hi is None else hi
    sectors = [s for s in info["sectors"] if floor_range(s)[1] >= lo and floor_range(s)[0] <= hi and s["points"]]
    every = [p for s in info["sectors"] for p in s["points"]] or [(0.0, 0.0)]
    x0 = min(x for x, _ in every) - INDOOR_MARGIN
    z0 = min(z for _, z in every) - INDOOR_MARGIN
    x1 = max(x for x, _ in every) + INDOOR_MARGIN
    z1 = max(z for _, z in every) + INDOOR_MARGIN
    img = Image.new("RGB", (int((x1 - x0) * px), int((z1 - z0) * px)), (16, 16, 18))
    d = ImageDraw.Draw(img)
    try:
        font = ImageFont.truetype(FONT_PATH, max(10, px * 3 // 4))
    except OSError:
        font = ImageFont.load_default()

    def at(x, z):
        return (x - x0) * px, (z - z0) * px

    def label(x, y, text, fill):
        if labels:
            d.text((x + 1, y + 1), text, font=font, fill=(0, 0, 0))
            d.text((x, y), text, font=font, fill=fill)

    floors = [h for s in sectors for h in floor_range(s)] or [0.0]
    f_lo, f_hi = min(floors), max(floors)
    sectors.sort(key=lambda s: sum(floor_range(s)) / 2)
    for s in sectors:
        a, b = floor_range(s)
        t = ((a + b) / 2 - f_lo) / (f_hi - f_lo) if f_hi > f_lo else 0.5
        poly = [at(x, z) for x, z in s["points"]]
        d.polygon(poly, fill=height_colour(t))
        d.line(poly + poly[:1], fill=(10, 10, 12), width=max(1, px // 8))
    placed = []  # the label boxes so far: the higher sectors' first, a label that would overlap one is left out
    for s in reversed(sectors):
        cx = sum(x for x, _ in s["points"]) / len(s["points"])
        cz = sum(z for _, z in s["points"]) / len(s["points"])
        a, b = floor_range(s)
        height = f"{a:g}" if a == b else f"{a:g}..{b:g}"
        text = f"{s['id']} {height}"
        x, y = at(cx, cz)
        x -= d.textlength(text, font=font) / 2
        box = d.textbbox((x, y), text, font=font)
        if any(box[0] < o[2] and o[0] < box[2] and box[1] < o[3] and o[1] < box[3] for o in placed):
            continue
        placed.append(box)
        label(x, y, text, (255, 255, 255))

    def shown(x, y, z):
        return lo - 0.5 <= y <= hi + 3 and any(inside(s["points"], x, z) for s in sectors)

    for x, y, z, radius in info["lights"]:
        if not shown(x, y, z):
            continue
        cx, cy = at(x, z)
        r = radius * px
        d.ellipse([cx - r, cy - r, cx + r, cy + r], outline=(120, 90, 40))
        d.ellipse([cx - px * 0.3, cy - px * 0.3, cx + px * 0.3, cy + px * 0.3], fill=(255, 170, 60))
    for _, x, y, z in info["decor"]:
        if shown(x, y, z):
            cx, cy = at(x, z)
            d.ellipse([cx - px * 0.2, cy - px * 0.2, cx + px * 0.2, cy + px * 0.2], fill=(90, 200, 90))
    for name, x, y, z, count, radius in info["monsters"]:
        if not shown(x, y, z):
            continue
        cx, cy = at(x, z)
        if radius > 0:
            d.ellipse([cx - radius * px, cy - radius * px, cx + radius * px, cy + radius * px], outline=(230, 60, 50))
        r = px * 0.35
        d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=(210, 40, 30), outline=(255, 255, 255))
        label(cx + r + 2, cy - r, name + (f" x{count}" if count > 1 else ""), (255, 200, 190))
    for name, x, y, z, yaw in info["entrances"]:
        if not shown(x, y, z):
            continue
        a = math.radians(yaw)
        fx, fz = -math.sin(a), -math.cos(a)  # yaw 0 looks north, anticlockwise from above
        cx, cy = at(x, z)
        tip = (cx + fx * px, cy + fz * px)
        left = (cx - fz * px * 0.4, cy + fx * px * 0.4)
        right = (cx + fz * px * 0.4, cy - fx * px * 0.4)
        d.polygon([tip, left, right], fill=(255, 255, 255), outline=(0, 0, 0))
        label(cx + px * 0.6, cy + px * 0.3, "entrance " + name, (255, 255, 255))
    for k in range(5):  # the height scale
        t = k / 4
        d.rectangle([4, 4 + k * px, 4 + px, 4 + (k + 1) * px], fill=height_colour(t))
        label(8 + px, 4 + k * px, f"{f_lo + (f_hi - f_lo) * t:.1f} m", (230, 230, 230))
    return img


def main(argv):
    args = list(argv)
    px, labels, out = 4, True, None
    if "--px" in args:
        i = args.index("--px")
        px = int(args[i + 1])
        del args[i:i + 2]
    if "-o" in args:
        i = args.index("-o")
        out = args[i + 1]
        del args[i:i + 2]
    boxes = "--boxes" in args
    if boxes:
        args.remove("--boxes")
    if "--no-labels" in args:
        args.remove("--no-labels")
        labels = False
    heights = {}
    for flag in ("--from", "--to"):
        if flag in args:
            i = args.index(flag)
            heights[flag] = float(args[i + 1])
            del args[i:i + 2]
    if len(args) != 1:
        print(__doc__.strip().split("\n\n")[1], file=sys.stderr)
        return 2
    region_dir = args[0].rstrip("/")
    out = out or os.path.join("tmp", "map-" + os.path.basename(region_dir) + ".png")
    os.makedirs(os.path.dirname(out) or ".", exist_ok=True)
    if os.path.exists(os.path.join(region_dir, "indoor.map")):
        given = "--px" in argv
        img = render_indoor(region_dir, px if given else 16, labels, heights.get("--from"), heights.get("--to"))
    else:
        img = render(region_dir, px, labels, boxes)
    img.save(out)
    print("wrote", out)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
