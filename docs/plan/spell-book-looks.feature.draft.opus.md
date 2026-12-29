# Spell book looks: rendered books, richer the higher the rank

Status: draft 2026-12-29, size M, needs nothing first.

## Idea

The user, 2026-12-29: the spell books "look very flat now"; render them from a book model, as the rune stones (plan
[rune-stone-looks](rune-stone-looks.feature.draft.opus.md)). Books and stones are both 2 x 2 cells; "a bit of artistic freedom".

Today: `book()` in `tools/textures/spells.py` draws a flat cover in the school's colour with a white symbol, gilt corners
from expert, gilt bands from master. 21 files, `book_<school>_<rank>.png`, 128 x 128: seven schools, normal to master.

## Which books

The 21 of today, and grandmaster for spirit, mind and body: 24 pictures. No elemental grandmaster books (the user, 2026-12-29:
those spells come from stones alone). The three grandmaster books' items come with
[magic-grandmaster](magic-grandmaster.feature.draft.opus.md); their pictures ship here.

## Plan

The points below without "the user" are the agent's proposals.

* **Script**: `tools/blender/models/spell_books.py` (Cycles, orthographic, transparent) and a small `tools/spell_books.py [--sheet]
  [NAME...]` through `tools/render.sh`. Light, camera and helpers shared with the rune stones, so both look like one set.
  Same file names and size: no code and no table's `picture` changes.
* **Pose**: closed, turned and tilted a little, so the spine and the page block show; the cover still faces the player enough to read its
  symbol. The same pose for every book.
* **One look per school and rank** (the user, 2026-12-16): the leather in the school's colour, more muted than today's flat
  fill but told apart at a glance; the school's symbol (`SIGNS` in `interior_props.py`) on the cover. The rank changes the
  binding:

  | Rank | Binding |
  |---|---|
  | normal | plain worn leather, the symbol pressed in and painted, a cord or strap |
  | expert | better leather, raised bands on the spine, metal corners, the symbol inlaid |
  | master | tooled leather, gilt corners and bands, a clasp, gilt page edges |
  | grandmaster | a treasure binding: gold frame, set stones, the symbol in relief, two clasps |

* No letters on the cover, and no Baltic signs: those are the rune stones'.
* **Spirit** is pale yellow: gilt does not show on it. Use a darker metal or a darker leather, as today's drawing does.
* **Readable in the grid**: check at the size the inventory draws. School first, then rank, at a glance.
* Remove `book()` from `spells.py` so `--only items` cannot paint over the renders; keep `scroll` and `rune_stick`.
* Descriptions in `books.tsv`: correct those that no longer fit the look.
* Sheet: `tests/out/spell_books.png`, schools by ranks, at 128 pixels and at the grid's size, the rune stones beside if they are
  done. Show it to the user before the pictures are final.
* Docs: design/magic.md (Learning: the looks), modeling.md (the script's row), development.md, where-is-x.
* Not in it: the prayer book and other readable books, scrolls (plan [spell-scroll-looks](spell-scroll-looks.feature.draft.opus.md)), the spellbook screen, the books in the shop interiors.

## Play-test

* `tests/play/spell-book-looks.txt`: a pack with a normal, an expert and a master book of several schools, rune stones beside. The books
  look solid (spine, pages, metal), and school and rank are told apart at a glance.
* Right-click a book: the picture in the info box is sharp, the description fits it.
* `tests/out/spell_books.png`: all 24, the three grandmaster ones the richest.
