# The bat cave near the first village

Status: draft 2026-12-13, size M, needs first: [village-map](village-map.feature.draft.opus.md).

## Idea

The first map's small indoor map ([design.md](../design.md#first-map)): a cave whose mouth is the rock outcrop at the
hill fort's foot in the village region (Pagirys) (plan village-map). The bats of the village quests live here.

## Plan

* `content/maps/<cave>/indoor.map` (plan map-indoor's format): a mouth passage, two or three rough chambers at
  different floor heights, a low crawl or a ledge to make it more than a corridor, a dead end with a chest spot for
  the quest's reward (the chest: later). Small: walked through in two or three minutes.
* Rock textures for walls, floor and ceiling (textures.tsv; new ones if dungeon-crawl's stone looks built, not
  natural). Dim: one or two light spots (daylight at the mouth, a glowing fungus or a torch an earlier visitor left).
* Bats placed: `bat` in the first chambers, `bat_giant` deeper.
* The link: `door X Z map <cave> entrance mouth` at the outcrop in the region, the cave's `exit` back to it.
* `bin/mapcheck` without error or warning on both maps.
* Tests: a scenario through the region's door into the cave and back out.

## Play-test

* `bin/game --map content/maps/pagirys --at X Z` (the outcrop): F enters the cave.
* Walk the chambers (bats standing), find the way back out to the hill fort's foot.
