"""The paper doll's pictures (plan inventory-screen, design.md Items "Pictures and the paper doll"): renders
tools/blender/models/paper_doll.py headless in Blender 5 and files its layers.

    python3 tools/paper_doll.py [--only room,figure_3,hand_3,sword,...] [--samples N] [--sheet tmp/doll.png]

Every layer is the whole doll frame (DOLL_W x DOLL_H pixels, one camera), so they line up:

* `room` -> media/textures/doll/room.png, dimmed towards its edges (RGB);
* `figure_<n>`, `hand_<n>` -> media/textures/doll/<n>/figure.png and hand.png, whole frames (RGBA): portrait n's
  figure and its right fist, drawn over the main-hand weapon;
* `hand_<gloves id>` -> media/textures/doll/<gloves id>/hand.png: the gloved right fist, over the bare one;
* an item id (ITEM_LAYERS, WEAPONS or RANGED in the Blender script; weapons in one go with models: tools/weapon_render.py) -> media/textures/inventory/<picture>.png, cropped to what it covers
  and padded to whole grid cells (64 pixels, ITEM_CELL_PIXELS): the item's one picture, in the grid and on the doll.
  Its top left on the doll frame goes into its row's doll_offset column (content/tables/items/*.tsv) as "X Y".

* `<item id>_folded` (FOLDED there) -> <picture>_folded.png beside it, cropped the same: a foldable item's grid
  picture (plan foldable-items); no doll_offset, the doll shows the whole one.

--sheet writes a contact sheet: the room with every figure, and one with the full set worn.
"""

import argparse
import os
import subprocess
import sys
import tempfile

import numpy as np
from PIL import Image

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
RENDER = os.path.join(ROOT, "tools", "render.sh")  # Blender 5, one render at a time (plan gate-renders)
SCRIPT = os.path.join(ROOT, "tools", "blender", "models", "paper_doll.py")
ITEMS = os.path.join(ROOT, "content", "tables", "items")
INVENTORY = os.path.join(ROOT, "media", "textures", "inventory")
sys.path.insert(0, os.path.join(ROOT, "tools"))
import media_paths  # noqa: E402  (plan media-groups: files in group folders)

DOLL = os.path.join(ROOT, "media", "textures", "doll")
CELL = 64
PORTRAITS = 24  # 0 to 7 the variety faces, 8 to 15 the Baltic ones (plan baltic-faces), 16 to 19 the Germanic, 20 to 23 the Slavic (plans germanic-faces, slavic-faces)
# The full set the sheet shows, in the doll's draw order (src/rules/character_screen.cpp, dollLayers).
FULL_SET = ["wool_cloak", "bow", "figure_4", "knights_plate", "leather_boots", "leather_belt", "amulet", "iron_helm",
            "round_shield", "sword", "hand_4"]


def table_rows():
    """{id: (path, line index, header)} of every item row."""
    rows = {}
    for name in sorted(os.listdir(ITEMS)):
        if not name.endswith(".tsv"):
            continue
        path = os.path.join(ITEMS, name)
        header = None
        with open(path, encoding="utf-8") as f:
            lines = f.read().split("\n")
        for i, line in enumerate(lines):
            if not line.strip() or line.lstrip().startswith("#"):
                continue
            cells = line.split("\t")
            if header is None:
                header = cells
                continue
            rows[cells[0]] = (path, i, header)
    return rows


def set_cell(path, index, header, column, value):
    with open(path, encoding="utf-8") as f:
        lines = f.read().split("\n")
    cells = lines[index].split("\t")
    cells += [""] * (len(header) - len(cells))
    cells[header.index(column)] = value
    lines[index] = "\t".join(cells)
    with open(path, "w", encoding="utf-8") as f:
        f.write("\n".join(lines))


