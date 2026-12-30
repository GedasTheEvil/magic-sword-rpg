"""The spell books' inventory pictures (plan spell-book-looks, design/magic.md Learning), rendered from the books of
tools/blender/models/spell_books.py.

    python3 tools/spell_books.py [NAME...]           renders them (all 24, or the NAMEs: book_fire_expert, ...)
    python3 tools/spell_books.py --sheet [NAME...]   the sheet alone, or after rendering the NAMEs

One look per school and rank: the leather in the school's colour, the school's symbol (the spellbook's,
tools/textures/spells.py `school_sign`) on the cover, the rank in the binding. Paints each book's cover mask (the
symbol, the tooled lines), renders the books headless in Blender 5 and fits them into 128 x 128 (2 x 2 cells):
media/textures/inventory/magic/book_<school>_<rank>.png. --sheet: tests/out/spell_books.png, the books by school and
rank, at 128 pixels and at the grid's size, the rune stones beside (not shipped).
"""

import os
import subprocess
import sys
import tempfile

from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
sys.path.insert(0, os.path.join(ROOT, "tools"))
sys.path.insert(0, os.path.join(ROOT, "tools", "textures"))
import media_paths  # noqa: E402
import spells  # noqa: E402
from rune_stones import RANKS, SIZE, SMALL, STONES  # noqa: E402
from ui_icons import RENDER, fit  # noqa: E402

SCRIPT = os.path.join(ROOT, "tools", "blender", "models", "spell_books.py")
OUT = os.path.join(ROOT, "media", "textures", "inventory", "magic")
SHEET = os.path.join(ROOT, "tests", "out", "spell_books.png")
SCHOOLS = ("fire", "air", "water", "earth", "spirit", "mind", "body")
# The books there are (design/magic.md): every school normal to master; grandmaster for the self schools alone (the
# elements' grandmaster spells come from stones).
BOOKS = [(s, r) for s in SCHOOLS for r in RANKS if r != "grandmaster" or s in ("spirit", "mind", "body")]
COVER_W, COVER_H = 1.30, 1.80  # the cover in Blender (spell_books.py W, H)
MASK_W, MASK_H = round(1024 * COVER_W / COVER_H), 1024
# A rank's cover, in fractions of the mask (y down): the symbol's middle and its size (of the width).
LAYOUTS = {
    "normal": ((0.44, 0.47), 0.66),
    "expert": ((0.5, 0.48), 0.66),
    "master": ((0.46, 0.48), 0.62),
    "grandmaster": ((0.47, 0.5), 0.58),
}


def name(school, rank):
    return f"book_{school}_{rank}"


def tooling(d, rank):
    """The rank's tooled lines: an expert's blind frame, a master's gilt double frame with dots at its corners, a
    grandmaster's blind lattice inside the gold frame."""
    w, h, white = MASK_W, MASK_H, 255
    if rank == "expert":
        m = 0.08 * w
        d.rectangle([m, m, w - m, h - m], outline=white, width=round(0.012 * w))
    if rank == "master":
        for m, k in ((0.07, 0.012), (0.105, 0.007)):
            d.rectangle([m * w, m * w, w - m * w, h - m * w], outline=white, width=round(k * w))
        for x in (0.15 * w, w - 0.15 * w):
            for y in (0.15 * w, h - 0.15 * w):
                r = 0.022 * w
                d.ellipse([x - r, y - r, x + r, y + r], fill=white)
    if rank == "grandmaster":
        x0, x1, y0, y1, step = 0.13 * w, 0.85 * w, 0.1 * h, 0.9 * h, 0.12 * w
        lattice = Image.new("L", (w, h), 0)
        ld = ImageDraw.Draw(lattice)
        k = -h
        while k < w + h:
            ld.line([(k, 0), (k + h, h)], fill=white, width=round(0.006 * w))
            ld.line([(k + h, 0), (k, h)], fill=white, width=round(0.006 * w))
            k += step
        keep = Image.new("L", (w, h), 0)
        ImageDraw.Draw(keep).rectangle([x0, y0, x1, y1], fill=white)
        (cx, cy), size = LAYOUTS[rank]
        r = 0.36 * w
        ImageDraw.Draw(keep).ellipse([cx * w - r, cy * h - r, cx * w + r, cy * h + r], fill=0)
        d.bitmap((0, 0), Image.composite(lattice, Image.new("L", (w, h), 0), keep), fill=white)


