"""The UI's icons (plan talk-tile-icons, docs/ui.md): rendered from the models of tools/blender/models/ui_icons.py.

    python3 tools/ui_icons.py [NAME...]        names: the icons', or gold_few, gold_heap, gold_hoard

Renders each icon (all of them, or the NAMEs) headless in Blender 5 on a transparent background, crops it and fits it
into SIZE x SIZE: media/textures/ui/icons/<name>.png, one file per icon. The game shows a repainted one at its next
start. The gold's heaps in an open chest (HEAPS; plan chest-screen) go to media/textures/inventory/misc/, only when
named.
"""

import os
import subprocess
import sys
import tempfile

from PIL import Image

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
OUT = os.path.join(ROOT, "media", "textures", "ui", "icons")
SCRIPT = os.path.join(ROOT, "tools", "blender", "models", "ui_icons.py")
RENDER = os.path.join(ROOT, "tools", "render.sh")  # Blender 5, one render at a time (plan gate-renders)
SIZE = 128
MARGIN = 3
INVENTORY = os.path.join(ROOT, "media", "textures", "inventory", "misc")
# Pixels, 64 a grid cell (ITEM_CELL_PIXELS, src/world/item_row.h).
HEAPS = {"gold_few": (64, 64), "gold_heap": (128, 64), "gold_hoard": (192, 128)}
# The party bar's spellbook button (plan hud-spellbook-rendered): this book and this stone (tools/spell_books.py,
# tools/rune_stones.py), two schools far apart in colour, neither red (the button turns red while the book is open).
SPELLBOOK = ("book_water_master", "rune_spirit_master")


def fit(image, width, height):
    """The image cropped to what shows, scaled into width x height with the margin, centred."""
    image = image.crop(image.getchannel("A").point(lambda a: 255 if a > 8 else 0).getbbox())
    scale = min((width - 2 * MARGIN) / image.width, (height - 2 * MARGIN) / image.height)
    # Premultiplied while scaling, so the edge keeps its colour.
    image = image.convert("RGBa").resize([max(1, round(s * scale)) for s in image.size], Image.LANCZOS).convert("RGBA")
    canvas = Image.new("RGBA", (width, height), (0, 0, 0, 0))
    canvas.paste(image, ((width - image.width) // 2, (height - image.height) // 2))
    return canvas


def masks(folder):
    """The spellbook's book and stone (SPELLBOOK): their masks, painted as for their inventory pictures."""
    import rune_stones
    import spell_books
    os.makedirs(folder)
    for name, tool in zip(SPELLBOOK, (spell_books, rune_stones)):
        _, school, rank = name.split("_")
        tool.mask(school, rank).save(os.path.join(folder, name + ".png"))


def main(names):
    os.makedirs(OUT, exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        only = ["--only", ",".join(names)] if names else []
        out, mask_dir = os.path.join(tmp, "out"), os.path.join(tmp, "masks")
        os.makedirs(out)
        masks(mask_dir)
        subprocess.run([RENDER, "-b", "--factory-startup", "--python-exit-code", "1", "--python", SCRIPT, "--", out, *only,
                        "--masks", mask_dir], check=True, stdout=subprocess.DEVNULL)
        for name in sorted(os.listdir(out)):
            size = HEAPS.get(name.removesuffix(".png"))
            path = os.path.join(INVENTORY if size else OUT, name)
            fit(Image.open(os.path.join(out, name)).convert("RGBA"), *(size or (SIZE, SIZE))).save(path)
            print(f"wrote {os.path.relpath(path, ROOT)}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
