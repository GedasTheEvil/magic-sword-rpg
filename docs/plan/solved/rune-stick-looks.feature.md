# Rune stick looks: rendered sticks, each school its own wood

Status: solved 2026-12-31 (play-tested by the user). Was: implemented 2026-12-31, waiting for the user's play-test. Was: draft 2026-12-29, size M, needs [rune-stone-looks](rune-stone-looks.feature.md) first.

## Idea

The user, 2026-12-29: render the rune sticks in Blender too, as the rune stones (plan
[rune-stone-looks](rune-stone-looks.feature.md)). Perhaps with the weapons' render tool: see Tool.

Today: `rune_stick()` in `tools/textures/spells.py`, a flat branch, 64 x 128 (1 x 2 cells). 11 files: `rune_stick_<school>` for all seven
schools, `rune_stick_<school>_master` for fire, air, water, earth. An expert stick shows the normal picture.

## Tool

The user's idea: `tools/weapon_render.py`, needing the weapon types plans. Looked at: the tool is there already, so no weapon plan is
needed first. But it is for weapons only: it takes rows of `melee.tsv` and `ranged.tsv`, wants a builder in
`items.py` and a place in the hand or on the back in `paper_doll.py`, and writes the row's `doll_offset`. A stick is never worn. So
(a proposal): use the scene and helpers of rune-stone-looks (light, camera, cutting a sign into a surface), and take from
`weapon_render.py` its way of working: one Blender run for the whole batch, only what is missing unless `--force`, a sheet after each run.

## Plan

The points below are the agent's proposals.

* **Script**: `tools/blender/models/rune_sticks.py` and `tools/rune_sticks.py [--sheet] [--force] [NAME...]`, or a second set in
  the stones' tool if that is less code. Upright, 64 x 128 pixels, tilted a little at most: 1 x 2 cells are narrow.
* **Wood by school**, as the descriptions in `scrolls.tsv` already say:

  | School | Wood |
  |---|---|
  | fire | charred at one end |
  | air | thin, light, a slight twist |
  | water | alder, dark from the river |
  | earth | a root, not a branch: knotted, bent |
  | spirit | pale ash, a bird cut at its head |
  | mind | black elder |
  | body | lime, honey-coloured |

* **Symbol and signs**: the school's symbol in its colour on a flat peeled face in the middle, so it shows on dark wood too. The signs cut above
  and below are those of the stone of the same school and rank (its table): normal none, expert one, master two, grandmaster three.
* **Rank**: normal a raw branch, bark at the ends; expert peeled and smoothed, cord round the ends; master oiled old wood, metal
  rings at both ends (silver, as the master stone's cuts); grandmaster near-black polished wood, gold rings, an amber knob, as
  the grandmaster stone.
* **An expert look of its own** (new): `rune_stick_<school>_expert` for the schools with expert sticks (fire, air, water, earth, body);
  their rows' `picture` in `scrolls.tsv` changes.
* **Grandmaster** sticks for fire, air, water, earth (the user, 2026-12-29): only the pictures here, the items come with
  [magic-grandmaster](../magic-grandmaster.feature.draft.opus.md). 20 pictures in all.
* **Readable in the grid**: check at the size the inventory draws. The symbol comes first; drop a sign's detail before the
  symbol's size.
* Remove `rune_stick()` from `spells.py`, so `--only items` cannot paint over the renders.
* Sheet: `tests/out/rune_sticks.png`, schools by ranks, at 128 pixels and at the grid's size. Show it to the user before the
  pictures are final.
* Tests: the cases in `magic_test.cpp` and `scrolls_test.cpp` that check a stick's picture.
* Docs: design/magic.md (Spell scrolls: "one look per school"), modeling.md, development.md, where-is-x.

## Done

* `tools/rune_sticks.py` paints a face mask per stick (red the symbol, green the stone's signs of the rank, blue the
  cuts' depth, alpha the symbol's outline), `tools/blender/models/rune_sticks.py` builds the stick (rings round a bent
  axis, the face cut flat but for a last roundness, mapped by its UV) on `item_stage.py`'s stage, which now renders
  non-square pictures too (`height`). One Blender run for the batch, only what is missing unless `--force` (NAMEs
  always), the sheet after each run (`tests/out/rune_sticks.png`, at 128 and at the grid's 72). 20 pictures.
* Woods as the table above; the air stick's twist is real ridges, the earth root bent with knots and a flared foot,
  the spirit bird a flat carving on the top. Normal: in its bark but for the peeled front, the signs none; expert:
  peeled, three turns of cord at each end, one sign burnt in; master: oiled dark wood, silver rings, two signs in
  silver, the symbol outlined in silver; grandmaster: near-black polish, gold rings and cuts, an amber knob in a gold
  cup on the top.
* `rune_stick_<school>_expert` for fire, air, water, earth and body; the expert rows of `scrolls.tsv` name them.
  `rune_stick()` left `spells.py` (no `--only items` there any more). The stick's descriptions fit as they were.
* Tests: `magic_test.cpp` (an expert stick's picture), `scrolls_test.cpp` (every scroll's and stick's picture by
  school and rank, its cells).
* The stick is stout (a 1 x 2 picture with a readable symbol leaves no room for a thin one); water's rain sign reads as
  a dark block at the grid's size.


## Play-test

* `tests/play/rune-stick-looks.txt`: a pack with a normal and an expert stick of several schools, the master ones, rune stones beside.
  Each school's wood is its own; school and rank are told apart at a glance.
* Right-click a stick: the picture in the info box is sharp and fits the description (the charred end, the root).
* `tests/out/rune_sticks.png`: all 20, the grandmaster ones the richest.
