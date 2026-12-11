"""Top-down picture of an outdoor region (plan map-outdoor, design.md Maps, Tools): what an agent shows the user
after writing or changing a map.

    python3 tools/map/render.py content/maps/NAME [-o OUT.png] [--px N] [--no-labels]

Draws the surfaces in their kind's colour, shaded by the heights (light from the north-west), contour lines every
CONTOUR_METRES (darker every fifth), the water over the ground below its height, and the marks: models (green dots),
monsters (red, the group's radius as a ring, labelled with name and count), doors (blue squares, labelled with the
target), the start (a white arrow), the edges' neighbours (written at the side). North is up. Default output:
tmp/map-<name>.png, N = 4 pixels a cell (2 m).

It reads region.map leniently, only the lines it draws: the game's parser (src/world/region.cpp) is the authority, and
`bin/game --map DIR` prints its errors.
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
    out = {"legend": {}, "models": [], "monsters": [], "doors": [], "edges": {}, "water": None, "start": None}
    for raw in text.splitlines():
        w = raw.split("#", 1)[0].split()
        if not w:
            continue
        try:
            k = w[0]
            opts = dict(zip(w[4::2], w[5::2])) if k in ("model", "monster") else {}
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
            elif k == "model":
                out["models"].append((w[1], float(w[2]), float(w[3])))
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

    for _, x, z in info["models"]:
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
    if len(args) != 1:
        print(__doc__.strip().split("\n\n")[1], file=sys.stderr)
        return 2
    region_dir = args[0].rstrip("/")
    out = out or os.path.join("tmp", "map-" + os.path.basename(region_dir) + ".png")
    os.makedirs(os.path.dirname(out) or ".", exist_ok=True)
    render(region_dir, px, labels).save(out)
    print("wrote", out)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
