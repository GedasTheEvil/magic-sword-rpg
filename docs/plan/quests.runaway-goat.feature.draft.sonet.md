# The runaway goat: lead the vaidila's goat home

Status: draft 2027-01-02, size S, needs nothing first.

## Idea

The user, 2027-01-02, picked it from the agent's ideas: a small, optional quest that changes nothing of the story. The user, the same day: **the party talks to the goat and brings it like a
hireling; an easy implementation.** So the goat is a person of npcs.tsv, a quest follower as Jogailė is (plan [bandit-lair](solved/bandit-lair.feature.md)): in the party's bar, not walking on
the map. No new goal, no path code, nothing new to save. The rest is the agent's, open to change.

## The quest

* **Who**: Mintautas (`mintautas`), the vaidila who walks Medvėgalis' grove (Baltic and the Olden tongue). His goat is meant for Perkūnas, and he puts it off since winter (his topic
  `goat`). Now it has gone, and he is not sure whether to be sorry.
* **The quest** `runaway_goat`: `escort grove_goat`. He names the direction: the southern woods, by the charcoal burners.
* **The reward**: 600 experience each and a healing potion. No gold. `baltic:+1`.
* **After it** a topic of his: Perkūnas has had his chance. The goat is never sacrificed. His topic `goat` splits by `needs`: gone, and home again.

## The goat

* **npcs.tsv** `grove_goat`, "The goat", "meant for Perkūnas"; `speaks baltic olden slavic germanic` (everybody understands a goat); `fights goat`.
* **The model**: `media/models/monsters/animals/goat.glb` is there, with its clips, but `src/game/villagers.cpp` loads a walker's from `villagers/` and its texture from `textures/villagers`. Let
  the `model` cell name an animal's too, with that model's own texture; no copy of the file. Check the animal's clip names against `VILLAGER_CLIPS`.
* **The portrait**: `media/textures/npcs/grove_goat.png`, its head, rendered from the same model at the other portraits' size and light.
* **On the map**: a `walker grove_goat` line in Medvėgalis' southern woods with `until runaway_goat`, on walkable ground off the wolves, the bandit lair and the band of worshippers.
  Today's `monster goat 393 211 wander 2` beside Mintautas gets `from runaway_goat`: there again once the quest is done, seen on the next arrival or after a rest, as all map stages.
* **Its talk** (`content/talk/medvegalis/grove_goat.txt`): it says "Meh." and looks; the text tells the look. Before the quest: nothing but that. With it (`needs quest:runaway_goat`): a topic
  "Come home" with `follow grove_goat`. Behind the party a greeting of its own, for a click on its portrait in the bar.
* **Killed**: nothing to build. The quest stays active and can no longer be completed; that is as it should be (the user, 2027-01-02). No "failed" state.

## Checks

* Unit tests: it joins only while the quest is open, the reward ends it and pays once, the two map lines swap with the quest; an animal's model in the `model` cell loads, an unknown one is an
  error. The award row (`quest_runaway_goat`) and the texts as for every quest.
* A scenario: asked, found, joined, paid. `bin/mapcheck` clean.
* Docs: design/quests.md, design/people.md (an animal as a follower), where-is-x.md.

## Play-test

* `tests/play/runaway-goat.txt`, before Mintautas: take the quest, find the goat in the southern woods, talk to it. Its portrait stands in the bar. Click it: funny?
* Back to Mintautas: paid, the goat is out of the bar. Rest, and it stands under the oaks again.
