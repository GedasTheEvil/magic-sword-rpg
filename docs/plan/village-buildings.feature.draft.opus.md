# Village building models: log houses, smithy, tavern, granary, barn, well, altar, pier, palisade

Status: draft 2026-12-13, size L, needs nothing first.

## Idea

The buildings and man-made decor of Laumkiemis and the hill fort (plan [village-map](village-map.feature.draft.opus.md)
places them). Buildings MM's way (the user, 2026-12-13): solid exteriors, the door opens a building screen, no
interiors. Old Baltic wooden building: horizontal logs with saddle-notched corners, shingle or thatch roofs, carved
gable ends (horse heads, žirgeliai).

## Plan

* Models in Blender 5 Python scripts ([modeling.md](../modeling.md), `tools/blender/models/`), in real metres, with
  textures and normal maps (design.md Art: no toon look), each a decor.tsv row with its collision box:
  * `log_house` in two or three sizes or textures (dwellings), `log_house_elder` larger, with a porch.
  * `smithy`: open front, a forge with its fire (`fire`, `fire_at`), an anvil.
  * `tavern`: the karčema, a long house with a wide door.
  * `granary`: the klėtis, raised on stones, a gallery along its front.
  * `barn`: large, plank doors.
  * `well_sweep`: the svirtis, a sweep well (a post and a long pole).
  * `altar`: the aukuras, a stone mound with a fire on top.
  * `pier`: planks on posts, a few metres long, walkable (its box a step's height).
  * `palisade` (a straight stretch of pointed stakes) and `palisade_gate` (open gate between two towers or posts).
  * `haystack`.
* Every building's door on its front (+z in the model's frame, or a decor.tsv field if doors need an offset), so the
  map's `door` line sits at a known spot.
* Glossary rows: klėtis, aukuras, svirtis, karčema (the words docs and decor names use).
* Tests: the table checks pass; a test scene (a region spot or `tools/model_viewer`) with `shot`s of each model.

## Play-test

* `bin/game --map content/maps/test-region --at X Z` (a row of the new buildings placed for the test): walk round
  them, they block the party; the pier carries it; the fires of smithy and altar burn.
