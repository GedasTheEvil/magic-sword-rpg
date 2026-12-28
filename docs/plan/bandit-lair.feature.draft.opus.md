# The bandit lair near Medvėgalis: the ransomed daughter

Status: draft 2026-12-28, size L, needs [bandits-thieves](bandits-thieves.feature.draft.opus.md), [bandit-camp](bandit-camp.feature.draft.opus.md) first.

## Idea

The user, 2026-12-28: bandits hold a daughter for ransom. If the party kills the bandits, rescues her as a follower and brings her back, it gets half the ransom from the
quest giver, and some reputation. For a party of level 9 to 10. Region `medvegalis`.

## Rule

* **The giver**: Rimtautas, the trader of Medvėgalis (the agent's). His daughter Jogailė was taken on the road from Kernavė. The ransom is 4000 gold.
* **He hands the party the ransom to deliver**, a sealed chest (a quest item, not gold in the purse; it cannot be sold or opened). Two ways (the
  agent's, shown to the user):
  * **Pay**: a go-between waits by the lair's mouth and takes the chest. She is freed and follows the party home. No gold, 1000 experience, +1 with the Balts.
  * **Fight**: she is in the lair's last room and follows from there. The chest goes back to Rimtautas, who gives **half, 2000 gold**; 4000 experience, +5.
* She takes no hireling's slot and no share, and cannot die: a quest follower ([design.md](../design.md#hired-help)).
* Paid first and raided after: the 4000 lie in the captain's chest. Brought back, Rimtautas gives half of it as well; kept, he never learns of it, and
  the party has the gold and no thanks.

## Plan (the agent's, open to change)

* **The place**: caves in the southern woods, away from the bog and from plan [sacred-forest-hunt](sacred-forest-hunt.feature.draft.opus.md)'s forest in the north.
* **The dungeon** `content/maps/dungeons/bandit-lair/`: the largest of the five: a guarded mouth, a hall with a fire, pens for stolen cattle, the captain's
  room, the cell. Bandits, archers, the captain; a thief or two.
* **Gold**: about 5000 in all beside the ransom.
* **The hint**: a note in the captain's chest: two carts on the eastern road are gone, and they were not his. No name and no explanation; plan
  [saturn-signs](saturn-signs.feature.draft.opus.md) takes it up. These are the scouts of [game-lore.md](../game-lore.md#vilkakalnis), before the turn.
* New: a person met in a dungeon who joins the party (`follow` is used by no content yet, and people indoors are to be checked); a quest with two ends.
* Pattern of a lair: plan [bandit-camp](bandit-camp.feature.draft.opus.md) (gold, tests, what the checker wants).
* Tests: both ends, their gold and reputation, never both; the chest cannot be sold; her place at home after it. Docs: design.md (Quests, Hired help), game-lore.md.

## Play-test

* `tests/play/bandit-lair.txt`: level 9, the chest in the pack, before the mouth. Pay once, fight once. Does the choice feel like one?
