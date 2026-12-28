# The bandit camp in Pagirys: the first lair

Status: implemented 2026-12-28, waiting for the user's play-test. Was: draft 2026-12-28, size M, needs [bandits-thieves](solved/bandits-thieves.feature.md) first.

## Idea

The user, 2026-12-28: the first lair, small, for a party of level 4 to 5. It also tries out what the other four lairs use. Region `pagirys`.

## Plan (the agent's, open to change)

* **The place**: a cave behind a camp in the forest east of the Juodupis, well away from the bog, the wolves and the old road to Vilkakalnis (look at the
  map first). Outside a fire, two tents, a watchman.
* **The dungeon** `content/maps/dungeons/bandit-camp/`: four or five rooms, about 8 bandits, an archer or two, no captain but a leader
  (a bandit with more health). One trapped chest.
* **Gold**: about 1500 in all (corpses, two chests, what their things sell for).
* **The quest**: Butvilė the weaver in Laumkiemis. Her wedding brooch went with a cart that was robbed. `bring` the brooch: 200 gold, 800
  experience, +3 with the Balts. The brooch is in the leader's chest (`holds`).
* **No word of the devil worshippers** here: the first region does not mention them (the user, 2026-12-17).
* **What every lair keeps to**: the gold of its row in plan [bandits-thieves](solved/bandits-thieves.feature.md); the last chest holds the quest's item; a kill stays dead, a lair is
  raided once; `bin/mapcheck` clean; tuned with the balance tool for its level, with one or two rests.
* Tests: the quest, the brooch in the chest, the map's gold summed (a unit test may hold it within 20 %). Docs: design.md (First map, Quests).

## Built (2026-12-28, the agent's choices)

* The camp: a shelf in a ridge's west side at 373 360, about 100 m south of the old road; a path from the forest's edge at 349 337. The cave: five rooms and a
  tight way round from the sleepers to the leader's den, drafted by `dungeon_gen.py`.
* 7 bandits (one the watchman), 2 archers, the leader (`bandit_leader`, a family of its own: `bandit` has its three tiers).
* Wear (`tools/balance.py`, no magic, no healing): 73 % at level 4, 63 % at 5. A party that only stands and strikes loses a third of its health at the mouth and two members in
  the den, and wins: a rest before the den. Gold: 308 in purses, 820 in chests, 272 of goods at their full price, 1400 in all;
  the item each chest rolls and those of the corpses come on top, Butvilė's 200 too.
* For the other lairs: the watchman outside has `once` and a key `camp_...`, which the gold test counts with the cave's.

## Play-test

* `bin/game --play tests/play/bandit-camp.txt`: level 4, on the path before the camp. One rest, two at most? What did you bring home, in gold?
* Does the camp look like one, and is it found by Butvilė's words alone (over the ford, south along the edge of the trees)?
* The leader's chest: the needle. The archers in the narrow ways: a fight or a nuisance?
* The brooch to Butvilė in Laumkiemis: 200 gold, and the Balts like you a little more.
