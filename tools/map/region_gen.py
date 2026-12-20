"""The first draft of an outdoor region (plan map-tools; design.md Maps): heights.png, surfaces.png and a skeleton
region.map in content/maps/regions/NAME/. Run it once per region: from then on the PNGs are the source, edited with
tools/map/terrain.py; it refuses to write over a region.

    python3 tools/map/region_gen.py NAME --seed N [--out DIR] [--size CELLS] [--hills METRES]
        [--flat X,Z,R]... [--lake X,Z,R]... [--river X,Z;X,Z;...]... [--road X,Z;X,Z;...]...

Positions and lengths in metres, as region.map (x east, z south, 2 m a cell; a 256-cell region is 512 m square). In
this order:
* hills: seeded fractal value noise, from LAND_MIN above the water up to LAND_MIN + --hills;
* --flat X,Z,R: a flat spot for a town, at the mean ground height inside R (at least LAND_MIN), blended to the hills
  over R more (at least FLAT_MARGIN);
* --road: a polyline of ROAD_WIDTH (--road-width); the ground across it levelled to the local average, its cells
  painted road where they stay dry;
* --lake X,Z,R and --river (a polyline, RIVER_WIDTH wide, --river-width): the ground cut down under the water height
  (water 0), LAKE_DEPTH and RIVER_DEPTH deep in the middle; the hills come down to the shore over SHORE_METRES; a
  river cuts a road it crosses (a bridge or ford is the author's);
* surfaces, per cell: lakebed under the water, road, rock where steeper than ROCK_DEG, dirt steeper than DIRT_DEG, sand
  up to SAND_ABOVE over the water, grass elsewhere.
region.map gets the legend, `water 0`, a start (the first flat spot's centre, else the middle) and the flats, roads,
lakes and rivers as comments: placing the decor, monsters, doors and edges is the author's. Then look at it with
`python3 tools/map/render.py DIR` and `bin/game --map DIR`.
"""

import argparse
import math
import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from render import CELL_METRES, REPO  # noqa: E402
from terrain import box_blur, falloff, save_heights, save_surfaces, surface_palette  # noqa: E402

MAX_CELLS = 256  # MAX_REGION_CELLS, src/world/region.h
KINDS = ("grass", "dirt", "sand", "road", "rock", "lakebed", "field", "forest", "moss")  # SURFACE_NAMES, src/world/surface.h: index = kind
GRASS, DIRT, SAND, ROAD, ROCK, LAKEBED, FIELD, FOREST, MOSS = range(len(KINDS))
HEIGHT_SCALE = 0.01  # metres per grey step: 1 cm
HEIGHT_BASE = -20.0  # the height of grey 0: the grey range spans -20 m to 635 m
WATER = 0.0
LAND_MIN = 1.5  # the lowest hills stand this far over the water
NOISE_CELLS = 64  # the widest noise octave's lattice step, in cells
NOISE_OCTAVES = 4
FLAT_MARGIN = 20.0  # the least metres over which a flat spot blends into the hills
ROAD_WIDTH = 4.0
ROAD_SHOULDER = 6.0  # metres beside the road over which its levelling fades
ROAD_LEVEL_BOX = 6  # the half side, in samples, of the average a road is levelled to
RIVER_WIDTH = 10.0
RIVER_DEPTH = 2.0
LAKE_DEPTH = 4.0
SHORE_METRES = 100.0  # the width of the bank over which the hills come down to the water
ROCK_DEG = 30.0
DIRT_DEG = 20.0
SAND_ABOVE = 0.4
FILES = ("region.map", "heights.png", "surfaces.png")


# ---------------------------------------------------------------- geometry


def sample_grid(n):
    """(x, z) in metres of every height sample of an n x n region."""
    zz, xx = np.mgrid[0:n, 0:n] * CELL_METRES
    return xx, zz


def polyline_distance(xx, zz, points):
    """Each grid point's distance in metres to the polyline through `points` [(x, z), ...]."""
    best = np.full(xx.shape, np.inf)
    if len(points) == 1:
        return np.hypot(xx - points[0][0], zz - points[0][1])
    for (x0, z0), (x1, z1) in zip(points, points[1:]):
        dx, dz = x1 - x0, z1 - z0
        length2 = dx * dx + dz * dz
        t = np.zeros(xx.shape) if length2 == 0 else np.clip(((xx - x0) * dx + (zz - z0) * dz) / length2, 0, 1)
        best = np.minimum(best, np.hypot(xx - (x0 + t * dx), zz - (z0 + t * dz)))
    return best


# ---------------------------------------------------------------- the steps


