# The first region: a village at a forest edge

Status: draft 2026-12-13, size L, needs nothing first.

## Idea

The first playable region ([design.md](../design.md#first-map), [game-lore.md](../game-lore.md#the-first-village-proposal)):
a small village at a forest's edge, where the new game starts. This plan builds the map only: terrain, buildings,
decor, doors, the rats standing. What happens in it comes in drafts that need this one: [bat-cave](bat-cave.feature.draft.opus.md),
[foraging](foraging.feature.draft.opus.md), [village-npcs](village-npcs.feature.draft.opus.md),
[village-shops](village-shops.feature.draft.opus.md), [village-quests](village-quests.feature.draft.opus.md) (also
needs [monster-combat](monster-combat.feature.draft.opus.md)).

The user, 2026-12-13: buildings MM's way (solid exteriors, the door opens a building screen, no walk-in interiors);
around the village a lake or river, fields and barns, a hill fort, a sacred grove, and a larger forest with a small bog
inside.

## Names (proposal)

Invented, Lithuanian in sound; the user picks before the region's directory is made (else the first of each). Check
that none is a real village's name.

| What | Proposals |
|---|---|
| Region (directory `content/maps/<slug>/`) | Vilkagiris ("wolf forest"; the wolves come later), Pagirė ("by the forest"), Šilagalis ("pine wood's end") |
| Village | Uogynė ("berry patch"), Kelmynė ("stump clearing"), Grybiškė ("mushroom place") |
| Lake | Laumežeris (the laumės' lake), Juodupis (if it is a river: "black river") |
| Bog | Raganų raistas ("the witches' bog") |
| Hill fort | Ąžuolkalnis ("oak hill") |

## Plan

* **Layout** (a proposal; x east, z south, 512 m square; the user reviews the top-down render before the models):
  * Village on flat ground (`--flat`) around (230, 280), r about 45 m: log houses round an open yard, a well in the
    middle, fences, on the lake's north-east shore. A small pier into the lake.
  * Lake south-west of the village, around (170, 390), r about 60 m; a river from the north edge (x about 300) down
    past the village into it.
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
* **Models** (Blender 5, [modeling.md](../modeling.md); decor.tsv rows with boxes): `log_house` (saddle-notched logs,
  shingle roof) in two or three sizes or textures, the elder's house larger; `smithy` (open front, forge with a
  fire); `tavern` (karčema, a long house); `granary` (klėtis, raised on stones, gallery); `barn`; `well_sweep` (the
  svirtis, a sweep well); `altar` (stone mound, fire); `tree_oak_old`, `tree_birch`, `tree_spruce`; `reeds`,
  `tree_dead`; `pier`; `palisade`, `palisade_gate`; `haystack`. Houses face the yard, their door on the front.
* **Doors**: `door X Z screen ID` at each building's door: `elder`, `herb_woman`, `smith`, `tavern`, `granary`, and
  a few dwellings (`house_<n>`). They open today's "Nobody answers the door yet" screen until village-npcs.
* **Monsters**: rats round the granary and barns (`rat`, a few `rat_giant`), none elsewhere; bats: plan bat-cave.
* **The new game starts here**: `bin/game` without `--map` loads this region (`main.cpp`'s default and its `--help`
  line); party creation leads into it. `test-region`, `test-north`, `test-dungeon` stay for tests and scenarios.
* **Checks**: `bin/mapcheck` without error or warning; the decor rows pass the table checks; Where is X row for the
  region; glossary rows for the new terms (klėtis, aukuras, svirtis) if used in code or docs.
* **Tests**: a scenario walking from `start` into the yard to the elder's door (`expect` the door hint), and `shot`s
  of the yard, the grove, the bog and the hill fort's gate for the user.

## Play-test

* `bin/game`, create or accept a party: the party stands at the village's south entrance.
* Walk the yard: houses, well, smithy, tavern; F at a door opens its building screen.
* Walk to the fields and granary (rats standing), the sacred grove, the lake shore and pier.
* Follow the forest track to the bog (wading in its pools), and the road up to the hill fort's gate.
