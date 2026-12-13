# Forest and bog decor models: old oak, birch, spruce, reeds, dead tree

Status: draft 2026-12-13, size M, needs nothing first.

## Idea

The trees and plants of Pagirys's forest, grove and bog (plan [village-map](village-map.feature.draft.opus.md) places
them), next to today's `tree_oak` and `tree_pine`: a Baltic mixed forest of pine, spruce, birch and oak.

## Plan

* Models in Blender 5 Python scripts ([modeling.md](../modeling.md), `tools/blender/models/`, as `tree_oak` and
  `tree_pine` were made), textures and normal maps, decor.tsv rows with boxes (a tree: its trunk only):
  * `tree_oak_old`: the sacred grove's oak, much bigger and older than `tree_oak`, a wide gnarled trunk.
  * `tree_birch`: white bark, light crown; `tree_spruce`: dark, conical, low branches.
  * `tree_linden` for the village (foraging's linden blossom).
  * `tree_dead`: a bare grey trunk for the bog; `reeds`: a clump for the bog pools and the lake shore (no box).
  * A bush or two for the forest's floor (no box or a low one).
* Varied without many models: a decor row per variant only if a texture or size differs (the size the model's, the
  map's `yaw` turns them).
* Tests: the table checks pass; `shot`s of each in the test region.

## Play-test

* `bin/game --map content/maps/test-region --at X Z` (the new trees placed for the test): walk among them; the trunks
  block, the reeds don't.
