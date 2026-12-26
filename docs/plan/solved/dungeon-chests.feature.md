# Chests in the dungeons

Status: solved 2026-12-26 (play-tested by the user). Was: implemented 2026-12-24, waiting for the user's play-test. Was: draft 2026-12-24, size M, needs nothing first.

## Idea

The three dungeons hold nothing to find but what corpses carry and the Proof of fire; both caves' maps and design.md say "the chest: later".
Traps and the skills perception and disarm traps need them first (plan
[traps-secret-doors](traps-secret-doors.feature.md)). May be implemented without the user (2026-12-23: "drafts
AND the implementation"). After MM: a chest holds rolled treasure of a level, once.

## Plan

* **The line**, indoor and region maps: `chest ID X Y Z [yaw DEG] level 1-6 [gold DICE] [items N] [holds ITEM...] [key
  ITEM]` (a region's without Y, on the ground). Read in `src/world/map_lines.*`; `struct PlacedChest`.
* Two decor rows, `chest_shut` and `chest_open`, from `media/models/items/containers/treasure_chest.md3`: look at it
  first; if its lid is one with the box, a new model with a lid of its own in Blender 5 (docs/modeling.md): dark oak,
  iron bands, no foreign ornament. It blocks as a box.
* **Opening**: Space, F or a click within 2 m, in view; the hint "Chest: Space to open". The first time its content is
  rolled (`rollLoot`'s kinds, split into a function by level alone, always an item): gold into the purse (default
  LEVEL d20 x 5; hired help takes its share), then the items into the selected one's pack, else the next with room, as a
  corpse's (`FightState::loot`). What finds no room stays, "No room for the Mail hauberk"; opened again it tries again.
  No new screen. The message line names what was taken.
* `key`: some member must carry it, as a mover's; else "Locked: it takes the ...".
* **Saved**: `MapState::chests`, by id: opened, the items left (`itemKey`); a new tag, none in an old save (all shut).
* The seed: the save's random stream, rolled at the opening, not before: reloading may change it, as a corpse's.
* The map checker: a chest inside a sector or on dry ground, reachable within 2 m, ids unique, its items known.
* `tools/map/render.py` draws them; the map screen shows nothing.
* **Placed** (coordinates to be checked against the walls; yaw into the room):

| Map | Where | Level | Items |
|---|---|---|---|
| bat-cave | the nook's far wall, 38.5 -1.7 25.5 | 1 | 1, gold 6d10 |
| bog-cave | the dry nook west, 4.5 -2 24.5 | 2 | 1 |
| bog-cave | the peat bank, 51 -2.2 64 | 3 | 2, holds potion_healing |
| fire-proving-grounds | the nook east, 65.5 -2 38 | 3 | 2, holds potion_resist_fire |
| fire-proving-grounds | the hall of the bowls, 5.5 -3 16 | 2 | 1 |

* The files' comments, design.md Maps and Monsters ("chests: later").

## As built (the agent's choices, open to change)

* The line: `chest ID X Y Z level N [yaw DEG] [gold DICE] [items N] [key ITEM] [holds ITEM...]`: the level a fixed word,
  `holds` last.
* The old model has painted ankhs: a new one (`tools/blender/models/chests.py`), dark oak and iron, 0.96 m wide, shut and open.
* Rolled on the fight's stream, as a corpse's. The hint of one that still holds something: "Chest: Space to take what is
  left in it"; an empty one is passed over by Space, a click says "The chest is empty".
* The use key's order: a corpse, a person, a door, a chest, a plant, a mover.
* Saved as `chest ID` and a `chest-item ID ITEM` for each thing left. The sound: a corpse's coins (no creak of a lid yet).
* A few places moved by half a metre so that the lid laid back stays clear of the wall.
* Scenario field `chests`: the ones on the map never opened.

## Unit tests

`tests/unit/chests_test.cpp`: the line and its errors; a level's items lie in its level or the one below; opened once; no
room leaves it; the key; save round trip and an old save; every shipped chest reachable. A scenario opens one and saves.

## Play-test

* `tests/play/dungeon-chests.txt`: the bat cave's step before the nook.
* Open the chest: gold and a thing in the pack, the lid is up. Leave the cave and come back: still open, empty.
