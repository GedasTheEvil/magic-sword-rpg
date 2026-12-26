"""Splits a windmill for its turning sails (plan windmill-sails): from the whole mill's .md3 and .detail (village.py's
export, detail_maps.py; placed nowhere, the source) it writes <name>_still (all but the sails, one frame) and
<name>_sails (the four sails, FRAMES frames of a whole turn), both with the mill's own origin, texture and UVs.

    python3 tools/blender/turn_sails.py [NAME...]     # default: all of MILLS

Run it again after the whole mill's .md3 or .detail changed. The four sails are the first one turned (its UVs and detail
too). A whole turn, not the quarter after which the picture repeats: the game blends the last frame into the first,
corner by corner, which would swing each sail back over that quarter. The hub, a round of ten sides, stays with the mill.
"""

import math
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, ".."))
import media_paths  # noqa: E402
from md3 import read_md3, write_md3  # noqa: E402

DECOR = os.path.join(HERE, "..", "..", "media", "models", "decor")
FRAMES = 48
# hub: the middle the sails turn round (the game's axes, y up, the front +z); first: the first sail's triangle, the four
# lie in a row; sail: triangles of one; tilt: degrees the axis rises to the front, so that a sail pointing down clears the smock
# mill's tower, wider at its foot; size: the sails' length and width, so that one pointing down clears the party's
# head (1.8 m) before the post mill.
MILLS = {
    "windmill": {"hub": (0.0, 10.62, 2.77), "first": 848, "sail": 252, "tilt": 5.0, "size": 1.0},
    "windmill_post": {"hub": (0.0, 7.4, 2.65), "first": 1184, "sail": 192, "tilt": 0.0, "size": 0.84},
}
DETAIL_HEAD = 8 + 16 * 6 * 4  # detail_maps.py: the magic, the corners' count, the layers' rows


def turned(v, turn, tilt):
    """v turned clockwise as seen from the front (the lattice trails its stock), then the axis tilted up."""
    x, y, z = v
    x, y = x * math.cos(turn) + y * math.sin(turn), y * math.cos(turn) - x * math.sin(turn)
    return (x, y * math.cos(tilt) + z * math.sin(tilt), z * math.cos(tilt) - y * math.sin(tilt))


def split(name):
    mill = MILLS[name]
    source = media_paths.find(DECOR, name + ".md3")
    (points,), (normals,), uvs = read_md3(source)
    with open(source[:-4] + ".detail", "rb") as f:
        detail = f.read()
    first, sail = 3 * mill["first"], 3 * mill["sail"]
    hub, tilt, size = mill["hub"], math.radians(mill["tilt"]), mill["size"]
    local = [tuple(p[k] - hub[k] for k in range(3)) for p in points]
    for c in range(first, first + 3 * sail):  # the next sail is this one a quarter turn on
        x, y, z = local[c]
        if math.dist((-y, x, z), local[c + sail]) > 0.02:
            sys.exit("%s: its triangles from %d on are not four equal sails" % (name, mill["first"]))

    def write(part, frames, frame_normals, corners):
        stem = "%s_%s" % (name, part)
        path = os.path.join(os.path.dirname(source), stem + ".md3")
        stats = write_md3(path, frames, frame_normals, [uvs[c] for c in corners], name=stem)
        backs = DETAIL_HEAD + 12 * len(uvs)
        with open(path[:-4] + ".detail", "wb") as f:
            f.write(detail[:4] + struct.pack("<i", len(corners)) + detail[8:DETAIL_HEAD])
            f.write(b"".join(detail[DETAIL_HEAD + 12 * c:DETAIL_HEAD + 12 * c + 12] for c in corners))
            f.write(bytes(detail[backs + c // 3] for c in corners[::3]))
        print("%s: %d triangles, %d vertices, %d frames, %d kB" % (stem, stats["tris"], stats["verts"], stats["frames"], stats["bytes"] // 1024))

    rest = [c for c in range(len(uvs)) if not first <= c < first + 4 * sail]
    write("still", [[points[c] for c in rest]], [[normals[c] for c in rest]], rest)
    corners = list(range(first, first + sail)) * 4
    frames, frame_normals = [], []
    for f in range(FRAMES):
        turns = [math.radians(90 * k + 360 * f / FRAMES) for k in range(4) for _ in range(sail)]
        at = [turned((local[c][0] * size, local[c][1] * size, local[c][2]), t, tilt) for c, t in zip(corners, turns)]
        frames.append([tuple(p[k] + hub[k] for k in range(3)) for p in at])
        frame_normals.append([turned(normals[c], t, tilt) for c, t in zip(corners, turns)])
    write("sails", frames, frame_normals, corners)
    print("  lowest point %.2f m" % min(p[1] for fr in frames for p in fr))


if __name__ == "__main__":
    for mill_name in sys.argv[1:] or MILLS:
        split(mill_name)
