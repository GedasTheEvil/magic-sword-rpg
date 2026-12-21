# Alchemy: the grey potion and regeneration over time

Status: draft 2026-12-20, size M, prio low, needs [alchemy-base](solved/alchemy-base.feature.md) and [weapon-oils](weapon-oils.feature.draft.opus.md) first.

## Idea

The user, 2026-12-20: white + dark makes a grey potion, at master (below: the explosion, plan alchemy-base). Grey
is neither side: its mixes give effects other than white's or dark's, over time. Split from the former
alchemy-mixes.

## Plan

* **Grey**: the `alchemy.tsv` row white + dark → grey, rank master; drunk alone: nothing but a message.
* **Grey mixes** (rank master, the default; the user may change it):
  * grey + sky-blue (Essence of magic): a mana regeneration potion, mana back over time for a while;
  * grey + rose (Essence of health): a potion of regeneration, health back over time for a while.
* **Over time**: a tick (every few seconds of play, or game time once plan time-of-day exists) restores an amount;
  the amount per tick and the length from the potion's power. On plan weapon-oils' timer (or a spell plan's, if one
  made it first); its icon on the portrait, its save tag. A second drink of the same: the longer one stays (or
  stacks: the implementer's choice, in design.md).
* design.md Alchemy: grey; unit tests: the grey row at master and its explosion below, each tick, the end, the save.

## Open questions (to refine with the user)

* Grey + yellow (Essence of poison) and grey + the later essences; the regeneration numbers.

## Play-test

* `bin/game --play tests/play/alchemy-grey.txt` (a master alchemist, hurt and low on mana, with white, dark and
  both essences): mix white + dark: grey; grey + rose: drink it, health comes back over a while; the same for mana.
