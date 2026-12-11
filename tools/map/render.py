"""Top-down picture of a map (plans map-outdoor, map-indoor; design.md Maps, Tools): what an agent shows the user
after writing or changing a map. An outdoor region (region.map) or an indoor map (indoor.map), by the file in DIR.

    python3 tools/map/render.py content/maps/NAME [-o OUT.png] [--px N] [--no-labels] [--from H] [--to H]

Draws the surfaces in their kind's colour, shaded by the heights (light from the north-west), contour lines every
CONTOUR_METRES (darker every fifth), the water over the ground below its height, and the marks: decor (green dots),
monsters (red, the group's radius as a ring, labelled with name and count), doors (blue squares, labelled with the
target), the start (a white arrow), the edges' neighbours (written at the side). North is up. Default output:
tmp/map-<name>.png, N = 4 pixels a cell (2 m).

Indoors: the sectors filled by their floor height (dark blue low, yellow high; the scale in a corner), the higher
drawn over the lower, each labelled with its id and floor height; the walls as dark lines; the lights (orange dots,
a faint ring at their radius), the decor (green dots) and the entrances (white arrows, labelled). --from and --to keep
the sectors whose floor reaches into that height range (the floor of a gallery without the hall under it), and the
things standing in them. Default N: 16 pixels a metre.

It reads the map leniently, only the lines it draws: the game's parsers (src/world/region.cpp, indoor.cpp) are the
authority, and `bin/game --map DIR` (or bin/tablecheck) prints their errors.
"""

import math
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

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
}
WATER = np.array([52, 92, 128], np.float32)
FONT_PATH = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "media", "fonts",
                         "DejaVuSansCondensed-Bold.ttf")


def parse(text):
    """The lines render needs, as a dict; unknown or broken lines are skipped."""
    out = {"legend": {}, "decor": [], "monsters": [], "doors": [], "edges": {}, "water": None, "start": None}
    for raw in text.splitlines():
        w = raw.split("#", 1)[0].split()
        if not w:
            continue
        try:
            k = w[0]
            opts = dict(zip(w[4::2], w[5::2])) if k in ("decor", "monster") else {}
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
            elif k == "decor":
                out["decor"].append((w[1], float(w[2]), float(w[3])))
            elif k == "monster":
                out["monsters"].append((w[1], float(w[2]), float(w[3]), int(opts.get("count", 1)),
                                        float(opts.get("radius", 0))))
            elif k == "door":
                out["doors"].append((float(w[1]), float(w[2]), " ".join(w[3:])))
        except (IndexError, ValueError):
            continue
    return out


def load(region_dir):
    with open(os.path.join(region_dir, "region.map")) as f:
        info = parse(f.read())
    name, scale, base = info["heights"]
    grey = np.asarray(Image.open(os.path.join(region_dir, name)), np.float32)
    heights = base + grey * scale
    indices = np.asarray(Image.open(os.path.join(region_dir, info["surfaces"])))
    return info, heights, indices


def hillshade(h):
    """0.55..1.25 per sample: the slope lit from the north-west, 45 degrees up."""
    gz, gx = np.gradient(h, CELL_METRES)
    n = np.stack([-gx, np.ones_like(h), -gz], -1)
    n /= np.linalg.norm(n, axis=-1, keepdims=True)
    light = np.array([-1.0, 1.4, -1.0])
    light /= np.linalg.norm(light)
    return np.clip(0.35 + 0.9 * (n @ light), 0.55, 1.25)


def render(region_dir, px=4, labels=True):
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

    for _, x, z in info["decor"]:
        r = max(2.0, px * 0.9)
        d.ellipse([x * m - r, z * m - r, x * m + r, z * m + r], fill=(30, 80, 30), outline=(200, 240, 160))
    for name, x, z, count, radius in info["monsters"]:
        if radius > 0:
            d.ellipse([(x - radius) * m, (z - radius) * m, (x + radius) * m, (z + radius) * m], outline=(230, 60, 50))
        r = max(3, px)
        d.ellipse([x * m - r, z * m - r, x * m + r, z * m + r], fill=(210, 40, 30), outline=(255, 255, 255))
        label(x * m + r + 2, z * m - r, name + (f" x{count}" if count > 1 else ""), (255, 200, 190))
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
    out = {"sectors": [], "lights": [], "decor": [], "entrances": []}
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
            elif k == "decor":
                out["decor"].append((w[1], float(w[2]), float(w[3]), float(w[4])))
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
        img = render(region_dir, px, labels)
    img.save(out)
    print("wrote", out)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
