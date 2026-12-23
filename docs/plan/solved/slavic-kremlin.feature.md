# The wooden kremlin: rampart, log wall, towers, terem, onion-domed church

Status: solved 2026-12-23 (play-tested by the user). Was: implemented 2026-12-23, waiting for the user's play-test. Was: draft 2026-12-20, size M, needs nothing first.

## Idea

Split from [slavic-town](../slavic-town.feature.draft.opus.md) (2026-12-20): Belozersk's fortress and its buildings.

## Plan

* Models (Blender 5, docs/modeling.md; decor rows with boxes and doors), placed by `tools/map/decor.py` (a set):
  an earth rampart with a log wall, towers and a gate tower; the prince's terem (hall); an onion-domed wooden
  church.

## Built

* `tools/blender/models/kremlin.py` (on `village.py`'s parts): `kremlin_wall` (a stretch of 6.4 m: turfed rampart, log crib wall, roofed
  gallery), `kremlin_tower` (eight-sided, on a round mound that takes two walls at any angle), `kremlin_gate` (in place
  of one stretch), `kremlin_terem`, `kremlin_church`; rows with boxes in `decor.tsv`.
* The set `tools/map/sets/slavic_kremlin.tsv`: 44.8 x 38.4 m, one gate, six towers, the terem, the church, an izba, a
  granary, a well. It wants level ground 32 m round its middle.
* It stands assembled on a test map of its own, `test-kremlin`. Its doors, from the set's middle at turn 0 (terem: x 0, z -4.25; church: x 12.8, z 8.95),
  get their `door` lines with their screens: plans slavic-town, slavic-prince.

## Play-test

* `bin/game --play tests/play/slavic-kremlin.txt`: the road before the gate: rampart, log wall, towers under tent roofs, an
  icon over the gate.
* Along the foot of the bank and round a corner: no gaps between the pieces, no way up the bank.
* Through the gate: the terem in front (up its porch to the door), the onion-domed church on the right.
* Both read as Slavic, unlike the duke's castle in Kernavė.
