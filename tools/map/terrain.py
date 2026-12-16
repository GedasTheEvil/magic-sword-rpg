"""Edit a region's terrain in place (plan map-tools; design.md Maps): its heightmap and surface map, the source of the
region from its first draft on (tools/map/region_gen.py writes that once; never generate a region again).

    python3 tools/map/terrain.py REGION raise|lower X Z RADIUS [METRES]    (default 1)
    python3 tools/map/terrain.py REGION flatten X Z RADIUS [HEIGHT]        (default: the height at X Z)
    python3 tools/map/terrain.py REGION smooth X Z RADIUS [STRENGTH]       (0 to 1, default 1)
    python3 tools/map/terrain.py REGION paint X Z RADIUS SURFACE           (a kind of the region.map legend)

REGION: a region's directory, or a map name found in content/maps/ (in its group). X, Z and RADIUS in metres, as region.map (x east, z
south; height sample (i, j) stands at (2i, 2j) m). The height edits fade out from the centre to RADIUS (a cosine
falloff): raise and lower by METRES at the centre; flatten fully flat inside half the radius, blended to the old
ground at the radius; smooth blends towards the local average (a 5 x 5 box, three passes). paint sets the surface of
every cell whose centre lies inside the radius. Heights outside the grey range (region.map's `heights ... scale ...
base ...`) are clamped, with a warning. Then: `python3 tools/map/render.py REGION` to see it.
"""

import argparse
import math
import os
import sys

import numpy as np
from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from render import CELL_METRES, KIND_COLOURS, REPO, parse  # noqa: E402

GREY_MAX = 65535
FLAT_CORE = 0.5  # flatten: the part of the radius held fully flat
SMOOTH_PASSES = 3
SMOOTH_BOX = 2  # the box's half side, in samples
HEIGHT_OPS = ("raise", "lower", "flatten", "smooth")


# ---------------------------------------------------------------- the region's pictures


def region_dir(arg):
    """A directory as given, else the map of that name in content/maps/ (in its group: regions/<arg>)."""
    if os.path.isdir(arg) or os.sep in arg:
        return arg
    sys.path.insert(0, os.path.join(REPO, "tools"))
    import media_paths

    return media_paths.find(os.path.join(REPO, "content", "maps"), arg)


def save_heights(path, heights, scale, base):
    """Metres to a 16-bit grey PNG (grey = (metres - base) / scale); returns how many samples were clamped."""
    grey = np.round((heights - base) / scale)
    clamped = int(np.count_nonzero((grey < 0) | (grey > GREY_MAX)))
    Image.fromarray(np.clip(grey, 0, GREY_MAX).astype(np.uint16)).save(path)
    return clamped


def load_heights(path, scale, base):
    return base + np.asarray(Image.open(path), np.float64) * scale


def surface_palette(kinds):
    """A flat RGB palette for the legend's kinds, index by index (render.py's colours)."""
    out = []
    for kind in kinds:
        out.extend(KIND_COLOURS.get(kind, (255, 0, 255)))
    return out


def save_surfaces(path, indices, palette):
    img = Image.fromarray(indices.astype(np.uint8), "P")
    img.putpalette(palette)
    img.save(path)


class Region:
    """A region's grids as region.map names them: heights in metres, surfaces as palette indices."""

    def __init__(self, path):
        self.dir = path
        with open(os.path.join(path, "region.map")) as f:
            self.info = parse(f.read())
        if "heights" not in self.info or "surfaces" not in self.info:
            raise SystemExit(f"{path}/region.map: no heights or surfaces line")
        name, self.scale, self.base = self.info["heights"]
        self.heights_path = os.path.join(path, name)
        self.surfaces_path = os.path.join(path, self.info["surfaces"])
        self.heights = load_heights(self.heights_path, self.scale, self.base)
        img = Image.open(self.surfaces_path)
        if img.mode != "P":
            raise SystemExit(f"{self.surfaces_path}: not an indexed PNG")
        self.palette = img.getpalette()
        self.surfaces = np.array(img, np.uint8)

    def index_of(self, kind):
        for index, name in self.info["legend"].items():
            if name == kind:
                return index
        known = ", ".join(self.info["legend"].values())
        if kind not in KIND_COLOURS:
            raise SystemExit(f"unknown surface kind '{kind}' ({', '.join(KIND_COLOURS)})")
        raise SystemExit(f"surface '{kind}' is not in {self.dir}/region.map's legend ({known}): add a `surface N "
                         f"{kind}` line first")

    def save(self):
        clamped = save_heights(self.heights_path, self.heights, self.scale, self.base)
        if clamped:
            print(f"warning: {clamped} height samples clamped to the grey range", file=sys.stderr)
        save_surfaces(self.surfaces_path, self.surfaces, self.palette)


