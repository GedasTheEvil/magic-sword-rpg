# Real Baltic folk signs in the rune atlas

Status: solved 2026-12-21 (play-tested by the user). Was: implemented 2026-12-21, waiting for the user's play-test. Was: draft 2026-12-21, size M, needs nothing first.

## Idea

The 22 rune signs of plan [letters-runes](letters-runes.feature.md) (`content/tables/rune_signs.tsv`, atlas
`media/textures/runes/signs.png`, drawn by `tools/textures/runes.py`) are mostly our own drawings after Baltic folk
signs. The user wants the real ones next to them: the Baltic (Lithuanian, Latvian) folk signs of the reference sheet
[ancient-baltic-pagan-symbols-lithuania-latvia.webp](../references/ancient-baltic-pagan-symbols-lithuania-latvia.webp),
ten groups of five (rain four).

This plan only adds them as assets: table rows, atlas cells, docs. No rune item, map or rule uses them yet; later
plans (rune stones, carved stones and posts, shrines, painted cloths) pick from them.

One exception, the user's rule: the fire signs' **ugniavijas** (the sheet's 2nd and 3rd fire signs, hooked crosses)
can read as a swastika to a player who does not know the folk sign. Neither is drawn. In their place one sign after
the user's correction [ungviavijas.png](../references/ungviavijas.png): a straight cross, each arm with one short
slanted stroke at its end, all four turning the same way, the hooks open (no right-angle bends, no closed corners).
Never draw a right-angle hooked cross, nor any sign that could pass for one, in this or a later plan.

## Plan

* Rows in `rune_signs.tsv`, appended after the existing 22 (the atlas cells of the old ones keep their place), origin
  `nature`. The borrowed rule (at most one in five) only gets easier. Ids `<group>_<what>`, the existing `sun`,
  `moon`, `star`, `fire` stay as they are. Meanings short, in the file's style; the implementer may reword. Suggested
  rows, left to right on the sheet:

  | Group | Ids (sheet order) | Picture |
  |---|---|---|
  | Sun | `sun_disc`, `sun_rays`, `sun_cross_rays`, `sun_fringed`, `sun_blazing` | a ring; ring with 8 rays; cross of rays through a ring; ring with fringed rays at the four sides; filled ring with thick rays |
  | Moon | `moon_face`, `moon_halves`, `moon_crescents`, `moon_full`, `moon_boat` | a round face; two half discs back to back; two crescents back to back; a ring with a thick crescent edge; a lying crescent |
  | Star | `star_cross`, `star_petal`, `star_cross_bar`, `star_diamond`, `star_eight` | a plain cross; a cross of four petals; a cross with barred ends; a diamond with crossing arms; an eight-ray asterisk |
  | Light | `light_cross`, `light_wheel`, `light_wheel6`, `light_wheel8`, `light_full` | a ring quartered; a ring with a cross and an inner ring; a six-spoke wheel; an eight-spoke wheel; a filled spoked wheel |
  | Fire | `fire_cross`, `ugniavijas`, `fire_whirl`, `fire_ring` | a cross of outlined arms; the user's correction (above); a whirl of curved arms; a ring with a whirl inside |
  | Sky | `sky_roof`, `sky_fork`, `sky_dew`, `sky_double`, `sky_tree` | an open angle; an angle on a post; an angle with three dots; two nested angles; a forked figure with dots |
  | Land | `land_field`, `land_crossed`, `land_star`, `land_plots`, `land_ploughed` | a square; a square with its diagonals; a square with diagonals and a cross; a square in four with a dot each; a hatched square |
  | Time | `time_spiral`, `time_s`, `time_knot`, `time_link`, `time_waves` | a spiral; an S; a loop knot; two hooks facing; a running chain of S-curls |
  | Rain | `rain_straight`, `rain_slant`, `rain_storm`, `rain_hill` | vertical hatching; slanted hatching; a wide band of dense hatching; a hatched triangle |
  | Winds | `winds_cross`, `winds_diamond`, `winds_star`, `winds_flower`, `winds_rosette` | a cross with forked ends; four filled diamonds; a rayed cross with a centre; an eight-petal flower; a rosette with a ring |

  That is 48 rows (the sheet's 49 less the two ugniavijas, plus the correction), 70 signs in all: a 512 x 576 atlas.
* Storage, the implementer's choice (the user, 2026-12-21: one PNG per sign is fine too, easier to extend). Either
  grow the atlas as above, or switch every sign (old and new) to its own file `media/textures/runes/signs/<id>.png`
  (64 x 64, white strokes on nothing; a new sign is then one file and one table row, no cell order to keep). The
  per-file way needs code: `ItemIcons::signs` (`game/item_icons.cpp`) and `ui::InfoSigns` read cells of one atlas
  today, and the loader's atlas size check (`tables.cpp`) becomes a check that each row has its file (and each file
  its row). It also needs `RUNE_SIGNS_PICTURE`, the table's header comment, the glossary `rune sign` row,
  where-is-x.md and the tool's docstring updated, and `tools/media_check.py` to accept the folder. Prefer per-file
  unless it grows this plan past size M.
* Drawings in `tools/textures/runes.py` `SIGNS`, same style as the old ones: white strokes on nothing, 64 x 64 cell,
  the same stroke width. After the sheet, not traced from it: the sheet's look is the reference, the strokes are ours.
  Curves (rings, spirals, crescents) as polylines of enough points to read round at 64 pixels; filled parts (the
  full moon edge, the filled wheel, the diamonds) as solid shapes; hatching (rain, ploughed land) as parallel strokes
  spaced to stay readable at 64 and at the info box's size. The tool may need a small helper for rings and arcs.
  Run `python3 tools/textures/runes.py --only signs`; the 22 old cells must come out pixel-equal (they are drawn by
  the same code; check it with a diff of the old atlas's first three rows).
* Docs: [game-lore.md](../../game-lore.md#runes) Runes gets a short paragraph: the real folk signs by group (sun, moon,
  star, light, fire, sky, land, time, rain, winds), what each group means, that they are free folk motifs, and the
  ugniavijas rule above. The table's header comment names the groups and this plan. Glossary: a row for
  `ugniavijas` (the fire whirl sign; only the user's corrected form is drawn) and a note in the `rune sign` row.
  [where-is-x.md](../../where-is-x.md) Reading row: nothing new to add beyond the plan name if wanted.
* Unit test (`reading_test.cpp`): the shipped `rune_signs.tsv` loads without error and has the new ids; the atlas size
  check (`tables.cpp`, loader) already fails on a wrong atlas height.
* A sheet view for the user and for later plans: `tools/textures/runes.py --sheet` (or a scenario shot) writing a
  dark-background preview with each cell's id under it to `tests/out/rune_signs.png`, not shipped. Implementer's
  choice how.

## Play-test

* `python3 tools/textures/runes.py --sheet`, then open `tests/out/rune_signs.png`: the 70 signs with their ids; the
  new ones (from `sun_disc` on) follow the reference sheet's groups; the fire group shows the corrected ugniavijas, and
  there is no hooked cross anywhere.
* `bin/game --play tests/play/baltic-folk-signs.txt`: right-click the rune staff and the rune stone in Eglė's pack.
  Their info boxes show the same signs as before.

## Done

* Storage: one file a sign, `media/textures/runes/signs/<id>.png` (the atlas `signs.png` is gone). `ItemIcons::signs`
  loads each by id, `ui::InfoSign` holds its texture, and `checkTableFiles` checks that every row has a 64 x 64 file
  and every file has a row.
* The old 22 drawn per file match their old atlas cells (alpha 3 at most on the bottom edge, which was bleed from the
  cell below).
* 48 rows appended, ids as in the plan. The meanings are ours, in the file's style.
* `runes.py`: helpers for arcs, rings, discs, lenses, crescents, spirals, whirls and hatching; parts `fill`, `thin`
  and `cut`; `--only signs ID...` redraws only those; `--sheet` writes the preview.
