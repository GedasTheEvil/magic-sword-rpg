# Cartography: the world map only for a party that can read maps

Status: implemented 2026-12-18, waiting for the user's play-test. Was: draft 2026-12-14, size M, needs first: [knowledge](solved/knowledge.feature.md).

## Idea

From the user (2026-12-14): the main (world) map is available only with the cartography knowledge, bought for gold
like the others (plan knowledge), no skill points.

## Plan

* A world map screen (key M; a button on the bar if there is room): the regions known so far (one now: Pagirys),
  their links, the party's place; a full screen as plan
  [full-screen-screens](solved/full-screen-screens.feature.md) makes them.
* Without cartography in the party (`knows(party, cartography)`): the key gives "No one can read a map." on the message line, no
  screen. The minimap and compass stay for everyone (the party's own sense of the place, not a map).
* The picture: a painted-parchment look rendered from the regions' heights and surfaces (`tools/map/render.py` as
  a start), implementer's choice; MM's world map is the model for how it works, not for how it looks.
* Teacher: a cartographer is a rare person (a trader, a monk); first placed in Laumkiemis for the test.
* Unit tests: the key's gate, the party's mark on the map.

## Done

* M opens the map screen (plan [map-screen](map-screen.feature.md) put the area page first, as planned
  there); its World map tile turns to the world page: the regions visited (`MapMemory::regions`, each a 64 x 64
  picture of its tones, painted parchment), placed by their edges (`worldPlaces`), named, the party's arrow at its last
  place outdoors (also while indoors). Without cartography: "No one can read a map" on the message line.
* The teacher: Eitvilas the hunter, in the tavern of Laumkiemis (already from plan knowledge).
* Unit tests: tests/unit/map_screen_test.cpp (the gate, the world places, the mark).

## Play-test

* `bin/game --play tests/play/cartography.txt` (before the tavern, no one reads maps, 600 gold): press M: "No one can
  read a map", no screen.
* Enter the tavern, talk to Eitvilas, Learn Cartography; out, press M, then the World map tile: Pagirys with the
  party's arrow where it stands. Area map turns back, M or Escape closes.