def mask(school, rank):
    """The front cover's mask: red the symbol, green the tooled lines, blue the symbol blurred (its depth)."""
    (cx, cy), size = LAYOUTS[rank]
    white, clear = (255, 255, 255, 255), (0, 0, 0, 0)
    symbol = Image.new("RGBA", (MASK_W, MASK_H), clear)
    s = size * MASK_W
    spells.school_sign(ImageDraw.Draw(symbol), school, cx * MASK_W - s / 2, cy * MASK_H - s / 2, s, white,
                       round(s * 0.1), hole=clear)
    lines = Image.new("L", (MASK_W, MASK_H), 0)
    tooling(ImageDraw.Draw(lines), rank)
    red = symbol.getchannel("A")
    depth = red.point(lambda v: 255 if v else 0).filter(ImageFilter.GaussianBlur(MASK_W / 300))
    return Image.merge("RGB", (red, lines, depth))


def render(names):
    with tempfile.TemporaryDirectory() as tmp:
        masks, out = os.path.join(tmp, "masks"), os.path.join(tmp, "out")
        os.makedirs(masks)
        os.makedirs(out)
        for n in names:
            _, school, rank = n.split("_")
            mask(school, rank).save(os.path.join(masks, n + ".png"))
        subprocess.run([RENDER, "-b", "--factory-startup", "--python-exit-code", "1", "--python", SCRIPT, "--", out, masks,
                        "--only", ",".join(names)], check=True, stdout=subprocess.DEVNULL)
        for n in names:
            path = media_paths.placed(os.path.join(OUT, n + ".png"))
            fit(Image.open(os.path.join(out, n + ".png")).convert("RGBA"), SIZE, SIZE).save(path)
            print(f"wrote {os.path.relpath(path, ROOT)}")


def sheet():
    """The books by school (rows) and rank (columns), each at 128 pixels and at SMALL beside it, the school's rune
    stones of the same rank under them at SMALL, on the grid's grey."""
    cell_w, cell_h, left = SIZE + SMALL + 12, SIZE + 18, 60
    pic = Image.new("RGB", (left + len(RANKS) * cell_w, 16 + len(SCHOOLS) * cell_h), (58, 56, 54))
    d = ImageDraw.Draw(pic)
    font = ImageFont.load_default()
    for c, rank in enumerate(RANKS):
        d.text((left + c * cell_w + 4, 2), rank, fill=(220, 200, 160), font=font)
    for r, school in enumerate(SCHOOLS):
        y = 16 + r * cell_h
        d.text((4, y + SIZE // 2), school, fill=(220, 200, 160), font=font)
        for c, rank in enumerate(RANKS):
            x = left + c * cell_w
            path = media_paths.placed(os.path.join(OUT, name(school, rank) + ".png"))
            if (school, rank) in BOOKS and os.path.exists(path):
                book = Image.open(path).convert("RGBA")
                pic.paste(book, (x, y), book)
                small = book.resize((SMALL, SMALL), Image.LANCZOS)
                pic.paste(small, (x + SIZE + 4, y), small)
            stone = media_paths.placed(os.path.join(OUT, f"rune_{school}_{rank}.png"))
            if (school, rank) in STONES and os.path.exists(stone):
                small = Image.open(stone).convert("RGBA").resize((SMALL, SMALL), Image.LANCZOS)
                pic.paste(small, (x + SIZE + 4, y + SIZE - SMALL + 14), small)
    os.makedirs(os.path.dirname(SHEET), exist_ok=True)
    pic.save(SHEET)
    print(f"wrote {os.path.relpath(SHEET, ROOT)}")


def main(args):
    want_sheet = args[:1] == ["--sheet"]
    names = args[1:] if want_sheet else args
    known = [name(s, r) for s, r in BOOKS]
    unknown = [n for n in names if n not in known]
    if unknown:
        sys.exit("no such book: " + ", ".join(unknown) + " (tools/spell_books.py BOOKS)")
    if names or not want_sheet:
        render(names or known)
    if want_sheet:
        sheet()
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
