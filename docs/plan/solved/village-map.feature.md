# The first region: a village at a forest edge

Status: solved 2026-12-14 (play-tested by the user). Was: implemented 2026-12-13, waiting for the user's play-test. Was: draft 2026-12-13, size M, needs first: [village-buildings](village-buildings.feature.md), [forest-flora](forest-flora.feature.md).

## Idea

The first playable region ([design.md](../../design.md#first-map), [game-lore.md](../../game-lore.md#the-first-village-proposal)):
a small village at a forest's edge, where the new game starts. This plan builds the map only: terrain, placing the
buildings and decor, doors, the rats standing; the models are their own drafts:
[village-buildings](village-buildings.feature.md), [forest-flora](forest-flora.feature.md).
What happens in it comes in drafts that need this one: [bat-cave](../bat-cave.feature.draft.opus.md),
[foraging](../foraging.feature.draft.opus.md), [village-npcs](../village-npcs.feature.draft.opus.md),
[village-shops](../village-shops.feature.draft.opus.md), [village-quests](../village-quests.feature.draft.opus.md) (also
needs [monster-combat](../monster-combat.feature.draft.opus.md)).

The user, 2026-12-13: buildings MM's way (solid exteriors, the door opens a building screen, no walk-in interiors);
around the village a small lake and a river (both), fields and barns, a hill fort, a sacred grove, and a larger
forest with a small bog inside.

## Names

The user, 2026-12-13 (check none is a real place's name; if one is, ask): the region **Pagirys** (directory
`content/maps/pagirys/`, `region pagirys`), the village **Laumkiemis**, the lake **Laumežeris** (the laumės' lake),
the river **Juodupis** ("black river"), the bog **Raganų raistas** ("the witches' bog"), the hill fort
**Ąžuolkalnis** ("oak hill").

Checked 2026-12-13: Pagirys (two tiny villages), Juodupis (39 streams) and Laumežeris (a 0.6 ha lake) are real
folk toponyms; the user keeps all the names.

## Plan

* **Layout** (a proposal; x east, z south, 512 m square; the user reviews the top-down render before the decor is
  placed):
  * Village on flat ground (`--flat`) around (230, 280), r about 45 m: log houses round an open yard, a well in the
    middle, fences, on the lake's north-east shore. A small pier into the lake.
  * A small lake south-west of the village, around (170, 390), r about 40 m; a river from the north edge (x about
    300) down past the village into it.
  * Fields west and north-west of the village (about 90 to 190, 210 to 310): ploughed and rye strips, fences, a
    granary (klėtis) and two barns at the fields' edge, the rats' place.
  * Sacred grove on the village's forest side, around (300, 250): an old oak bigger than the others, a stone fire
    altar (aukuras) with its fire, a ring of birches.
  * Forest: the east half and the north-east, dense (pine, spruce, birch, oak), thinning towards the village. Inside
    it, around (420, 160), a small bog, r about 30 m: moss, shallow pools at the water height (wading, design.md
    Movement), reeds, dead trees.
  * Hill fort north-west, around (110, 110): a steep hill (25 to 30 m), its flat top ringed by a palisade with one
    gate, a ramp road up. Empty for now (its chief: later). A rock outcrop at its foot for the bat cave's mouth (the
    door itself: plan bat-cave).
  * Roads (`--road`): the village to the west edge (a future region), the village up to the hill fort, a forest
    track east to the bog. No edge neighbours yet.
  * `start`: the village's south entrance, facing north into the yard.
* **Terrain**: `tools/map/region_gen.py` once with the flats, lake, river, roads above; then `tools/map/terrain.py`
  for the hill fort, the bog's hollow, the fields. New surfaces with textures, normal maps and footstep sounds:
  `field` (ploughed earth), `forest` (needles and leaves), `moss` (bog). Reuse grass, dirt, sand, road, rock, lakebed.
* **Models**: from plans village-buildings and forest-flora (placed here, not made). Houses face the yard; the
  door's spot: X 0 on the front (+z) face of the decor's first box (decor.tsv's header, plan village-buildings). The layout and terrain can be made and shown before they land.
* **Doors**: `door X Z screen ID` at each building's door: `elder`, `herb_woman`, `smith`, `tavern`, `granary`, and
  a few dwellings (`house_<n>`). They open today's "Nobody answers the door yet" screen until village-npcs.
* **Monsters**: rats outside the granary and barns (no interiors; the user, 2026-12-13), `rat` and a
  few `rat_giant`, none elsewhere; bats: plan bat-cave.
* **The new game starts here**: `bin/game` without `--map` loads this region (`main.cpp`'s default and its `--help`
  line); party creation leads into it. `test-region`, `test-north`, `test-dungeon` stay for tests and scenarios.
* **Checks**: `bin/mapcheck` without error or warning; the decor rows pass the table checks; Where is X row for the
  region; glossary rows for the new terms (klėtis, aukuras, svirtis) if used in code or docs.
* **Tests**: a scenario walking from `start` into the yard to the elder's door (`expect` the door hint), and `shot`s
  of the yard, the grove, the bog and the hill fort's gate for the user.

## Done (2026-12-13)

* Terrain: `region_gen.py` once (seed 21, hills 20 m), then one-off edits with terrain.py's functions (region.map's
  header lists them). The user approved the top-down render before the decor.
* As built, against the proposal: the river runs east of the village (from x 300 on the north edge, south past the
  grove, west into the lake), so the forest track to the bog crosses it at a ford (bed at -0.35 m). The grove stands
  on the river meadow south-east of the yard (296, 298), the bog at (400, 168) in a hollow (pools to -0.6 m), the fort
  at (110, 110), 27 m, its ramp from the south-east. The village yard at 8 m, its houses round it facing it.
* Surfaces `field`, `forest`, `moss`: `SurfaceKind`, minimap tones, `tools/textures/terrain.py`,
  `tools/audio/footsteps.py`, render.py's colours.
* Doors: elder, tavern, smith, house_1..3, herb_woman, granary. Rats: three groups at the granary and barns, two
  giant ones.
* `bin/game` starts in Pagirys (`main.cpp`'s default map; the scenario default too).
* About 1000 trees: models behind the eye's plane are not drawn (`BEHIND_MARGIN`, `DrawScene`). Under software GL
  (the scenarios) a frame is about 5 times test-region's; on a GPU it should not matter: check the frame rate in play.
* Tests: unit (the kinds, Pagirys loads), scenarios `village-map*.txt` (the start; the elder's door opens the building
  screen: the scenarios have no message field, so the screen, not the hint, is checked; shots of the grove, bog, fort
  gate, granary, pier).

## Play-test

* `bin/game`, create or accept a party: the party stands at the village's south entrance.
* Walk the yard: houses, well, smithy, tavern; F at a door opens its building screen.
* Walk to the fields and granary (rats standing), the sacred grove, the lake shore and pier.
* Follow the forest track to the bog (wading in its pools), and the road up to the hill fort's gate.
