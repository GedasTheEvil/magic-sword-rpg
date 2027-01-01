# The robber knight's ruin near Ritterburg

Status: draft 2026-12-28, size L, needs [bandits-thieves](solved/bandits-thieves.feature.md), [bandit-camp](solved/bandit-camp.feature.md) first.

## Idea

The user, 2026-12-28 (one lair a region, the agent's proposal the user took up): a robber knight in a ruin, for a party of level 9. Region `ritterburg`. The enemies
are plan [bandits-thieves](solved/bandits-thieves.feature.md)'s bandits in worn mail; the knight is the captain's row with a plate harness and a name.

## Plan (the agent's, open to change)

* **The story**: Ulrich, once a brother of the Order, took toll on the road for himself and kept it up when he was sent away. The commander is ashamed of
  him and says so in one short sentence.
* **The place**: a half-fallen brick tower house in the north-eastern woods, away from plan
  [air-proving-grounds](dungeon.air-proving-grounds.feature.draft.opus.md)' tower in the south-west and unlike it: lived in, a banner, smoke.
* **The dungeon** `content/maps/dungeons/robber-knight/`: a yard, a hall, cellars with the toll. The heaviest fights of the five lairs, few traps.
* **Gold**: about 5000 in all, and a good piece of armour for certain (`knights_plate` or its like).
* **The quests**:
  * Konrad, through his scribe Ludger: the Order's sword that Ulrich took with him. 1000 gold, 4000 experience, +5 with the Order.
  * Frowin the carter: his team's harness bells. 100 gold, 1000 experience, +2.
* Konrad's needs the letter delivered first (`letter_ritterburg`): he gives no task to strangers.
* Pattern of a lair: plan [bandit-camp](solved/bandit-camp.feature.md) (gold, tests, what the checker wants).
* Tuning: `tools/fight_sim.py MAP --play tests/play/robber-knight.txt` (plan fight-sim) says how often its party wins, where it loses, how many rests it needs.
* Tests: both quests, not offered before the letter. Docs: design.md, game-lore.md.

## Play-test

* `tests/play/robber-knight.txt`: level 9, before the gate. Is Ulrich's fight the hardest of the place, and won at the second try at the latest?
