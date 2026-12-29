# Spell scroll looks: rendered scrolls, richer the higher the rank

Status: draft 2026-12-29, size M, needs [spell-book-looks](spell-book-looks.feature.draft.opus.md) first.

## Idea

The user, 2026-12-29: render the spell scrolls in Blender too, as the spell books (plan
[spell-book-looks](spell-book-looks.feature.draft.opus.md)).

Today: `scroll()` in `tools/textures/spells.py`, a flat roll with a round seal, 128 x 64 (2 x 1 cells). 14 files: `scroll_<school>` and
`scroll_<school>_master` for all seven schools. An expert scroll shows the normal picture.

## Tool

Not `tools/weapon_render.py`: it is for weapons of `melee.tsv` and `ranged.tsv` with a place on the paper doll (more in
[rune-stick-looks](rune-stick-looks.feature.draft.opus.md), Tool). Use the scene and helpers of the spell books, and its way of
working: one Blender run for the batch, only what is missing unless `--force`, a sheet after each run.

## Plan

The points below are the agent's proposals.

* **Script**: `tools/blender/models/spell_scrolls.py` and `tools/spell_scrolls.py [--sheet] [--force] [NAME...]`, or a second set
  in the books' tool if that is less code. Lying, 128 x 64 pixels, turned a little so that one rolled end shows its spiral.
* **One model**: rolled parchment, its loose edge lifting a little, a ribbon in the school's colour, a wax seal with the school's
  symbol pressed in. The seal is what tells the school: large, facing the player, the symbol lighter than the wax.
* **Rank**:

  | Rank | Look |
  |---|---|
  | normal | plain rough parchment, a thin ribbon, the wax seal |
  | expert | finer parchment, a broad ribbon, wooden rods in the roll |
  | master | vellum, gilt rods with knobs, a gilt rim round the seal |
  | grandmaster | gold rods with set stones, a brocade ribbon, a gold seal case |

* **A touch per school**, from the descriptions in `scrolls.tsv`, where it shows at this size: singed edge (fire), herbs between the
  turns (body), sand (earth), damp stains (water), gilt letters at the loose edge (spirit). It must not cost the seal its room.
* **An expert look of its own** (new): `scroll_<school>_expert`, seven schools; the `picture` of the expert rows in `scrolls.tsv`
  changes.
* **Grandmaster** scrolls for spirit, mind and body (the user, 2026-12-29): only the pictures here, the items come with
  [magic-grandmaster](magic-grandmaster.feature.draft.opus.md). 24 pictures in all.
* **Readable in the grid**: check at the size the inventory draws. Spirit is pale yellow on pale parchment: darker wax there.
* Remove `scroll()` from `spells.py`, so `--only items` cannot paint over the renders.
* Sheet: `tests/out/spell_scrolls.png`, schools by ranks, at 128 pixels and at the grid's size. Show it to the user before the
  pictures are final.
* Tests: the cases in `magic_test.cpp` and `scrolls_test.cpp` that check a scroll's picture.
* Docs: design/magic.md (Spell scrolls: "one look per school"), modeling.md, development.md, where-is-x.
* Not in it: letters and notes (`tools/textures/letters.py`), the sealed scroll of the talk tiles (`ui_icons.py`).

## Play-test

* `tests/play/spell-scroll-looks.txt`: a pack with a normal, an expert and a master scroll of several schools, spell books beside. The
  scrolls look round and solid; school and rank are told apart at a glance.
* Right-click a scroll: the picture in the info box is sharp, the description fits it.
* `tests/out/spell_scrolls.png`: all 24, the grandmaster ones the richest.
