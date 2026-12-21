# The duke's castle: a timber castle on Kernavė's highest hill fort

Status: solved 2026-12-21 (play-tested by the user). Was: implemented 2026-12-21, waiting for the user's play-test. Was: draft 2026-12-20, size M, needs [kernave-city](kernave-city.feature.md) first.

## Idea

Split from [kernave-duke](../kernave-duke.feature.md) (2026-12-20). The user, 2026-12-20: the duke lives in a
castle, not a huge one. After the real Kernavė (the user, 2026-12-19): a timber castle in a palisade on the highest
of the hill forts, a ramp road up.

## Plan

* Models (Blender 5, docs/modeling.md; decor rows with boxes and doors), placed by `tools/map/decor.py` (a set): a
  palisade ring with a gate tower over the ramp, two or three corner towers of logs, the hall (a long log hall,
  the biggest building in Kernavė, its door to the hall's screen of plan kernave-duke), a smaller house or two
  inside. Not huge: a duke's seat, smaller than the Order's brick castle (plan order-castle).
* Placed on the highest hill fort kernave-city shaped, at the top of its ramp. `bin/mapcheck` clean.

## Done

* Models (village.py, built and checked in Blender 5): `castle_gate` (two log piers either side of a 3 m way, an
  upper storey of logs across them, the leaves open inwards), `castle_tower` (logs 3.6 m square, 6.4 m high, a square
  shingled roof), `duke_hall` (16 x 8 m, the biggest building in Kernavė, a porch over its double door: the elder's
  porch, now the `porch` helper; two smoke louvres; the duke's sign, a red shield with two white spears). decor.tsv
  rows with boxes; the files in the `buildings` group.
* The set `tools/map/sets/duke_castle.tsv`: a palisade ring 14 m round (16 stretches facing out), the gate tower
  south, three corner towers, the hall facing the gate, the steward's house (`log_house_small`), a granary, a sweep
  well, a cart and barrels. Placed by decor.py at 218,220, turned 45 degrees: the gate over the ramp's top.
  `bin/mapcheck` clean.
* Scenarios: `duke-castle` (from the square), `-ramp`, `-gate`, `-yard` (shots), `-walk` (through the gate to the
  hall's door).

## Play-test

`bin/game --play tests/play/duke-castle.txt`

* From Kernavė's market square: the castle on the duke's hill (north-west), the ramp on its south-east side.
* Up the ramp, through the gate tower's passage: the palisade ring, three corner towers, the hall facing the gate.
* The hall's porch and door (its screen: plan kernave-duke).
