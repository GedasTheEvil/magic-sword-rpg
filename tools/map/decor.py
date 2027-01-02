"""Place a region's decor by tool (plan decor-tool; design.md Maps, Tools): a forest scatter by surface and area, or a
set of decor (a house with its barn and haystack) at a spot, written into region.map as a marked block.

    python3 tools/map/decor.py scatter REGION --kind tree,bush_hazel --surface grass,forest [--area X0,Z0,X1,Z1]
        [--density N] [--spacing M] [--max-slope DEG] [--seed S] [--block NAME]
    python3 tools/map/decor.py place REGION --set farmstead --at X,Z [--turn DEG] [--height H] [--block NAME]

REGION: a region's directory, or a map name found in content/maps/ (as terrain.py). Positions in metres, as region.map
(x east, z south).

scatter: --kind lists decor ids, or prefixes that stand for every decor.tsv row starting `PREFIX_` (`tree`: every
tree), each with an optional weight (`tree_pine:3,tree_birch`; default 1). It picks seeded random spots inside --area
(default the whole region) until --density decor a hectare of the ground it may use (default 40), each on a cell whose
surface is one of --surface; off the water (WATER_MARGIN over it), off roads (ROAD_MARGIN to a road cell), off slopes
steeper than --max-slope (default 25), CLEAR_METRES from the start and every door, walker, monster group and forage
spot; at least --spacing metres (default 4) from each other, and from every decor already there by both footprints
(the model's collision box) and GAP_METRES between; off the building plots. A random yaw each, in whole degrees.

place: a set is a TSV (`tools/map/sets/<name>.tsv`, or a path): `id dx dz yaw flatten` per decor, its offset from the
set's centre as it stands at --turn 0 (dx east, dz south; the sets' fronts face south). --turn turns the whole set
(offsets and yaws, the game's way: yaw 90 turns a model's front from south to east). `flatten R` levels the ground
under that decor within R metres (terrain.py's flatten: flat inside half R, blended out to R) at the height under it,
or at --height for every one; the heightmap is saved. A warning for a decor on water or a road.

The block: `# decor.py <command> <args>` up to `# end decor.py`. A rerun with the same --block NAME (default: the
same arguments) replaces that block where it stands, so tuning one scatter keeps the lines written by hand and the
other blocks; the decor of the block being replaced does not count as there for the spacing. A moved place leaves the
old flatten in the ground (terrain.py to undo it). Then `python3 tools/map/render.py REGION` to see it and
`bin/mapcheck REGION` to check it.
"""

import argparse
import math
import os
import shlex
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from render import CELL_METRES, REPO, box_of, parse, read_table  # noqa: E402
from terrain import Region, flatten, region_dir  # noqa: E402

sys.path.insert(0, os.path.join(REPO, "tools"))
from table import read_tsv  # noqa: E402

SETS_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "sets")
SET_COLUMNS = ("id", "dx", "dz", "yaw", "flatten")
BLOCK_START = "# decor.py "
BLOCK_END = "# end decor.py"
HECTARE = 10000.0
WATER_MARGIN = 0.3  # metres of ground over the water a scattered decor needs
ROAD_MARGIN = 3.0  # metres from a road cell's centre
CLEAR_METRES = 5.0  # from the start, a door, a walker, a monster group, a forage line
GAP_METRES = 1.0  # between two footprints: room for the body (radius 0.4, src/world/body.h) to pass
TRIES_PER_DECOR = 30
PLOT_RADIUS = 9.2  # a building plot's, 13 m a side with its corners (PLOT_METRES, src/world/region.h): it holds only its building


# ---------------------------------------------------------------- the marked blocks


def split_blocks(text):
    """(lines outside the blocks, [(start index in the whole text's lines, end index, header line), ...])."""
    lines = text.splitlines()
    blocks, outside, start = [], [], None
    for i, line in enumerate(lines):
        if start is None and line.startswith(BLOCK_START):
            start = i
        elif start is not None and line.strip() == BLOCK_END:
            blocks.append((start, i, lines[start]))
            start = None
        elif start is None:
            outside.append(line)
    if start is not None:
        raise SystemExit(f"region.map: the block at line {start + 1} has no `{BLOCK_END}` line")
    return outside, blocks


def block_key(header):
    """A block's name: its --block, else its whole header."""
    words = shlex.split(header[len(BLOCK_START):])
    for i, w in enumerate(words):
        if w == "--block" and i + 1 < len(words):
            return words[i + 1]
        if w.startswith("--block="):
            return w[len("--block="):]
    return " ".join(words)


