# Cartography: the map screen only for a party that can read maps

Status: solved 2026-12-18 (play-tested by the user). Was: implemented 2026-12-18, waiting for the user's play-test. Was: draft 2026-12-14, size M, needs first: [knowledge](knowledge.feature.md).

## Idea

From the user (2026-12-14): the main (world) map is available only with the cartography knowledge, bought for gold
like the others (plan knowledge), no skill points.

## Plan

* A world map screen (key M; a button on the bar if there is room): the regions known so far (one now: Pagirys),
  their links, the party's place; a full screen as plan
  [full-screen-screens](full-screen-screens.feature.md) makes them.
* Without cartography in the party (`knows(party, cartography)`): the key gives "No one can read a map." on the message line, no
  screen. The minimap and compass stay for everyone (the party's own sense of the place, not a map).
* The picture: a painted-parchment look rendered from the regions' heights and surfaces (`tools/map/render.py` as
  a start), implementer's choice; MM's world map is the model for how it works, not for how it looks.
* Teacher: a cartographer is a rare person (a trader, a monk); first placed in Laumkiemis for the test.
* Unit tests: the key's gate, the party's mark on the map.

## Done

* M opens the map screen of plan [map-screen](../map-screen.feature.md): the area the party is in, only what it has seen.
  Without cartography: "No one can read a map" on the message line.
* No world map (the user, 2026-12-18): a first one (the regions visited, placed by their edges, the party's mark) was
  built and taken out before the play-test; the world map will be different, not limited to a single area: plan
  [world-map](../world-map.feature.draft.opus.md).
* The teacher: Eitvilas the hunter, in the tavern of Laumkiemis (already from plan knowledge).
* Unit tests: tests/unit/map_screen_test.cpp (the gate).

## Play-test

* `bin/game --play tests/play/cartography.txt` (before the tavern, no one reads maps, 600 gold): press M: "No one can
  read a map", no screen.
* Enter the tavern, talk to Eitvilas, Learn Cartography; out, press M: the map of Pagirys, what the party has seen.
  M, Escape or Close closes it.