def crop_to_cells(image):
    """The image cropped to its opaque part, padded evenly to whole cells; and that picture's top left in it."""
    alpha = np.asarray(image)[..., 3]
    ys, xs = np.nonzero(alpha > 6)
    x0, x1, y0, y1 = xs.min(), xs.max() + 1, ys.min(), ys.max() + 1
    w = -(-(x1 - x0) // CELL) * CELL
    h = -(-(y1 - y0) // CELL) * CELL
    left = x0 - (w - (x1 - x0)) // 2
    top = y0 - (h - (y1 - y0)) // 2
    picture = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    picture.paste(image.crop((left, top, left + w, top + h)), (0, 0))
    return picture, int(left), int(top)


def dim_room(image):
    """The room darker towards its edges and top: a dim interior lit round the figure."""
    rgb = np.asarray(image.convert("RGB"), np.float32)
    h, w = rgb.shape[:2]
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)
    d = np.sqrt(((xx - w / 2) / (w * 0.62)) ** 2 + ((yy - h * 0.62) / (h * 0.75)) ** 2)
    light = np.clip(1.0 - 0.75 * d ** 1.6, 0.25, 1.0) * 0.72
    return Image.fromarray(np.clip(rgb * light[..., None], 0, 255).astype(np.uint8), "RGB")


def file_layer(name, path, rows):
    image = Image.open(path).convert("RGBA")
    if name == "room":
        out = os.path.join(DOLL, "room.png")
        dim_room(image).save(out)
    elif name.startswith(("figure_", "hand_")):
        kind, n = name.split("_", 1)  # a portrait's number, or gloves' id (their fist)
        os.makedirs(os.path.join(DOLL, n), exist_ok=True)
        out = os.path.join(DOLL, n, kind + ".png")
        image.save(out, optimize=True)
    else:
        item = name.removesuffix("_folded")
        if item not in rows:
            print(f"no row for {name} in content/tables/items/: skipped")
            return
        picture, x, y = crop_to_cells(image)
        tsv, index, header = rows[item]
        with open(tsv, encoding="utf-8") as f:
            cells = f.read().split("\n")[index].split("\t")
        stem = cells[header.index("picture")] if len(cells) > header.index("picture") else ""
        if item != name:
            whole = media_paths.placed(os.path.join(INVENTORY, (stem or item) + ".png"))
            out = whole.removesuffix(".png") + "_folded.png"  # in its group, beside the whole one
            picture.save(out, optimize=True)
            print(f"{name}: {picture.width // CELL} x {picture.height // CELL} cells")
            return
        out = media_paths.placed(os.path.join(INVENTORY, (stem or item) + ".png"))
        picture.save(out, optimize=True)
        set_cell(tsv, index, header, "doll_offset", f"{x} {y}")
        print(f"{name}: {picture.width // CELL} x {picture.height // CELL} cells at {x} {y}")
        return
    print(f"{name}: {os.path.relpath(out, ROOT)}")


def sheet(out):
    """The room with every figure in a row, then the full set worn."""
    room = Image.open(os.path.join(DOLL, "room.png")).convert("RGBA")
    w, h = room.size
    tiles = []
    for n in range(PORTRAITS):
        tile = room.copy()
        tile.alpha_composite(Image.open(os.path.join(DOLL, str(n), "figure.png")).convert("RGBA"))
        tiles.append(tile)
    worn = room.copy()
    rows = table_rows()
    for layer in FULL_SET:
        if layer.startswith(("figure_", "hand_")):
            kind, n = layer.split("_")
            worn.alpha_composite(Image.open(os.path.join(DOLL, n, kind + ".png")).convert("RGBA"))
            continue
        tsv, index, header = rows[layer]
        with open(tsv, encoding="utf-8") as f:
            cells = f.read().split("\n")[index].split("\t")
        x, y = (int(v) for v in cells[header.index("doll_offset")].split())
        worn.alpha_composite(Image.open(media_paths.find(INVENTORY, layer + ".png")).convert("RGBA"), (max(0, x), max(0, y)))
    tiles.append(worn)
    small = [t.resize((w // 2, h // 2), Image.LANCZOS) for t in tiles]
    board = Image.new("RGB", (w // 2 * 5, h // 2 * 2))
    for i, t in enumerate(small):
        board.paste(t.convert("RGB"), ((i % 5) * (w // 2), (i // 5) * (h // 2)))
    board.save(out)
    print("sheet", out)


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--only", default="")
    ap.add_argument("--samples", type=int, default=64)
    ap.add_argument("--sheet")
    ap.add_argument("--no-render", action="store_true", help="only the sheet")
    args = ap.parse_args(argv)
    if not args.no_render:
        with tempfile.TemporaryDirectory() as tmp:
            cmd = [RENDER, "-b", "--python-exit-code", "1", "--python", SCRIPT, "--", "--out", tmp, "--samples", str(args.samples)]
            if args.only:
                cmd += ["--only", args.only]
            subprocess.run(cmd, check=True, stdout=subprocess.DEVNULL)
            rows = table_rows()
            for name in sorted(os.listdir(tmp)):
                if name.endswith(".png"):
                    file_layer(name[:-4], os.path.join(tmp, name), rows)
    if args.sheet:
        sheet(args.sheet)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