def noise(n, seed):
    """Fractal value noise on an n x n grid, 0 to 1: random values on lattices of NOISE_CELLS, halved octave by octave,
    blended with a smoothstep."""
    rng = np.random.default_rng(seed)
    total = np.zeros((n, n))
    amplitude, weight = 1.0, 0.0
    step = float(NOISE_CELLS)
    for _ in range(NOISE_OCTAVES):
        lattice = rng.random((int(n / step) + 2, int(n / step) + 2))
        coords = np.arange(n) / step
        k = coords.astype(int)
        f = coords - k
        f = f * f * (3 - 2 * f)
        rows = lattice[k] * (1 - f)[:, None] + lattice[k + 1] * f[:, None]  # along z
        total += amplitude * (rows[:, k] * (1 - f) + rows[:, k + 1] * f)  # along x
        weight += amplitude
        amplitude /= 2
        step = max(step / 2, 1.0)
    total /= weight
    return (total - total.min()) / max(total.max() - total.min(), 1e-9)


def hills(n, seed, metres):
    return WATER + LAND_MIN + metres * noise(n, seed)


def add_flat(heights, xx, zz, x, z, radius):
    d = np.hypot(xx - x, zz - z)
    inside = d <= radius
    target = max(float(heights[inside].mean()) if inside.any() else float(heights.mean()), WATER + LAND_MIN)
    outer = radius + max(radius, FLAT_MARGIN)
    w = falloff(d, outer, radius / outer)
    return heights + (target - heights) * w


def add_road(heights, d, width):
    level = box_blur(box_blur(heights, ROAD_LEVEL_BOX), ROAD_LEVEL_BOX)
    half = width / 2
    w = falloff(d, half + ROAD_SHOULDER, half / (half + ROAD_SHOULDER))
    return heights + (level - heights) * w


def cut_water(heights, d, half_width, depth):
    """The ground lowered to a bowl under the water inside half_width of d; beyond, over SHORE_METRES, the hills'
    height over the water scaled down towards the shore (a smoothstep), so the bank keeps their shape."""
    inside = WATER - depth * (1 - np.clip(d / half_width, 0, 1) ** 2)
    t = np.clip((d - half_width) / SHORE_METRES, 0, 1)
    bank = WATER + np.maximum(heights - WATER, 0) * t * t * (3 - 2 * t)
    return np.minimum(heights, np.where(d < half_width, inside, bank))


def cell_view(grid):
    """A per-sample grid as per cell: each cell's four corners (the last row and column hold the edge's)."""
    g = np.pad(grid, ((0, 1), (0, 1)), mode="edge")
    return g[:-1, :-1], g[:-1, 1:], g[1:, :-1], g[1:, 1:]


def surfaces_of(heights, road_cells):
    corners = cell_view(heights)
    mean = sum(corners) / 4
    gz, gx = np.gradient(heights, CELL_METRES)
    slope = np.max(np.stack(cell_view(np.hypot(gx, gz))), axis=0)
    out = np.full(heights.shape, GRASS, np.uint8)
    out[mean < WATER + SAND_ABOVE] = SAND
    out[slope > math.tan(math.radians(DIRT_DEG))] = DIRT
    out[slope > math.tan(math.radians(ROCK_DEG))] = ROCK
    out[road_cells & (mean >= WATER)] = ROAD
    out[mean < WATER] = LAKEBED
    return out


def generate(n, seed, hill_metres, flats=(), lakes=(), rivers=(), roads=(), road_width=ROAD_WIDTH,
             river_width=RIVER_WIDTH):
    """(heights in metres per sample, surface kinds per cell), both n x n."""
    xx, zz = sample_grid(n)
    heights = hills(n, seed, hill_metres)
    for x, z, r in flats:
        heights = add_flat(heights, xx, zz, x, z, r)
    cx, cz = xx + CELL_METRES / 2, zz + CELL_METRES / 2  # the cell centres
    road_cells = np.zeros((n, n), bool)
    for points in roads:
        heights = add_road(heights, polyline_distance(xx, zz, points), road_width)
        road_cells |= polyline_distance(cx, cz, points) <= road_width / 2
    for x, z, r in lakes:
        heights = cut_water(heights, np.hypot(xx - x, zz - z), r, LAKE_DEPTH)
    for points in rivers:
        heights = cut_water(heights, polyline_distance(xx, zz, points), river_width / 2, RIVER_DEPTH)
    return heights, surfaces_of(heights, road_cells)


# ---------------------------------------------------------------- region.map


def fmt(v):
    return f"{v:g}"


def points_text(points):
    return " ".join(f"{fmt(x)},{fmt(z)}" for x, z in points)


