# Water Walk: the party walks over deep water

Status: solved 2026-12-26 (play-tested by the user). Was: implemented 2026-12-26, waiting for the user's play-test. Was: draft 2026-12-24, size M, needs [magic-expert](../magic-expert.feature.md) first.

## Idea

Decided by the user (2026-12-15): Water Walk (water, expert): the party walks over deep water. Split from
[magic-expert](../magic-expert.feature.md): it changes the movement, not only a table. May be implemented without
the user (2026-12-23: "drafts AND the implementation").

## Plan

* `water_walk`, water, expert, 5 mana, recovery 2, target party, effect `water_walk`, length by rank (expert, master,
  grandmaster) 0:10 0:60 0:60 game minutes a level. A party buff, its icon and minutes as Far Sight's.
* `OutdoorGround::footing` (`src/world/movement.cpp`, the `WADE_DEPTH` refusal): with the buff the floor over water
  deeper than the party wades is the water's surface. Shallower water is waded as before. A flag of the party's ground
  alone: monsters and the map checker's walk keep the shore. Indoor water is never deeper than wading: nothing changes.
* The surface sounds as wading (`treadOutdoors`). A jump lands on it.
* **It ends over deep water**: the game keeps the last place the party stood on real ground of this map (each frame, saved
  with a new tag; an old save: none). At the end the party is washed back there: a short fade, "The water carries the
  party back to the shore", 10 % of each one's maximum health lost, never below 1. One game minute before the end the
  message line warns "Water Walk is ending". MM drowns the party; ours only loses the way.
* A coach, a journey or a map change over water is as from the shore. Falling into deep water without the buff
  works as today.
* Monsters: those hunting stop at the shore, may shoot; the party may shoot back. Q and spells work over water.
* Look at what the spell opens: walk the lakes and the rivers of all five regions with it (screenshots). Every place it
  makes reachable must have a way back without it, or be a bare edge; a spot that would trap a party gets decor. No new
  place is built here; a rewarding island is a later idea.
* Book, stone, scroll and stick as plan magic-expert's rules; sold by Rusnė (K, stone and book) and Ambrosius (R, book).
* design.md Movement, Water.

## Unit tests

`tests/unit/movement_test.cpp`: deep water blocks without, carries with the buff at the surface's height; wading
unchanged; the checker's body never has it. `save_game_test`: the shore place round trip, an old save.
`world_update_test`: the end over water puts the party back and takes the tenth, on land nothing.

## As built

The agent's choices, open to change:

* With the spell the party stands on the water, 0.15 m under its surface, from where it is that deep, not only where it is
  too deep to wade: else a step of a metre would stop it between the bed and the surface.
* The warning comes 10 game minutes before the end, not 1 (one game minute is a second of play), and only over deep water.
* The shore kept is the ground last walked on; washed back also when the spell ends at the foot of a bank too steep to
  climb (Kernavė's river has such places), not when it ends in shallows with a way out.
* The spell opens no new land: a walk over all five regions (Medvėgalis has no deep water) with and without it found no
  island and no dry ground without a way back; no decor was needed.
* A landing on the water from 6 m or more hurts as on the ground.
* Book 200 gold, stone 170, scroll 65, stick 55. Sold also by Skaistė (R): the scroll and the stick.

## Play-test

* `tests/play/water-walk.txt`: the landing at Belozersk's white lake, Eglė an expert of water knowing it.
* `bin/game --play tests/play/water-walk.txt`: Z, walk out over the lake (a warning 10 seconds before the end); wait until it ends:
  the party is back on the shore, a tenth of the health lost.
* Save (F5) and load (F9) out on the lake: still on the water.
