# Laumkiemis's training tent in the hill fort

Status: draft 2026-12-28, size M, needs nothing first.

## Idea

The user, 2026-12-28: Laumkiemis gets a separate building for training, perhaps a tent in the fort on the hill.

Today Gedgaudas, the old warrior, trains levels up to 10 in the elder's house (plan
[training-hall](solved/training-hall.feature.md)). He moves to a tent of his own inside the palisade of Ąžuolkalnis. It suits the
place: the guards are there already, with their small tent and the archery target
([fort-guards](solved/fort-guards.feature.md)). Prices, the cap of 10 and the rules stay.

## Decisions (the agent's, open to change)

* **A tent, not a log house**: a bigger one than the guards', which nobody can enter.
* **The place**: the south-west of the fort's flat top, about 103.5 119, its front to the middle (north-east). Clear of the
  gate and Skomantas' path (112,112 to 118.5,122.5), and of Vykintas' line of flight (106,109 to 95.6,108).
* **It counts as a training hall like Hartwig's**, so as a shop (the user on the drill hall): levels only, no rank of a skill.
  Expert dagger therefore goes to somebody else in the elder's house (plan
  [rank-teachers-at-home](rank-teachers-at-home.feature.draft.opus.md), changed so; either plan can come first). No new skills taught here
  either.
* **The way is longer**: about 200 m from the well, up the ramp road. Worth it for a reason to climb the hill; the fire proving
  grounds and the bat cave lie at its foot.
* Vaidotas stays alone in the elder's house until rank-teachers-at-home.

## Plan

* **Model** `training_tent` in `tools/blender/models/village.py`, beside `guard_tent` and in its style: undyed linen on poles, about 6 m
  wide, 5 m deep, 3 m high, one front flap tied back over a dark inside, ropes and pegs, a red woven band along the edge. A collision
  box round the cloth. `decor.tsv` row, group `village`.
* **The inside**: a picture `media/textures/interiors/training_tent.png` (`tools/interiors.py`, a scene in the `interior_*.py`
  files): linen walls with the light coming through, a trodden earth floor, a straw man, wooden swords and round shields on a rack, a
  bench, a fur bed. Not the drill hall's picture: that one is a Germanic house.
* **Map** (`content/maps/regions/pagirys/region.map`): the decor line, `door X Z screen training_tent` at the open flap; the ground under it
  trodden earth (`terrain.py paint`). A practice post or two and spears by the tent, from the decor there is. The way from the
  gate to the flap stays free, and so does Skomantas' path.
* **Tables**: `buildings.tsv` `training_tent`, "The training tent"; `npcs.tsv`: Gedgaudas' `building`, and his info ("in the elder's
  yard" becomes the fort).
* **Talk**: Gedgaudas' greeting and "Training" topic speak of the fort, the ramp ("whoever comes up out of breath has had the first
  lesson"). The elder gets a line that says where his brother trains, so a party that looks for him in the house finds him;
  Vykintas' "Now it is a tent, a straw target and me" and Skomantas' talk count him in.
* **Tests**: `training_test.cpp` (Gedgaudas in the elder's house) and the scenarios that go to him there (`training-hall`,
  `talk-tile-icons`, `talk-tiles-fit`, all solved: the release run plays them) go to the tent. A scenario: walk from the gate to the tent and in; a
  shot of the tent and one of the inside. `bin/mapcheck` clean. Skomantas still walks his round without getting stuck.
* **Docs**: design.md (Levels at a training hall, the hill fort's guards), game-lore.md (The first village), glossary (training
  hall, Ąžuolkalnis), testing.md, where-is-x.md.
* Saves: nothing; no save keeps a person's building.

## Play-test

* `tests/play/training-tent.txt`: before the fort's gate, Darius with experience for two levels, 1000 gold. The tent stands left of
  the gate's way in; the flap opens Gedgaudas' screen; train to level 3 for 150 gold in all.
* The elder's house: Gedgaudas is not there, the elder says where he is.
* Does the tent look right beside the guards' small one, and is the walk up not too long?
