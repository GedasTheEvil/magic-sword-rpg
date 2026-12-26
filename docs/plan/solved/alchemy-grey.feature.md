# Alchemy: the grey potion and regeneration over time

Status: solved 2026-12-26 (play-tested by the user). Was: implemented 2026-12-26, waiting for the user's play-test. Was: draft 2026-12-20, size M, prio low, needs [alchemy-base](alchemy-base.feature.md), [weapon-oils](weapon-oils.feature.md), [magic-expert-effects](../magic-expert-effects.feature.md) first.

## Idea

The user, 2026-12-20: white + dark makes a grey potion, at master (below: the explosion, plan alchemy-base). Grey is
neither side: its mixes give effects other than white's or dark's, over time. Grey + sky-blue is mana, grey + rose health,
back over a while. A part of the master rank a Herbalist can reach today. Refined 2026-12-24 by the skill audit
([skills-audit.md](../../skills-audit.md)); may be implemented without the user, numbers open to change.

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

## Built

The implementer's choices, all open to change:

* Names and numbers as planned. "The stronger counts" is taken tick by tick: when the stronger one ends inside a rest, the
  weaker goes on (Slow Mending alone too: `regenerate` counted only the strongest over a whole step before).
* Milda's quest asks for two master potions, any two, and reads the table: the new rows do not lengthen it. The Grey potion (20 gold)
  would have made it cheap, so it is never found (potions.tsv `treasure` 0) nor sold; the two others count for her.
* The slow healing and the deep well are found as the other master potions are; no shop sells them.
* The bottles: the three have ash grey necks. The older look-alikes, colours only: oils a black neck, resistances a milky one,
  the falcon orange under indigo, the oak bark brown under leaf green. Left: the bear and the healing potion (two reds), the
  tempering oil (plain neck, though an oil).
* A scenario command `mana N AMOUNT`, the twin of `health`.

Balance, one bottle of a master of level 7 (power 21), prices of herbs and empty bottles:

| | Gives | Over | Costs |
|---|---|---|---|
| Healing, Mana potion | 15 | at once | about 10 gold |
| Slow healing, deep well | 63 | 3 h 30 min | about 18 gold |
| Slow Mending, expert 4 / 6 | 48 / 72 | 4 h / 6 h | 5 mana |

So four times a quick potion's, for nearly twice its price, but slowly and one at a time: 18 an hour, as a master's Slow
Mending. To watch: both the amount and the time grow with power, so the sum grows with its square: 20 at power 10,
120 at 30, 300 at 50 (a grandmaster of level 10; a Healing potion 30). If that is too much: a fixed length. The deep well is the
only mana over time; a rest still gives all of it for a meal.

## Play-test

* `bin/game --play tests/play/alchemy-grey.txt` (a master alchemist, hurt and out of mana, her pack
  open, with white, dark and both essences): drag white on dark: the Grey potion; the Grey potion on the rose essence: the Potion of slow
  healing. The same again with the sky-blue one: the Potion of the deep well. Right-click them: how much, how long.
* Drop both on her figure, close the pack: two bottles on her portrait; every ten seconds health and mana go up by 3.
* The bottles in the grid: can you tell all of them apart?
