# Alchemy: the grey potion and regeneration over time

Status: draft 2026-12-20, size M, prio low, needs [alchemy-base](solved/alchemy-base.feature.md), [weapon-oils](solved/weapon-oils.feature.md), [magic-expert-effects](magic-expert-effects.feature.draft.opus.md) first.

## Idea

The user, 2026-12-20: white + dark makes a grey potion, at master (below: the explosion, plan alchemy-base). Grey is
neither side: its mixes give effects other than white's or dark's, over time. Grey + sky-blue is mana, grey + rose health,
back over a while. A part of the master rank a Herbalist can reach today. Refined 2026-12-24 by the skill audit
([skills-audit.md](../skills-audit.md)); may be implemented without the user, numbers open to change.

## Plan

* `alchemy.tsv`, rank master: `potion_white + potion_dark = potion_grey`, `potion_grey + essence_magic =
  potion_mana_regen`, `potion_grey + essence_health = potion_health_regen`.
* `potions.tsv`: `potion_grey` (effect none, "it tastes of ash", value 20), `potion_health_regen` "Potion of slow healing"
  and `potion_mana_regen` "Potion of the deep well" (value 250, power 20, identify 5; effects `regen`, `regen_mana`,
  amount 1, per_power 10).
* **Over time**: 1 health or mana, + 1 per 10 power, every 10 game minutes, for 10 game minutes a power: at power 20, 3 a
  tick, 20 ticks, 60 in all. The buff and its tick are plan magic-expert-effects' `regen` (Slow Mending); a mana twin
  `regen_mana` beside it. The bottle on the portrait, the end's message, the save: as every timed potion.
* The same potion again replaces the first; Slow Mending and the potion together: the stronger counts (Alchemy's rule).
* Pictures by the potion bottles' tool: ash grey, a rose and a sky-blue one with a grey haze.
* Milda's quest Spirit of Alchemy asks for the master potions: check whether "all" reads the table; the three new rows do
  not lengthen a quest already given (leave them out of its goal).
* design.md Alchemy: grey as built; open question 4.

## Open questions (they stop nothing)

* Grey + yellow and grey + the elements: they explode until the user wants them.

## Unit tests

`tests/unit/alchemy_test.cpp`: the grey row at master, the explosion below; each tick, the end, over a rest; the stronger
of spell and potion; the save round trip.

## Play-test

* `bin/game --play tests/play/alchemy-grey.txt` (a master alchemist, hurt and low on mana, with white, dark and both
  essences): mix white + dark: grey; grey + rose: drink it, health comes back over a while; the same for mana.
