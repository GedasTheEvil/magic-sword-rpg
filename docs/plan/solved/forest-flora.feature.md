# Forest and bog decor models: old oak, birch, spruce, reeds, dead tree

Status: solved 2026-12-13 (play-tested by the user). Was: implemented 2026-12-13, waiting for the user's play-test. Was: draft 2026-12-13, size M, needs nothing first.

## Idea

The trees and plants of Pagirys's forest, grove and bog (plan [village-map](../village-map.feature.draft.opus.md) places
them), next to today's `tree_oak` and `tree_pine`: a Baltic mixed forest of pine, spruce, birch and oak.

## Plan

* Models in Blender 5 Python scripts ([modeling.md](../../modeling.md), `tools/blender/models/`, as `tree_oak` and
  `tree_pine` were made), textures and normal maps, decor.tsv rows with boxes (a tree: its trunk only):
  * `tree_oak_old`: the sacred grove's oak, much bigger and older than `tree_oak`, a wide gnarled trunk.
  * `tree_birch`: white bark, light crown; `tree_spruce`: dark, conical, low branches.
  * `tree_linden` for the village (foraging's linden blossom).
  * `tree_dead`: a bare grey trunk for the bog; `reeds`: a clump for the bog pools and the lake shore (no box).
  * A bush or two for the forest's floor (no box or a low one).
* Varied without many models: a decor row per variant only if a texture or size differs (the size the model's, the
  map's `yaw` turns them).
* Tests: the table checks pass; `shot`s of each in the test region.

## Done

* `tools/blender/models/flora.py` builds them all (`trees.py`'s helpers): `tree_oak_old` (~14 m, crown ~15 m, a 2.4 m
  gnarled trunk, five crooked limbs), `tree_birch`, `tree_spruce` (tiers down to 0.6 m), `tree_linden`, `tree_dead`
  (broken top), `reeds` (blades and cattails), `bush_hazel` and `fern` (the forest floor).
* decor.tsv rows, boxes: trunks; the spruce its low boughs' middle (1.6 m), the hazel its stems, low (0.9 m, jumped
  over); reeds and fern none. One row per model, no variants: the map's yaw varies them.
* No normal maps: the engine draws models without them (terrain and indoor walls only); left out.
* Placed in the test region: a grove south of the road east of the start, reeds and the dead tree on the lake's west
  shore. Scenarios `forest-flora.txt` (shots), `forest-flora-oak.txt` (the trunk blocks), `forest-flora-reeds.txt`
  (the reeds don't).

## Play-test

* `bin/game --play tests/play/forest-flora.txt`: the grove ahead (south): birches, the old oak, the linden, spruces
  east, ferns and hazel bushes under them. Do they look like a Baltic forest?
* Walk into the old oak's or a birch's trunk: blocked, the party slides round; through a fern: no stop.
* South-east to the lake's west shore: a dead grey tree and reed clumps; walk through the reeds.
