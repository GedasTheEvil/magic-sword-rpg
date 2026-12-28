# The bandit lair near Medvėgalis: the ransomed daughter

Status: draft 2026-12-28, size L, needs [bandits-thieves](bandits-thieves.feature.draft.opus.md), [bandit-camp](bandit-camp.feature.draft.opus.md) first.

## Idea

The user, 2026-12-28: bandits hold a daughter for ransom. If the party kills the bandits, rescues her as a follower and brings her back, it gets half the ransom from the
quest giver, and some reputation. For a party of level 9 to 10. Region `medvegalis`.

## Rule

* **The giver**: Rimtautas, the trader of Medvėgalis (the agent's). His daughter Jogailė was taken on the road from Kernavė.
* **He has 4000 gold, the bandits want 6000** (the user, 2026-12-28). He hands the party his 4000 to deliver: a sealed chest, a quest item, not gold in the
  purse; it cannot be sold or opened (the agent's). Two ways:
  * **Pay and spare them**: a go-between waits by the lair's mouth, takes the chest **and 2000 gold of the party's own**. She is freed and follows the party
    home. 2000 experience, +5 with the Balts: the party paid for a stranger's child. Too little gold in the purse: he waits.
  * **Raid them**: she is in the lair's last room and follows from there. The lair holds **about 6000 gold**, and items in its chests to use or to sell. The
    sealed chest goes back to Rimtautas, who gives half of it, 2000 gold; 4000 experience, +5.
* The experience, the reputation and the go-between are the agent's.
* Paid first and raided after (the agent's): the sealed chest and the party's 2000 lie in the captain's room, beside the lair's own gold. Brought back,
  Rimtautas gives half of his as well. Kept, it stays shut and is worth nothing.
* She takes no hireling's slot and no share, and cannot die: a quest follower ([design.md](../design.md#hired-help)).
* Paid first and raided after: the 4000 lie in the captain's chest. Brought back, Rimtautas gives half of it as well; kept, he never learns of it, and
  the party has the gold and no thanks.

## Plan (the agent's, open to change)

* **The place**: caves in the southern woods, away from the bog and from plan [sacred-forest-hunt](sacred-forest-hunt.feature.draft.opus.md)'s forest in the north.
* **The dungeon** `content/maps/dungeons/bandit-lair/`: the largest of the five: a guarded mouth, a hall with a fire, pens for stolen cattle, the captain's
  room, the cell. Bandits, archers, the captain; a thief or two.
* **Gold**: about 6000 in coins, on the corpses and in the chests; the items of three or four chests (levels 3 and 4) come on top.
* **The hint**: a note in the captain's chest: two carts on the eastern road are gone, and they were not his. No name and no explanation; plan
  [saturn-signs](saturn-signs.feature.draft.opus.md) takes it up. These are the scouts of [game-lore.md](../game-lore.md#vilkakalnis), before the turn.
* New: a person met in a dungeon who joins the party (`follow` is used by no content yet, and people indoors are to be checked); a quest with two ends.
* Pattern of a lair: plan [bandit-camp](bandit-camp.feature.draft.opus.md) (gold, tests, what the checker wants).
* Tests: both ends, their gold and reputation, never both; 1999 gold in the purse: refused; the chest cannot be sold; her place at home after it. Docs: design.md (Quests, Hired help), game-lore.md.

## Play-test

* `tests/play/bandit-lair.txt`: level 9, the chest in the pack, before the mouth. Pay once, fight once. Does the choice feel like one?
