# The runaway goat: lead the vaidila's goat home

Status: draft 2027-01-02, size M, needs nothing first.

## Idea

The user, 2027-01-02, picked it from the agent's ideas: a small, optional quest that changes nothing of the story. Something to do that is not another "bring N". The rules are the agent's, open
to change.

## The quest

* **Who**: Mintautas (`mintautas`), the vaidila who walks Medvėgalis' grove (Baltic and the Olden tongue). His goat is meant for Perkūnas, and he puts it off since winter (his topic
  `goat`). Now it has gone, and he is not sure whether to be sorry.
* **The quest** `runaway_goat`: find the goat in the woods and lead it back to the ring of stones. He knows the direction only ("towards the charcoal burners, I heard the bell").
* **The reward**: 600 experience each, and his blessing: Bless on all four for a day. No gold. `baltic:+1`.
* **After it** the goat stands in the grove again, and the topic `goat` has a new end: Perkūnas has had his chance. It is never sacrificed.

## The goat

* **On the map**: today `monster goat 393 211 wander 2` stands by him. That line gets `from runaway_goat` (there once the quest is done); a second goat with `id runaway_goat` and
  `until runaway_goat` stands in the southern woods, 150 to 250 m from the grove by the way the party walks, off the wolves, the bandit lair and the band of worshippers. A bell on its
  neck is heard from 40 m: the hint that one is near.
* **Leading it**: before the quest is taken it is a goat like any other. After, Space or a click within reach: "The goat looks at you. It comes along." It follows the party at 2 to 4 m, at
  its own walking speed, over the walk grid like the monsters.
* **It is a goat**: now and then (every 30 to 60 s) it stops to eat and has to be called again. More than 25 m away, or with an enemy near, it stays where it is and waits; it never runs back.
* **No dead end**: it takes no harm from anybody until it is home. A party that strikes it reads "You would have to explain that to Perkūnas."; wolves leave it alone.
* **Home**: within 8 m of the ring of stones it stays. The goal is met, and Mintautas pays when he is talked to.
* **Leaving the map or loading**: it stands where it was left. A rest or a wait does not move it.

## Code

* A goal `lead KEY X Z R` in quests.tsv: the animal with that key on the giver's map is within R of the place; met for good once met.
* The following state on the monster (`src/world/monsters.*`): a timid animal with a leader walks after the party instead of round its home; find the walkers' and the chase's path code first, no
  third one.
* A reward that casts: a column `blessing` (`bless 1440`, a spells.tsv id and minutes) on all four, by the spell's own buff.
* The save: the goat's place and whether it follows, if the map's state does not keep a living monster's place already; a default for old saves ([development.md](../development.md#save-games)).
* A bell sound (reuse one if there is; licence noted as for the others).
* Unit tests: follows, stops far away and with an enemy near, comes when called, takes no harm before the end, the goal met once and kept, the blessing on all four, the save and an old save. A
  scenario: called, led home, paid.
* `bin/mapcheck` clean (it checks the region with and without the quests done). Docs: design/quests.md, design/monsters.md (animals), glossary.md, where-is-x.md.

## Play-test

* `tests/play/runaway-goat.txt`, before Mintautas: take the quest, go the way he says, listen for the bell, lead the goat home. Funny, or a nuisance? Does it get stuck on trees?
* Strike it on the way: nothing happens to it. Walk off and come back: it stands there and eats.
* Talk to Mintautas: all four are blessed, and the goat is under the oaks again.
