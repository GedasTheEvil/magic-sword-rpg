# The Den of Thieves under Kernavė

Status: draft 2026-12-28, size L, needs [bandits-thieves](solved/bandits-thieves.feature.md), [bandit-camp](solved/bandit-camp.feature.md) first.

## Idea

The user, 2026-12-28: a den of thieves as a dungeon that brings gold. The city's lair, for a party of level 6 to 7. Region `kernave`.

## Plan (the agent's, open to change)

* **The place**: old cellars under the town, older than its palisade. The way in: a trapdoor in the yard of an empty house; a second way out by the
  river bank outside the wall, shut from inside.
* **The dungeon** `content/maps/dungeons/den-of-thieves/`: narrow brick and log cellars, thieves and cutthroats, the master thief in the last
  room. **The place of traps**: trapped chests, a secret door, a locked store room. Perception and disarm traps pay off here more than anywhere before;
  without them it is harder, never shut.
* **Gold**: about 4000 in all, much of it in chests.
* **The quests**, both open from the start:
  * Father Dietmar: the church's silver cup, stolen from the altar. 300 gold, 2000 experience, +3 with the Order.
  * Saulius the trader: his ledger. 500 gold, 1500 experience, +3 with the duke. In it stands who owes him, and one name more than he likes.
* The gate guards talk of the thefts; nobody knows the door. A hint leads to the yard.
* Pattern of a lair: plan [bandit-camp](solved/bandit-camp.feature.md) (gold, tests, what the checker wants).
* Tuning: `tools/fight_sim.py MAP --play tests/play/den-of-thieves.txt` (plan fight-sim) says how often its party wins, where it loses, how many rests it needs.
* Tests: both quests, the secret door, the second way out opened from inside. Docs: design.md (Kernavė, Quests).

## Play-test

* `tests/play/den-of-thieves.txt`: level 6 in the yard, once with a member who disarms traps, once without. Is it fair without?
