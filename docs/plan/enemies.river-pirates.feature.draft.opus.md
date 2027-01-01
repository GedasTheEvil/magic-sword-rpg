# The river pirates of Belozersk

Status: draft 2026-12-28, size L, needs [bandits-thieves](solved/bandits-thieves.feature.md), [bandit-camp](solved/bandit-camp.feature.md) first.

## Idea

The user, 2026-12-28 (one lair a region, the agent's proposal the user took up): river pirates, for a party of level 8. Region `belozersk`. The enemies are plan
[bandits-thieves](solved/bandits-thieves.feature.md)'s bandits and thieves in a boatman's gear, no new family.

## Plan (the agent's, open to change)

* **The place**: a hidden landing and a log stockade in the spruce forest on the river, away from the ford and from the island of plan
  [water-proving-grounds](dungeon.water-proving-grounds.feature.draft.opus.md). Behind it storerooms dug into the bank.
* **The dungeon** `content/maps/dungeons/river-pirates/`: the stockade outdoors on the region's map (archers on the walk), the storerooms indoors
  (bales, barrels, a flooded room to wade), the captain in the last.
* **Gold**: about 5000 in all: silver, furs, salt and wax to sell.
* **The quests**:
  * Gleb the salt trader: the seal of his guild, taken with his boat. 800 gold, 3000 experience, +3 with the Slavs.
  * Nezhdana, the fisherman's wife: her husband has rowed for them since the spring, against his will. Found in the storerooms, he follows the party home
    (`follow`, `stays`). 1500 experience, +2, no gold: she has none.
* Pattern of a lair: plan [bandit-camp](solved/bandit-camp.feature.md) (gold, tests, what the checker wants).
* Tuning: `tools/fight_sim.py MAP --play tests/play/river-pirates.txt` (plan fight-sim) says how often its party wins, where it loses, how many rests it needs.
* Tests: both quests, the follower. Docs: design.md, game-lore.md.

## Play-test

* `tests/play/river-pirates.txt`: level 8, before the stockade. Are the archers on the walk a fight or a nuisance?
