# The water proving grounds: an island in the White Lake, the Proof of water

Status: draft 2026-12-28, size L, needs [proofs-giver](solved/proofs-giver.feature.md) first.

## Idea

The user, 2026-12-28: the Proof of water's dungeon. Its entrance is on a small island in a lake. The proof of water is only
to get there: Water Walk, from a scroll. Its enemies are something aquatic (frogs, fish monsters, drowned or lizards, the
agent's pick).

Picked: **giant frogs and toads**. The drowned already fill the bog cave, a lizard says nothing about water, and a fish needs
deep water to fight in (indoor water is only wading deep). A frog hops, sits in shallow water and shoots its tongue: a new
way to fight.

The second of the Sorcerer's four dungeons (plan [sorcerer-proofs](quests.sorcerer-proofs.feature.draft.opus.md); Belozersk is the
user's choice of 2026-12-20). Pattern: plan [fire-proving-grounds](solved/fire-proving-grounds.feature.md).

## The island

* Region `belozersk`, the White Lake: it has no island. Raise one with `tools/map/terrain.py` at about 100, 176, where
  the lake is 4 m deep: 16 to 20 m across, at most 2 m high, grass and rock, some reeds and a tree or two.
* The shore is about 70 m away on every side. Deeper than 1 m (`WADE_DEPTH`) all round it: no wading, no jump, no boat across.
* The scroll casts at level 5: 50 game minutes, 50 seconds of play; 70 m is 18 s at a walk. Enough, no race.
* The door: a stone door in a low mound, facing east to the town, seen from the landing's side of the lake. Two old posts with
  water signs beside it, as the keepers' posts at the fire grounds.

## The way back

Water Walk ends inside the dungeon, and the water washes the party back to the ground it last walked on
([water-walk](solved/water-walk.feature.md)): that is the island. Without a second scroll the party would be stuck there. So:

* A second exit from the dungeon's first hall: a passage under the lake bed to a door on the mainland (the lake's west or
  north shore, agent's choice). `exit SECTOR EDGE map belozersk ENTRANCE` and a second region `door` do it already.
* It is shut by a stone door that only a switch in the first hall opens. From the shore the party gets into a shut end and out
  again: no way round the spell. Once opened it stays open (saved), a short cut for later visits.
* The switch stands before the first fight: a party that finds the frogs too strong can leave.

## The dungeon

* `content/maps/dungeons/water-proving-grounds/`, first draft by `tools/map/dungeon_gen.py`. Pale fieldstone, wet and green low
  down, standing water (`water HEIGHT`) wading deep in most rooms with dry ledges between.
* No spell puzzles inside: the crossing was the proof (the user).
* Rooms: the first hall (dry, the switch, the mainland passage); a flooded hall of pillars with frogs; a side room with a chest
  behind toads; a stepped spring room; the queen's pool, and behind it the Proof of water on its stone (`proof_stone`).
* Two chests (plan dungeon-chests), one holding `potion_healing` or a water potion as the fire grounds' does.

## Frogs

One family of three in `monsters.tsv`, one new skinned `.glb` (`tools/blender/models/frog.py`,
[modeling.md](../modeling.md#skeletal-models)), a texture per tier:

| Id | Name | Size | Health | Notes |
|---|---|---|---|---|
| `frog` | Giant frog | about 0.9 m | 34 | green and brown; bites, tongue shot at 6 m |
| `frog_toad` | Marsh toad | about 1.2 m | 60 | warty, slow; its hit may poison (`inflicts`) |
| `frog_queen` | Frog queen | about 2.2 m | 150 | pale, one of her, in the last pool |

* Clips: idle (the throat pulses), hop (walk and run are both hops, timed to `speed` so the feet do not slide), bite, tongue
  (`att_ranged`), pain, death on its back.
* The tongue is `shot` and `shot_range`; if the arrow or the glowing ball looks wrong, a drawn tongue is a small addition.
* Resistances: water -50 (cold makes them stiff: Ice Spear and Icy Breath win here), fire 75 (wet skin), air and earth 50,
  physical 20. Starting numbers: tune as for the fire grounds, a level-10 party through with one or two rests, with and
  without a Sorcerer; about 2000 experience for each member in all.
* Sounds: croaks (`voice`), the hop's splash in water.
* Our own frogs: no crown or prince from the tale, no look or name from MM.

## The proof and the scrolls

* `proof_of_water` in `items/quest.tsv` and `decor.tsv`, like `proof_of_fire`: a clear stone with a drop of water moving inside,
  always cold.
* `quests.tsv`, `four_proofs`: `water later` becomes `water proof_of_water 1`; it pays its quarter as the fire's.
* The spell's scroll and rune stick: Skaistė's magic shop in Kernavė sells both already. No new seller in Belozersk (the user,
  2026-12-28: enough; walking to another map is not a blocker).
* Hints: Girstautas in Kernavė's temple (his water topic) names the island in the White Lake; someone at Belozersk's landing says nobody
  rows there and that it croaks at night; one of the hints
  says Kernavė's magic shop sells the scroll.

## Checks

* `bin/mapcheck` clean on `belozersk` and the dungeon. Its walk has no Water Walk: see how it takes the island's door. If it
  fails, or passes without a word, make it note "needs Water Walk" for a door only the spell reaches (as marks name theirs).
* Unit tests: the island cannot be reached without the spell and can with it; the shore end is shut until the switch; the
  quest takes the Proof of water.
* Scenario: scroll read at the shore, walk over, in, switch, out on the mainland.
* An older save made on the lake's middle under Water Walk still loads (the ground there is now higher).
* Docs: design.md (dungeon, frogs, Belozersk), glossary, where-is-x; the other plan's lines on water.

## Play-test

* At the White Lake's shore with one Water Walk scroll: read it, walk to the island, in by the stone door.
* The switch in the first hall opens the way under the lake: out on the mainland without a second scroll.
* Fight the frogs: they hop, shoot their tongues, and ice hurts them most.
* Take the Proof of water behind the queen's pool; Girstautas in Kernavė takes it and pays a quarter.
