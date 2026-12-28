# Food counts days, a rest costs by the place

Status: solved 2026-12-28 (play-tested by the user). Was: implemented 2026-12-28, waiting for the user's play-test. Was: draft 2026-12-28, size M, needs nothing first.

## Idea

The user, 2026-12-28:

* "food shows as days. For example, how many days of traveling it lasts. Traveling 7 days, and having 7 food shown in HUD, you will
  arrive normally with 0 remaining. The party will not be weak."
* The number does not depend on who eats.
* "Resting in the map consumes 1 food in a normal map (town). 2 food in a hostile map (fort before cleanup, desert of Saturnians, ...), 3
  food in a dungeon."
* "Taverns should fill 10 days in Kernave and the 3 large towns, 7 days in Laumkiemis."
* "Saves are not important yet."

Today food is meals: a rest or a day on foot eats one for each member not dead or stoned, less the cook's.

## Rule

* `Party::food` is days, the number the bar shows. How many eat, dead or stoned members: no matter.
* A day on foot: 1 food. A road of N days with N food: arrives with 0, not weak. Less: weak, as now.
* A rest, by the map the party is in:

  | Map | Food |
  | --- | --- |
  | normal region | 1 |
  | hostile region | 2 |
  | indoor map (dungeon, cave) | 3 |

* Too little food for the place's rest: refused, as now ("Not enough food.").
* Taverns fill up to: Laumkiemis 7 (was 5); Kernavė, Ritterburg, Belozersk and Medvėgalis 10 (were 7).
* The price of a tavern's full fill (the user, 2026-12-28, after the draft: food is cheap): Laumkiemis 7 days for 5
  coins. The agent's choice, open to change: Kernavė, Ritterburg and Belozersk 10 days for 10, Medvėgalis 10 days for 7.
  A partial fill costs its share, rounded up: ceil(price x days missing / days), at least 1 when a day is missing,
  0 when none is.
* The tile reads "Buy 7 days of food for 5 coins", the days and the price of what is bought (3 food in Laumkiemis: "Buy
  4 days of food for 3 coins"; 6 food: "Buy 1 day of food for 1 coin"). "Bought 4 days of food for 3 coins", "Not enough
  gold: 4 days of food cost 3". Nothing missing: "You have food enough". Other tiles keep "gold".
* A tavern's room, the coach and waiting: no food, as now.

The agent's choices, open to change:

* The cook: a rest eats 1 less, never below 1. So it helps in hostile maps and dungeons, not in towns or on the road.
* A new party has 5 food (12 meals were 3 days; a dungeon rest now takes 3).

## Plan

* Region header `hostile [until QUEST]` (`MapHeader`, `src/world/map_lines.cpp`; the quest gate as `until QUEST` on other lines). No
  line: normal. An unknown quest is a map error. An indoor map needs no line: always 3; `hostile` there is an error.
* `vilkakalnis/region.map`: `hostile`, with no `until` yet, since no quest for clearing it exists. Plan
  [fort-steward](fort-steward.feature.md) adds `until` with its quest. The other regions are normal. The Saturnians' desert gets the line when built.
* `src/rules/rest.*`: `restFood(party, place)` with an enum of the three places, less the cook's, never below 1; `canRest`, `eatForRest` and
  the rest run take the place. The place comes from the loaded map, asked in one function.
* `src/rules/travel.*`: `roadFood` is the days (after the guide's `roadDays`). Prompt: "Travel to Kernavė? It takes 5 days and 5 food."
* `src/rules/shops.*`: `mealsMissing` becomes `daysMissing` = the tavern's days - food. Messages and tile as in Rule.
* `shops.tsv`: `days` 7 for `rimgaile`, 10 for `aldona`, `kunigunde`, `lyubava`, `ringaile`. `meal` becomes
  `fill_price`, the price of the full fill: 5, 10, 10, 10, 7. `hirelings.tsv`: the cook's `meals` 2 becomes 1, its text
  "A rest eats 1 food less, never below 1."
* `START_FOOD` 5. Bar info box: "Food: 5 days" ("1 day"). Rest screen: "Food: 5 (a rest here eats 2)".
* Saves: nothing converted. The tag `food` stays, so an old save loads and its number is read as days. No new version.
* Scenarios: `food N` and `expect food` are days now. Fix the numbers in the scripts that rest, walk or buy (`grep -rnE "^food|expect food"
  tests/scenarios tests/play`, `solved/` too).
* Unit tests: 7 food and 7 days: 0 left, nobody weak; 6 food: weak; the same with a dead member. A rest at each of the three places, with
  and without a cook; refused at 2 food in a dungeon. `hostile`, `hostile until QUEST` before and after. The shipped maps: Vilkakalnis
  hostile, the other regions normal. The fill and its price. Existing ones: `rest_test`, `travel_test`, `shops_test`, `hirelings_test`,
  `talk_options_test`, `talk_tile_icons_test`.
* Docs: design.md (Maps, Trade, Time, Hired help), glossary.md (food, road food, rest, travel prompt, counts; new: hostile map), testing.md.

## Play-test

* `bin/game --play tests/play/food-as-days.txt` (Medvėgalis' edge to Kernavė, 7 food): the bar shows 7; the prompt says
  7 days and 7 food, no warning; travel: 0 food, nobody weak.
* `bin/game --play tests/play/food-as-days.cave.txt` (bat cave): R, Rest: 7 goes to 4.
* `bin/game --play tests/play/food-as-days.vilkakalnis.txt`: R, Rest: 7 goes to 5.
* `bin/game --play tests/play/food-as-days.tavern.txt` (Laumkiemis' tavern, no food): Rimgailė: "Buy 7 days of food
  for 5 coins"; then R, Rest in the village: 1 less.
