# Cartography: the world map only for a party that can read maps

Status: draft 2026-12-14, size M, needs first: [knowledge](knowledge.feature.draft.opus.md).

## Idea

From the user (2026-12-14): the main (world) map is available only with the cartography knowledge, bought for gold
like the others (plan knowledge), no skill points.

## Plan

* A world map screen (key M; a button on the bar if there is room): the regions known so far (one now: Pagirys),
  their links, the party's place; a full screen as plan
  [full-screen-screens](full-screen-screens.feature.draft.opus.md) makes them.
* Without cartography in the party (`knows(party, cartography)`): the key gives "No one can read a map." on the message line, no
  screen. The minimap and compass stay for everyone (the party's own sense of the place, not a map).
* The picture: a painted-parchment look rendered from the regions' heights and surfaces (`tools/map/render.py` as
  a start), implementer's choice; MM's world map is the model for how it works, not for how it looks.
* Teacher: a cartographer is a rare person (a trader, a monk); first placed in Laumkiemis for the test.
* Unit tests: the key's gate, the party's mark on the map.

## Play-test

* `bin/game --play tests/play/cartography.txt`: press M: refused. Learn cartography, press M: the world map with
  Pagirys and the party's mark.