# ---------------------------------------------------------------- the edits, on numpy grids


def sample_distance(shape, x, z):
    """Each height sample's distance in metres from (x, z); sample (i, j) stands at (i, j) * CELL_METRES."""
    zz, xx = np.mgrid[0:shape[0], 0:shape[1]] * CELL_METRES
    return np.hypot(xx - x, zz - z)


def cell_distance(shape, x, z):
    """Each cell centre's distance in metres from (x, z)."""
    zz, xx = (np.mgrid[0:shape[0], 0:shape[1]] + 0.5) * CELL_METRES
    return np.hypot(xx - x, zz - z)


def falloff(distance, radius, core=0.0):
    """1 inside core * radius, down to 0 at the radius along a cosine, 0 beyond."""
    inner = core * radius
    t = np.clip((distance - inner) / max(radius - inner, 1e-9), 0.0, 1.0)
    return 0.5 + 0.5 * np.cos(t * math.pi)


def box_blur(heights, half):
    """The mean over a (2 half + 1) square round each sample, the edge's values held past the edge."""
    padded = np.pad(heights, half, mode="edge")
    sums = padded.cumsum(0).cumsum(1)
    sums = np.pad(sums, ((1, 0), (1, 0)))
    n = 2 * half + 1
    rows, cols = heights.shape
    total = sums[n:n + rows, n:n + cols] - sums[0:rows, n:n + cols] - sums[n:n + rows, 0:cols] + sums[0:rows, 0:cols]
    return total / (n * n)


def height_at(heights, x, z):
    """The nearest sample's height to (x, z), clamped to the grid."""
    i = min(max(int(round(x / CELL_METRES)), 0), heights.shape[1] - 1)
    j = min(max(int(round(z / CELL_METRES)), 0), heights.shape[0] - 1)
    return float(heights[j, i])


def raise_ground(heights, x, z, radius, metres):
    return heights + metres * falloff(sample_distance(heights.shape, x, z), radius)


def flatten(heights, x, z, radius, target=None):
    if target is None:
        target = height_at(heights, x, z)
    w = falloff(sample_distance(heights.shape, x, z), radius, FLAT_CORE)
    return heights + (target - heights) * w


def smooth(heights, x, z, radius, strength=1.0):
    blurred = heights
    for _ in range(SMOOTH_PASSES):
        blurred = box_blur(blurred, SMOOTH_BOX)
    w = strength * falloff(sample_distance(heights.shape, x, z), radius)
    return heights + (blurred - heights) * w


def paint(surfaces, x, z, radius, index):
    out = surfaces.copy()
    out[cell_distance(surfaces.shape, x, z) <= radius] = index
    return out


# ---------------------------------------------------------------- command line


def main(argv=None):
    p = argparse.ArgumentParser(description=__doc__.split("\n\n")[0], formatter_class=argparse.RawTextHelpFormatter)
    p.add_argument("region", help="a region's directory, or a name under content/maps/")
    p.add_argument("op", choices=HEIGHT_OPS + ("paint",))
    p.add_argument("x", type=float)
    p.add_argument("z", type=float)
    p.add_argument("radius", type=float)
    p.add_argument("value", nargs="?", help="metres (raise, lower), a height (flatten), 0..1 (smooth), a kind (paint)")
    a = p.parse_args(argv)
    if a.radius <= 0:
        p.error("RADIUS must be above 0")
    region = Region(region_dir(a.region))
    before_h, before_s = region.heights.copy(), region.surfaces.copy()
    if a.op == "paint":
        if a.value is None:
            p.error("paint needs a SURFACE")
        region.surfaces = paint(region.surfaces, a.x, a.z, a.radius, region.index_of(a.value))
    else:
        try:
            value = None if a.value is None else float(a.value)
        except ValueError:
            p.error(f"{a.op}: '{a.value}' is not a number")
        if a.op in ("raise", "lower"):
            metres = 1.0 if value is None else value
            region.heights = raise_ground(region.heights, a.x, a.z, a.radius, metres if a.op == "raise" else -metres)
        elif a.op == "flatten":
            region.heights = flatten(region.heights, a.x, a.z, a.radius, value)
        else:
            region.heights = smooth(region.heights, a.x, a.z, a.radius, 1.0 if value is None else value)
    region.save()
    changed_h = int(np.count_nonzero(np.abs(region.heights - before_h) >= region.scale / 2))
    changed_s = int(np.count_nonzero(region.surfaces != before_s))
    print(f"{a.op}: {changed_h} height samples, {changed_s} surface cells changed; heights now "
          f"{region.heights.min():.2f} to {region.heights.max():.2f} m")
    return 0


if __name__ == "__main__":
    sys.exit(main())
