# Village building models: log houses, smithy, tavern, granary, barn, well, altar, pier, palisade

Status: solved 2026-12-13 (play-tested by the user). Was: implemented 2026-12-13, waiting for the user's play-test. Was: draft 2026-12-13, size L, needs nothing first.

## Idea

The buildings and man-made decor of Laumkiemis and the hill fort (plan [village-map](../village-map.feature.draft.opus.md)
places them). Buildings MM's way (the user, 2026-12-13): solid exteriors, the door opens a building screen, no
interiors. Old Baltic wooden building: horizontal logs with saddle-notched corners, shingle or thatch roofs, carved
gable ends (horse heads, žirgeliai).

## Plan

* Models in Blender 5 Python scripts ([modeling.md](../../modeling.md), `tools/blender/models/`), in real metres, with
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

## Done

* `tools/blender/models/village.py` builds them all (fourteen models), in metres, as `field.py`: log walls of round
  logs with crossing ends (saddle-notched corners), the side walls carried up as log gables, doors and windows cut
  from the logs and framed (plank doors with braces, dark panes, pale frames, open shutters), sill stones; gable roofs
  of thatch (thick, bumpy, a round ridge) or silver-grey shingles, the wind boards crossing above the ridge in carved
  horse heads (žirgeliai).
  * `log_house` (6 x 4.5 m, thatch), `log_house_small` (4.6 x 3.8, thatch), `log_house_shingle` (7 x 5, shingles);
    `log_house_elder` (9 x 6, shingles, a gabled porch on posts, its floor a step up).
  * `smithy`: no front wall, a beam on posts; a stone forge with embers and its fire (`brazier`), bellows, an anvil on
    a stump, a water tub. The party walks in under the roof (boxes: the three walls, forge, bellows, anvil, tub).
  * `tavern` (12 x 6.5, a double door, benches), `granary` (on stones, the gallery under the long front eave),
    `barn` (upright planks on a post frame, plank gables, steep thatch, a double door with Z braces).
  * `well_sweep`, `altar` (its fire `brazier`; box 1.6 m high: not jumped onto into the fire), `pier` (8 m out of its
    front, the origin its shore end, the deck 0.35 m up: a step), `palisade` (6 m), `palisade_gate` (two log towers,
    a beam walk with a stake parapet, the leaves open inwards; 8.8 m wide), `haystack`.
* Doors: no decor.tsv field needed: every building faces +z, its door at X 0 on the front face of its first box
  (decor.tsv's header says so).
* Engine: the `box` column takes several boxes split by `;` (`BoxColumn::boxes`, `readBox`; the game's
  `addObstacle`, `bin/mapcheck`, `tools/map/render.py --boxes`), for the smithy's open front, the gate's free way, the
  porch and bench steps. Unit tests: the column (`collision_test.cpp`), render.py's `box_of` (`render_test.py`).
* No normal maps: the engine draws models without them (as plan forest-flora).
* Glossary rows: village building, klėtis, karčema, svirtis, aukuras, prieangis, žirgeliai.
* Test region: a street east of the lake (its ground flattened to 2.2 m with `terrain.py`), the houses, granary and
  barn on its north side, well, altar, haystack and the gate between two palisades on its south side; the pier on the
  lake's east shore; the smithy on the `smithy_test` door (its ground flattened). Scenarios `village-buildings*.txt`:
  shots, a house wall blocks, the smithy entered and its door used, the pier walked, the gate passed, the porch and
  the granary's gallery.

## Play-test

* `bin/game --play tests/play/village-buildings.txt`: the street; houses ahead (north), well, altar, haystack and the
  gate behind. Do they look like an old Baltic village (logs, thatch, shingles, the horse heads)?
* Walk into a house wall: blocked. Step up onto the elder's porch; walk through the gate between its towers.
* The altar's fire burns. South-west to the lake's east shore: walk out along the pier.
* West along the road to the smithy (by the lake's north shore): walk in under its roof, the forge's fire burns; F at
  its front opens its building screen.
