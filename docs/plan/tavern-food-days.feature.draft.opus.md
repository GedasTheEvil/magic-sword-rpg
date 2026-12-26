# Tavern food: filled up to the tavern's days, never stacked

Status: draft 2026-12-26, size S, needs nothing first.

## Idea

The user, 2026-12-26 (the grill on Vilkakalnis): "food is filled to the number of days at the tavern, and does not stack." MM's
way. Today Buy food adds a meal for each who eats at every click, without end ([design.md](../design.md#trade)), so a party
can carry food for a year.

## Rule

* A tavern has a number of days. Buy food fills the party's food **up to** that many days: days x the meals a day of the party
  (`restFood`: each character not dead or stoned, less the cook's).
* The party that has as much or more gets nothing and pays nothing: the tile is greyed, "You have food enough". Food is never taken away: a
  party with 7 days' food keeps it at a 5-day tavern.
* The price: only the meals missing x the tavern's price a meal, the tongue and the reputation as now.

## Plan

* `shops.tsv`: a column `days` beside `meal` (required with it). The agent's first numbers: the village taverns 5, the towns' inns 7. No tavern may have
  fewer than the longest road on foot out of its region takes: a test reads the maps' roads, raise the number there.
* `foodPrice`, `buyFood`, `foodTitle` (`src/rules/shops.*`): "Food for 5 days: 28 gold".
* Too little gold for all: refused, as now ("Not enough gold"); the agent's choice, open to change.
* Hireling help that eats less makes the same food last longer; the fill counts with it.
* Old saves: food above every tavern's days stays and is eaten up; no new tag.
* The fort's tavern (the user, same day): a specialised chef makes it sell twice the food. That is a doubled `days`, set by the fort's plans.
* Tests: `rest_test.cpp`, `pagan_shops_test.cpp`, `talk_options_test.cpp`, `talk_tile_icons_test.cpp`; new: fill, already full, a part, the
  price of the part, a dead member. Scenarios with Buy food (`grep -rl food tests/scenarios`).
* Docs: design.md (Trade, Time), glossary.md.

## Play-test

* `bin/game --play tests/play/tavern-food-days.txt`: before Rimgailė's tavern with a little food. The tile says the days and the price; buy: the
  food by the clock goes up to 5 days' worth. The tile is grey now.
* Rest once, go back: only the eaten day is asked for.
