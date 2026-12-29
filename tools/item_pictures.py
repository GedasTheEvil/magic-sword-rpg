"""Inventory pictures of the items (plan data-tables, design.md Items): one flat picture per item, the same in the
inventory grid and on the paper doll, its grid cells from its pixel size (ITEM_CELL_PIXELS in src/world/item_row.h).

    python3 tools/item_pictures.py [--force] [ID...]

For every row of content/tables/items/*.tsv (or the IDs given) whose picture media/textures/inventory/<picture>.png
is missing (all of them with --force): an item with a model is rendered flat by the model viewer (bin/model-viewer
--shot, headless under xvfb-run) with its texture, matted from a black and a white shot, fitted into its cells (CELLS) on a
transparent canvas; one without a model gets a placeholder (a tile with its initials) of its cells. bin/tablecheck
checks every picture exists.

A worn item fitted on the paper doll (its row has a doll_offset) is not this tool's: tools/paper_doll.py renders its
picture on the doll's body, the same in the grid and on the doll (plan inventory-screen); it is skipped here.
"""

import os
import subprocess
import sys
import tempfile

import numpy as np
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
ITEMS = os.path.join(ROOT, "content", "tables", "items")
OUT = os.path.join(ROOT, "media", "textures", "inventory")
sys.path.insert(0, os.path.join(ROOT, "tools"))
import media_paths  # noqa: E402  (plan media-groups: files in group folders)

FONT = os.path.join(ROOT, "media", "fonts", "DejaVuSansCondensed-Bold.ttf")
CELL = 64  # ITEM_CELL_PIXELS
SHOT = 512  # the viewer's square shot

# The cells (wide, tall) of an item drawn flat here, MM's sizes; an item not here gets its kind's. (The worn items'
# pictures are tools/paper_doll.py's.)
CELLS = {"empty_bottle": (1, 2),  # plan alchemy-base: a bottle as tall as a potion
         "broken_bell": (7, 8),  # plan promotion-quests: half a pack
         "sealed_chest": (3, 2)}  # plan bandit-lair
KIND_CELLS = {"melee": (1, 3), "ranged": (2, 5), "armour": (2, 2), "potions": (1, 2), "reagents": (1, 1)}
# The viewer's turn (yaw, pitch) of an item whose default view is not its side; default (0, 0).
# The reagents (plan foraging, tools/blender/models/forage.py) lie on the ground: heaps and bunches read best from above.
VIEWS = {
    "chanterelle": (20, 20), "fly_agaric": (20, 15), "bilberry": (0, 55), "lingonberry": (0, 55),
    "st_johns_wort": (0, 75), "wormwood": (0, 75), "linden_blossom": (0, 75), "snowdrop": (0, 75), "nightshade": (0, 60),
    "broken_bell": (215, 15),
    "sealed_chest": (0, 12),
}
# A placeholder's colour by kind.
KIND_COLOURS = {
    "melee": (96, 96, 110), "ranged": (110, 84, 56), "armour": (120, 86, 60), "jewellery": (150, 120, 40),
    "reagents": (70, 110, 60), "potions": (110, 60, 110), "quest": (150, 110, 40), "books": (150, 140, 110),
    "misc": (100, 100, 90),
}


def read_tsv(path):
    """The rows of a table as dicts (header by name), comments and empty lines left out."""
    header, rows = None, []
    with open(path, encoding="utf-8") as f:
        for line in f.read().splitlines():
            if not line.strip() or line.lstrip().startswith("#"):
                continue
            cells = [c.strip() for c in line.split("\t")]
            if header is None:
                header = cells
            else:
                rows.append(dict(zip(header, cells + [""] * (len(header) - len(cells)))))
    return rows


def items():
    """(kind, row) of every item, the kind its file's name."""
    for name in sorted(os.listdir(ITEMS)):
        if name.endswith(".tsv"):
            for row in read_tsv(os.path.join(ITEMS, name)):
                yield name[:-4], row