def without_block(text, key):
    """The text with the block of that name left out (what counts as there before a rerun)."""
    lines = text.splitlines()
    for start, end, header in split_blocks(text)[1]:
        if block_key(header) == key:
            return "\n".join(lines[:start] + lines[end + 1:]) + "\n"
    return text


def write_block(text, header, body):
    """The text with the block named by header replaced where it stands, or added at the end."""
    lines = text.splitlines()
    new = [header] + body + [BLOCK_END]
    key = block_key(header)
    for start, end, old in split_blocks(text)[1]:
        if block_key(old) == key:
            return "\n".join(lines[:start] + new + lines[end + 1:]) + "\n"
    while lines and not lines[-1].strip():
        lines.pop()
    return "\n".join(lines + [""] + new) + "\n"


def header_of(command, argv):
    return BLOCK_START + command + " " + " ".join(shlex.quote(w) for w in argv)


# ---------------------------------------------------------------- the ground


def fmt(v):
    return f"{round(v, 2):g}"


def cell_of(grid, x, z):
    """The (row, column) of the cell holding (x, z), clamped to the grid."""
    i = min(max(int(x // CELL_METRES), 0), grid.shape[1] - 1)
    j = min(max(int(z // CELL_METRES), 0), grid.shape[0] - 1)
    return j, i


def ground_at(heights, x, z):
    """The height at (x, z), bilinear between the samples (the edge's height past the last)."""
    fx, fz = x / CELL_METRES, z / CELL_METRES
    i0 = min(max(int(math.floor(fx)), 0), heights.shape[1] - 1)
    j0 = min(max(int(math.floor(fz)), 0), heights.shape[0] - 1)
    i1, j1 = min(i0 + 1, heights.shape[1] - 1), min(j0 + 1, heights.shape[0] - 1)
    tx, tz = min(max(fx - i0, 0.0), 1.0), min(max(fz - j0, 0.0), 1.0)
    top = heights[j0, i0] * (1 - tx) + heights[j0, i1] * tx
    bottom = heights[j1, i0] * (1 - tx) + heights[j1, i1] * tx
    return float(top * (1 - tz) + bottom * tz)


def cell_slopes(heights):
    """Each cell's steepest slope in degrees (the largest gradient at its four corners, as region_gen.py)."""
    gz, gx = np.gradient(heights, CELL_METRES)
    g = np.pad(np.hypot(gx, gz), ((0, 1), (0, 1)), mode="edge")
    steep = np.maximum(np.maximum(g[:-1, :-1], g[:-1, 1:]), np.maximum(g[1:, :-1], g[1:, 1:]))
    return np.degrees(np.arctan(steep))


def near_mask(mask, metres):
    """The cells within `metres` (centre to centre) of a True cell."""
    reach = int(math.ceil(metres / CELL_METRES))
    out = np.zeros_like(mask)
    rows, cols = mask.shape
    for dj in range(-reach, reach + 1):
        for di in range(-reach, reach + 1):
            if math.hypot(di, dj) * CELL_METRES > metres:
                continue
            src = mask[max(0, -dj):rows - max(0, dj), max(0, -di):cols - max(0, di)]
            out[max(0, dj):rows - max(0, -dj), max(0, di):cols - max(0, -di)] |= src
    return out


# ---------------------------------------------------------------- footprints


class Footprints:
    """Each decor id's footprint radius: round its collision boxes (render.py's box_of), 0 for none."""

    def __init__(self):
        self.table = read_table("decor")
        self.cache = {}

    def radius(self, decor_id):
        if decor_id not in self.cache:
            row = self.table.get(decor_id)
            boxes = box_of(row, "decor") if row else []
            self.cache[decor_id] = max((math.hypot(abs(ox) + hx, abs(oz) + hz) for hx, hz, ox, oz, _ in boxes),
                                       default=0.0)
        return self.cache[decor_id]


def kinds_of(text, table):
    """[(id, weight), ...] of a --kind list: an id, or a prefix for every row starting PREFIX_, but no fruit tree and no
    fruit of one (plan map-items): a `fruit_tree` line places those."""
    fruit = {i for k, row in table.items() if row.get("fruit") for i in (k, row["fruit"])}
    out = []
    for part in (p for p in text.split(",") if p):
        name, _, weight = part.partition(":")
        try:
            w = float(weight) if weight else 1.0
        except ValueError:
            raise SystemExit(f"--kind: '{part}': the weight is not a number")
        ids = [name] if name in table else sorted(k for k in table if k.startswith(name + "_") and k not in fruit)
        if not ids:
            raise SystemExit(f"--kind: '{name}' is no decor id and no prefix of one (content/tables/decor.tsv)")
        out += [(i, w / len(ids)) for i in ids]
    return out


# ---------------------------------------------------------------- scatter


def scatter(region, info, args, footprints):
    """[(id, x, z, yaw), ...] of a scatter (see the module's doc)."""
    kinds = kinds_of(args.kind, footprints.table)
    allowed = [region.index_of(s) for s in args.surface.split(",") if s]
    heights, surfaces = region.heights, region.surfaces
    water = info["water"] if info["water"] is not None else -math.inf
    side_x, side_z = surfaces.shape[1] * CELL_METRES, surfaces.shape[0] * CELL_METRES
    x0, z0, x1, z1 = args.area or (0.0, 0.0, side_x, side_z)
    x0, x1 = max(min(x0, x1), 0.0), min(max(x0, x1), side_x)
    z0, z1 = max(min(z0, z1), 0.0), min(max(z0, z1), side_z)

    road = region.index_of("road") if "road" in info["legend"].values() else None
    usable = np.isin(surfaces, allowed) & (cell_slopes(heights) <= args.max_slope)
    if road is not None:
        usable &= ~near_mask(surfaces == road, ROAD_MARGIN)
    rows, cols = np.mgrid[0:surfaces.shape[0], 0:surfaces.shape[1]]
    cx, cz = (cols + 0.5) * CELL_METRES, (rows + 0.5) * CELL_METRES
    in_area = (cx >= x0) & (cx < x1) & (cz >= z0) & (cz < z1)
    target = int(round(args.density * np.count_nonzero(usable & in_area) * CELL_METRES ** 2 / HECTARE))

    keep_clear = [(x, z) for x, z, _ in info["doors"]]
    keep_clear += info["walkers"]
    keep_clear += [(m[1], m[2]) for m in info["monsters"]] + [(f[1], f[2]) for f in info["forage"]]
    if info["start"]:
        keep_clear.append(info["start"][:2])
    # a plot is read as its ruin (render.py), smaller than the plot
    there = [(x, z, PLOT_RADIUS if d == "plot_ruin" else footprints.radius(d)) for d, x, z, _ in info["decor"]]

    rng = np.random.default_rng(args.seed)
    ids, weights = [k for k, _ in kinds], np.array([w for _, w in kinds])
    weights = weights / weights.sum()
    placed = []
    for _ in range(target * TRIES_PER_DECOR):
        if len(placed) >= target:
            break
        x, z = float(rng.uniform(x0, x1)), float(rng.uniform(z0, z1))
        decor_id = ids[int(rng.choice(len(ids), p=weights))]
        yaw = int(rng.integers(0, 360))
        x, z = round(x, 2), round(z, 2)
        if not usable[cell_of(surfaces, x, z)] or ground_at(heights, x, z) < water + WATER_MARGIN:
            continue
        if any(math.hypot(x - px, z - pz) < CLEAR_METRES for px, pz in keep_clear):
            continue
        r = footprints.radius(decor_id)
        if any(math.hypot(x - ex, z - ez) < max(args.spacing, r + er + GAP_METRES) for ex, ez, er in there):
            continue
        placed.append((decor_id, x, z, yaw))
        there.append((x, z, r))
    return placed, target


# ---------------------------------------------------------------- place


def set_path(name):
    if os.path.exists(name):
        return name
    path = os.path.join(SETS_DIR, name if name.endswith(".tsv") else name + ".tsv")
    if not os.path.exists(path):
        known = ", ".join(sorted(f[:-4] for f in os.listdir(SETS_DIR) if f.endswith(".tsv")))
        raise SystemExit(f"no set '{name}' (a path, or one of {SETS_DIR}: {known})")
    return path


def read_set(path, table):
    """[(id, dx, dz, yaw, flatten radius), ...] of a set's TSV."""
    with open(path) as f:
        header, rows = read_tsv(f.read())
    if tuple(header[:len(SET_COLUMNS)]) != SET_COLUMNS:
        raise SystemExit(f"{path}: the header must be {' '.join(SET_COLUMNS)} (tab-separated)")
    out = []
    for row in rows:
        if row[0] not in table:
            raise SystemExit(f"{path}: '{row[0]}' is no decor id (content/tables/decor.tsv)")
        try:
            out.append((row[0], float(row[1]), float(row[2]), float(row[3] or 0), float(row[4] or 0)))
        except ValueError:
            raise SystemExit(f"{path}: '{' '.join(row)}': dx, dz, yaw and flatten must be numbers")
    if not out:
        raise SystemExit(f"{path}: no decor")
    return out


def turned(dx, dz, turn):
    """An offset turned by `turn` degrees, as the game turns a model by its yaw (render.py's box_corners)."""
    c, s = math.cos(math.radians(turn)), math.sin(math.radians(turn))
    return dx * c + dz * s, -dx * s + dz * c


def place(region, info, args, items):
    """[(id, x, z, yaw), ...] of the set at --at, the heights flattened under it; warnings on stderr."""
    ax, az = args.at
    out = []
    water = info["water"] if info["water"] is not None else -math.inf
    road = [i for i, k in info["legend"].items() if k == "road"]
    for decor_id, dx, dz, yaw, radius in items:
        ox, oz = turned(dx, dz, args.turn)
        x, z = round(ax + ox, 2), round(az + oz, 2)
        if radius > 0:
            region.heights = flatten(region.heights, x, z, radius, args.height)
        if ground_at(region.heights, x, z) < water:
            print(f"warning: {decor_id} at {fmt(x)} {fmt(z)} stands in the water", file=sys.stderr)
        elif int(region.surfaces[cell_of(region.surfaces, x, z)]) in road:
            print(f"warning: {decor_id} at {fmt(x)} {fmt(z)} stands on a road", file=sys.stderr)
        out.append((decor_id, x, z, round((yaw + args.turn) % 360, 1)))
    return out


# ---------------------------------------------------------------- command line


def numbers(count):
    def parse_numbers(text):
        try:
            values = tuple(float(v) for v in text.split(","))
        except ValueError:
            values = ()
        if len(values) != count:
            raise argparse.ArgumentTypeError(f"'{text}': give {count} numbers split by commas")
        return values

    return parse_numbers


def walkers(text):
    """(x, z) of every `walker ID X Z ...` line (render.py's parse leaves them out)."""
    out = []
    for line in text.splitlines():
        w = line.split("#", 1)[0].split()
        if len(w) >= 4 and w[0] == "walker":
            try:
                out.append((float(w[2]), float(w[3])))
            except ValueError:
                continue
    return out


def parser():
    p = argparse.ArgumentParser(description=__doc__.split("\n\n")[0], formatter_class=argparse.RawTextHelpFormatter)
    sub = p.add_subparsers(dest="command", required=True)
    s = sub.add_parser("scatter", help="scatter decor by surface and area")
    s.add_argument("region")
    s.add_argument("--kind", required=True, help="decor ids or prefixes, ID[:WEIGHT],...")
    s.add_argument("--surface", required=True, help="surface kinds to stand on, KIND,...")
    s.add_argument("--area", type=numbers(4), metavar="X0,Z0,X1,Z1")
    s.add_argument("--density", type=float, default=40.0, help="decor a hectare of usable ground (40)")
    s.add_argument("--spacing", type=float, default=4.0, help="least metres between two (4)")
    s.add_argument("--max-slope", type=float, default=25.0, help="steepest ground in degrees (25)")
    s.add_argument("--seed", type=int, default=1)
    s.add_argument("--block", help="the block's name (default: the arguments)")
    pl = sub.add_parser("place", help="place a set of decor")
    pl.add_argument("region")
    pl.add_argument("--set", required=True, help="a name in tools/map/sets/, or a path")
    pl.add_argument("--at", type=numbers(2), required=True, metavar="X,Z")
    pl.add_argument("--turn", type=float, default=0.0, help="degrees (0: the set's front faces south)")
    pl.add_argument("--height", type=float, help="the height to flatten to (default: the ground under each)")
    pl.add_argument("--block", help="the block's name (default: the arguments)")
    return p


def main(argv=None):
    argv = sys.argv[1:] if argv is None else list(argv)
    p = parser()
    a = p.parse_args(argv)
    if a.command == "scatter" and (a.density < 0 or a.spacing < 0):
        p.error("--density and --spacing must be 0 or more")
    path = region_dir(a.region)
    map_path = os.path.join(path, "region.map")
    region = Region(path)
    with open(map_path) as f:
        text = f.read()
    rest = argv[1:]
    rest.remove(a.region)  # the block names its region's lines, not the region
    header = header_of(a.command, rest)
    info = parse(without_block(text, block_key(header)))
    info["walkers"] = walkers(text)
    footprints = Footprints()
    if a.command == "scatter":
        placed, target = scatter(region, info, a, footprints)
        summary = f"scatter: {len(placed)} decor of {target} wanted"
    else:
        placed = place(region, info, a, read_set(set_path(a.set), footprints.table))
        region.save()
        summary = f"place: {len(placed)} decor"
    body = [f"decor {d} {fmt(x)} {fmt(z)}" + (f" yaw {fmt(yaw)}" if yaw else "") for d, x, z, yaw in placed]
    with open(map_path, "w") as f:
        f.write(write_block(text, header, body))
    print(f"{summary}; block '{block_key(header)}' in {map_path}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