def region_map(name, command, start, flats, lakes, rivers, roads):
    lines = [
        f"# {name}: first draft by tools/map/region_gen.py (plan map-tools):",
        f"#   {command}",
        "# From here on its PNGs are the source: edit them with tools/map/terrain.py, never generate it again.",
        f"region {name}",
        f"heights heights.png scale {fmt(HEIGHT_SCALE)} base {fmt(HEIGHT_BASE)}",
        "surfaces surfaces.png",
    ]
    lines += [f"surface {i} {kind}" for i, kind in enumerate(KINDS)]
    lines += [f"water {fmt(WATER)}", f"start {fmt(start[0])} {fmt(start[1])} yaw 0", ""]
    lines += [f"# flat spot (a town): {fmt(x)} {fmt(z)} radius {fmt(r)}" for x, z, r in flats]
    lines += [f"# lake: {fmt(x)} {fmt(z)} radius {fmt(r)}" for x, z, r in lakes]
    lines += [f"# river: {points_text(p)}" for p in rivers]
    lines += [f"# road: {points_text(p)}" for p in roads]
    lines += [
        "",
        "# edge north|east|south|west REGION DAYS",
        "# decor ID X Z [yaw DEG]  (forests and house sets: tools/map/decor.py)",
        "# monster ID X Z [count N] [radius METRES]",
        "# door X Z screen ID  |  door X Z map NAME entrance ID",
    ]
    return "\n".join(lines) + "\n"


# ---------------------------------------------------------------- command line


def numbers(text, count):
    try:
        values = tuple(float(v) for v in text.split(","))
    except ValueError:
        values = ()
    if len(values) != count:
        raise argparse.ArgumentTypeError(f"'{text}': give {count} numbers split by commas")
    return values


def circle(text):
    x, z, r = numbers(text, 3)
    if r <= 0:
        raise argparse.ArgumentTypeError(f"'{text}': the radius must be above 0")
    return x, z, r


def polyline(text):
    points = [numbers(p, 2) for p in text.replace(" ", ";").split(";") if p]
    if len(points) < 2:
        raise argparse.ArgumentTypeError(f"'{text}': give 2 or more points X,Z;X,Z;...")
    return points


def main(argv=None):
    argv = sys.argv[1:] if argv is None else argv
    p = argparse.ArgumentParser(description=__doc__.split("\n\n")[0], formatter_class=argparse.RawTextHelpFormatter)
    p.add_argument("name", help="the region's name (its `region` line)")
    p.add_argument("--seed", type=int, required=True)
    p.add_argument("--out", help="its directory (default content/maps/regions/NAME)")
    p.add_argument("--size", type=int, default=MAX_CELLS, help=f"cells a side, up to {MAX_CELLS} (default)")
    p.add_argument("--hills", type=float, default=30.0, help="metres from the lowest to the highest hill (30)")
    p.add_argument("--flat", type=circle, action="append", default=[], metavar="X,Z,R")
    p.add_argument("--lake", type=circle, action="append", default=[], metavar="X,Z,R")
    p.add_argument("--river", type=polyline, action="append", default=[], metavar="X,Z;X,Z;...")
    p.add_argument("--road", type=polyline, action="append", default=[], metavar="X,Z;X,Z;...")
    p.add_argument("--road-width", type=float, default=ROAD_WIDTH)
    p.add_argument("--river-width", type=float, default=RIVER_WIDTH)
    a = p.parse_args(argv)
    if not 2 <= a.size <= MAX_CELLS:
        p.error(f"--size must be 2 to {MAX_CELLS}")
    if a.hills < 0:
        p.error("--hills must be 0 or more")
    out = a.out or os.path.join(REPO, "content", "maps", "regions", a.name)
    taken = [f for f in FILES if os.path.exists(os.path.join(out, f))]
    if taken:
        p.error(f"{out} already has {', '.join(taken)}: a region is generated once; edit it with tools/map/terrain.py")
    heights, surfaces = generate(a.size, a.seed, a.hills, a.flat, a.lake, a.river, a.road, a.road_width,
                                 a.river_width)
    os.makedirs(out, exist_ok=True)
    clamped = save_heights(os.path.join(out, "heights.png"), heights, HEIGHT_SCALE, HEIGHT_BASE)
    if clamped:
        print(f"warning: {clamped} height samples clamped to the grey range", file=sys.stderr)
    save_surfaces(os.path.join(out, "surfaces.png"), surfaces, surface_palette(KINDS))
    side = a.size * CELL_METRES
    start = a.flat[0][:2] if a.flat else (side / 2, side / 2)
    command = "python3 tools/map/region_gen.py " + " ".join(f"'{w}'" if ";" in w else w for w in argv)
    with open(os.path.join(out, "region.map"), "w") as f:
        f.write(region_map(a.name, command, start, a.flat, a.lake, a.river, a.road))
    counts = ", ".join(f"{k} {int(np.count_nonzero(surfaces == i))}" for i, k in enumerate(KINDS))
    print(f"{out}: {a.size} x {a.size} cells, heights {heights.min():.1f} to {heights.max():.1f} m; cells: {counts}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
