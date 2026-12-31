"""The spell scrolls' inventory pictures (plan spell-scroll-looks, design/magic.md Spell scrolls), rendered from the
scrolls of tools/blender/models/spell_scrolls.py.

    python3 tools/spell_scrolls.py [--force] [NAME...]   renders what is missing of all 24 (--force: all of them;
                                                          NAMEs: these, always, e.g. scroll_fire_expert), then the sheet
    python3 tools/spell_scrolls.py --sheet               the sheet alone

One look per school and rank: rolled parchment, a ribbon in the school's colour, a wax seal with the school's symbol
(the spellbook's, tools/textures/spells.py `school_sign`) pressed in; the rank in the parchment, the rods, the ribbon
and the seal's rim; a touch per school (singed, damp, sand, gilt letters, herbs). Paints each seal's mask, renders the
scrolls headless in Blender 5 in one run and fits them into 128 x 64 (2 x 1 cells):
media/textures/inventory/magic/scroll_<school>[_<rank>].png, the normal one without its rank. The sheet:
tests/out/spell_scrolls.png, the scrolls by school and rank, at their size and at the grid's (not shipped).
"""

import os
import sys

from PIL import Image, ImageDraw, ImageFilter

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
sys.path.insert(0, os.path.join(ROOT, "tools"))
sys.path.insert(0, os.path.join(ROOT, "tools", "textures"))
import rune_sticks  # noqa: E402
import spells  # noqa: E402
from rune_stones import RANKS  # noqa: E402

SCRIPT = os.path.join(ROOT, "tools", "blender", "models", "spell_scrolls.py")
SHEET = os.path.join(ROOT, "tests", "out", "spell_scrolls.png")
SCHOOLS = ("fire", "air", "water", "earth", "spirit", "mind", "body")
# The scrolls there are (design/magic.md): every school normal to master; grandmaster for the self schools alone
# (their items plan magic-grandmaster; the elements' grandmaster spells come from stones).
SCROLLS = [(s, r) for s in SCHOOLS for r in RANKS if r != "grandmaster" or s in ("spirit", "mind", "body")]
MASK = 512  # the seal's face, its diameter (spell_scrolls.py SEAL_R)
SIZE = (2 * rune_sticks.CELL, rune_sticks.CELL)


def name(school, rank):
    return f"scroll_{school}" + ("" if rank == "normal" else f"_{rank}")


def mask(school, rank):
    """The seal's mask: red the symbol, blue it blurred (pressed into the wax)."""
    white, clear = (255, 255, 255, 255), (0, 0, 0, 0)
    symbol = Image.new("RGBA", (MASK, MASK), clear)
    s = 0.72 * MASK
    spells.school_sign(ImageDraw.Draw(symbol), school, (MASK - s) / 2, (MASK - s) / 2, s, white, round(s * 0.1),
                       hole=clear)
    red = symbol.getchannel("A")
    depth = red.point(lambda v: 255 if v else 0).filter(ImageFilter.GaussianBlur(MASK / 200))
    return Image.merge("RGB", (red, Image.new("L", (MASK, MASK), 0), depth))


def sheet():
    rune_sticks.grid_sheet(SHEET, list(SCHOOLS), SCROLLS, SIZE, name)


if __name__ == "__main__":
    sys.exit(rune_sticks.main(sys.argv[1:], SCRIPT, [name(s, r) for s, r in SCROLLS],
                              lambda n: mask(*rune_sticks.parse(n)), SIZE, sheet, "scroll"))
