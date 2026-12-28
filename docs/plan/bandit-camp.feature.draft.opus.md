# The bandit camp in Pagirys: the first lair

Status: draft 2026-12-28, size M, needs [bandits-thieves](bandits-thieves.feature.draft.opus.md) first.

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
* **What every lair keeps to**: the gold of its row in plan [bandits-thieves](bandits-thieves.feature.draft.opus.md); the last chest holds the quest's item; a kill stays dead, a lair is
  raided once; `bin/mapcheck` clean; tuned with the balance tool for its level, with one or two rests.
* Tests: the quest, the brooch in the chest, the map's gold summed (a unit test may hold it within 20 %). Docs: design.md (First map, Quests).

## Play-test

* `tests/play/bandit-camp.txt`: level 4, before the camp. One rest at most. What did you bring home, in gold?