def shot(model, texture, view, background, tmp, folder="items"):
    """The model's frame 0 as the viewer draws it on a background colour (0 to 1 each)."""
    yaw, pitch = view
    out = os.path.join(tmp, "white" if background[0] else "black")
    os.makedirs(out, exist_ok=True)
    cmd = ["xvfb-run", "-a", "-s", "-screen 0 1280x1024x24", "timeout", "-k", "5", "30",
           os.path.join(ROOT, "bin", "model-viewer"), os.path.relpath(media_paths.find(os.path.join(ROOT, "media", "models", folder), model + ".md3"), ROOT),
           "--shot", out, "--frames", "0", "--size", f"{SHOT}x{SHOT}", "--yaw", str(yaw), "--pitch", str(pitch),
           "--texture", texture, "--background", ",".join(str(c) for c in background)]
    subprocess.run(cmd, cwd=ROOT, check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    return np.asarray(Image.open(os.path.join(out, model + "_00.png")).convert("RGB"), np.float32)


def render(model, texture, view, tmp, folder="items"):
    """The model flat, its background transparent: matted from a shot on black and one on white, so glass keeps
    its see-through."""
    black = shot(model, texture, view, (0, 0, 0), tmp, folder)
    white = shot(model, texture, view, (1, 1, 1), tmp, folder)
    alpha = np.clip(1.0 - (white - black).mean(axis=2) / 255.0, 0.0, 1.0)
    colour = np.where(alpha[..., None] > 0.004, black / np.maximum(alpha[..., None], 0.004), 0.0)
    rgba = np.dstack([np.clip(colour, 0, 255), alpha * 255]).astype(np.uint8)
    image = Image.fromarray(rgba, "RGBA")
    return image.crop(image.getbbox())


def fit(image, cells):
    """The image scaled into cells (a margin left) and centred on a transparent canvas of their size."""
    w, h = cells[0] * CELL, cells[1] * CELL
    scale = min((w - 8) / image.width, (h - 8) / image.height)
    image = image.resize((max(1, round(image.width * scale)), max(1, round(image.height * scale))), Image.LANCZOS)
    canvas = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    canvas.paste(image, ((w - image.width) // 2, (h - image.height) // 2), image)
    return canvas


def placeholder(kind, name, cells):
    """A tile of the kind's colour with the name's initials: until the item has a model or a drawn picture."""
    w, h = cells[0] * CELL, cells[1] * CELL
    canvas = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    draw = ImageDraw.Draw(canvas)
    colour = KIND_COLOURS.get(kind, (100, 100, 100))
    draw.rounded_rectangle((4, 4, w - 5, h - 5), radius=10, fill=colour + (220,), outline=(20, 20, 20, 255), width=3)
    initials = "".join(word[0] for word in name.replace("'", "").split()[:2]).upper()
    font = ImageFont.truetype(FONT, 26)
    draw.text((w / 2, h / 2), initials, font=font, fill=(240, 235, 220, 255), anchor="mm")
    return canvas


def main(argv):
    force = "--force" in argv
    wanted = {a for a in argv if not a.startswith("--")}
    os.makedirs(OUT, exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        for kind, row in items():
            if wanted and row["id"] not in wanted:
                continue
            if row.get("doll_offset"):
                print(f"{row['id']}: a paper doll picture, made by tools/paper_doll.py")
                continue
            picture = row.get("picture") or row["id"]
            path = media_paths.placed(os.path.join(OUT, picture + ".png"))
            if os.path.exists(path) and not force and not wanted:
                continue
            cells = CELLS.get(row["id"], KIND_CELLS.get(kind, (1, 1)))
            model = row.get("model", "")
            lies = row.get("lies", "")
            if not model and lies:  # plan promotion-quests: a quest item drawn by a decor model
                image = fit(render(lies, lies, VIEWS.get(row["id"], (0, 0)), tmp, "decor"), cells)
            elif model:
                image = fit(render(model, row.get("texture") or model, VIEWS.get(row["id"], (0, 0)), tmp), cells)
            else:
                image = placeholder(kind, row["name"], cells)
            image.save(path)
            print(f"wrote {os.path.relpath(path, ROOT)} ({cells[0]} x {cells[1]} cells{'' if model or lies else ', placeholder'})")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
