# Alchemy: expert, master and grandmaster mixes

Status: draft 2026-12-20, size M, needs [alchemy-base](alchemy-base.feature.draft.opus.md) first.

## Idea

The user, 2026-12-20: tiers MM7-like, on top of plan alchemy-base's four base colours (sky-blue, rose, yellow, dark
grey) and its table `alchemy.tsv` (input1, input2, result, rank). Expert: two base colours → a mixed potion; master:
a mixed potion with a base or another mixed → a stronger one; grandmaster: the rare ones. Each row's rank column says
it; a failed mix explodes by the higher input's tier (plan alchemy-base).

## Plan

* **Expert rows** (two base colours): the six pairs, each a potion. Effects to pick with the user while refining
  this draft; candidates: the Potion of might (today's row) as one of them, resist potions (fire, air, water,
  earth, poison, body), cure disease, cure fear (Afraid), a timed buff to an attribute.
* **Timed effects**: drinking a buff potion gives a timed effect (Potion of might today drinks without one:
  `character.cpp`, "a later alchemy plan"). The timer, its icon on the portrait and its save tag come here, unless a
  spell plan made them first (Bless, the buff spells): reuse theirs.
* **Master rows**: a mixed + a base or mixed: stronger buffs, longer, or two effects; **grandmaster rows**: the
  rare ones (MM's permanent +1 to an attribute: a few, each a long chain), one or two.
* Strength: every effect from the potion's power (plan alchemy-base's), as the base ones.
* design.md Alchemy: the tiers and the table; unit tests per row.

## Open questions (to refine with the user)

* The six expert results, the master and grandmaster rows, the timed effects' lengths.
* Permanent attribute potions at grandmaster: yes or no, and how many per character.

## Play-test

* `bin/game --play tests/play/alchemy-mixes.txt` (an expert alchemist with each base colour): mix two base
  colours: the mixed potion; drink a buff: its timer shows and runs out; a master's mix at expert explodes.
