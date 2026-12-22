# Foldable items: a folded picture in the grid, the full one on the doll

Status: solved 2026-12-22 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-13, size S, prio low, needs nothing first.

## Idea

The user, 2026-12-13: MM6-8's way, a foldable item lies folded in the inventory grid and shows whole on the paper doll.
The only one now: the cloak (`wool_cloak`, today one 256 x 384 picture: 4 x 6 cells in the grid). Folded: 2 x 1 cells
(width x height, as the weapons' sizes).

## Plan

* Two pictures for a foldable item: the doll's stays `media/textures/inventory/<picture>.png` (what
  `tools/paper_doll.py` renders, with its `doll_offset`); the grid's is `<picture>_folded.png`, 128 x 64. An item is
  foldable when its folded picture exists (no table column), or an explicit `folded` column if the validator needs to
  check it: the implementer's choice, said in the item tables' header comments.
* The grid cells come from the folded picture's size (`itemCells`); the grid, the drag picture and a refused drop's
  return use the folded one; the doll and its pixel hit test use the full one. Dropping on the doll or taking off works
  as now.
* The folded cloak: rendered in Blender (`tools/blender/models/paper_doll.py`: the cloak's cloth folded into a flat
  bundle, from the inventory pictures' camera angle) or painted; the same look as the other inventory pictures.
* Tests: a unit test that a foldable item takes 2 x 1 cells and fits a 2 x 1 hole; a scenario: the cloak in the grid,
  then worn, `shot` both; docs: design.md Items (folded items), glossary row (folded picture), Where is X.

## As built

* Foldable: the file `<picture>_folded.png` exists (`itemGridPictureFile`), no table column; said in armour.tsv's header
  and design.md Items. `bin/tablecheck` checks both pictures.
* The folded cloak is rendered: `folded_cloak` (`tools/blender/models/paper_doll.py`), `python3 tools/paper_doll.py --only
  wool_cloak_folded`.
* A shop's shelf and its page of the pack show the folded picture too.
* Old saves: the cloak keeps its cell, now 2 x 1.

## Play-test

`bin/game --play tests/play/foldable-items.txt`

* The wool cloak lies in Darius's grid as a 2 x 1 folded bundle; dragged onto the doll it shows whole on the
  figure's back; taken off, folded again in the grid.
