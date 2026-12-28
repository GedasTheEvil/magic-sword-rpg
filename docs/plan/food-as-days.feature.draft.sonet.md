# Food shows as days of travel

Status: draft 2026-12-28, size S, needs nothing first.

## Idea

The user, 2026-12-28: "food shows as days. For example, how many days of traveling it lasts. Traveling 7 days, and having 7 food
shown in HUD, you will arrive normally with 0 remaining. The party will not be weak."

Today the bar shows meals (`Party::food`), and a day eats up to 4 of them: 7 shown is less than two days.

## Rule

* Food shown = whole days it lasts: `food / restFood(party)`, rounded down. A rest and a day on foot both eat one day.
* N shown is always enough for a road of N days: the party arrives not weak, with 0 shown.
* Nothing the player reads counts meals as the party's food any more: the bar, the rest screen, the travel prompt, the tavern.

The choices below are the agent's, open to change:

* The store stays in meals; only the display changes. So saves, prices, the cook and the taverns' fill work as now.
* The number follows who eats: a dead or stoned member or a hired cook makes the same food last longer (12 meals: 3 days for four,
  4 for three), and a revival makes it shorter.
* Rounded down, so a part of a day left over shows as 0, never as a day the party does not have.
* Nobody eats (`restFood` is 0): count with `PARTY_SIZE`, no division by zero.

## Plan

* `src/rules/rest.*`: `int foodDays(const Party&)`, the one place that divides. All texts below use it.
* `src/game/party_hud.cpp`: the count shows `foodDays`; the info box "Food: 3 days" ("1 day").
* `src/game/rest_screen.cpp`: "Food: 3 days (a rest eats 1)".
* `src/rules/travel.cpp`, `travelQuestion`: "Travel to Kernavė? It takes 5 days and 5 food."; short: "You have 3: the party will arrive
  weak." The days are after the guide's help (`roadDays`), as now. `makeJourney` stays: it already compares meals.
* `src/rules/shops.cpp`, `buyFood`: "Bought food for 5 days for 28 gold" is wrong for a part fill, so say the result: "You have food for
  5 days now, for 28 gold"; refused: "Not enough gold: food for 5 days costs 28". The tile's title stays.
* `shops.tsv`'s `meal` and `hirelings.tsv`'s `meals` stay; the cook's text "A rest eats 2 meals less." becomes "The food lasts longer: 2
  meals less a day."
* Scenario `food N` and `expect food` stay in meals (say so in testing.md), so no script changes.
* Unit tests:
  * `foodDays`: 12 meals is 3, 11 is 2, 3 is 0; a dead member, a cook, nobody eating.
  * The user's case: `foodDays` 7, a journey of 7 days: nobody weak, `foodDays` 0. Also with meals left over, with a dead member and
    with a cook. `foodDays` 6, 7 days: weak.
  * Texts changed in `travel_test.cpp`, `shops_test.cpp`, `talk_options_test.cpp`.
* Docs: design.md (Trade, Time, the travel prompt, the cook), glossary.md (food, road food, travel prompt, counts), testing.md.
* [tavern-food-days](tavern-food-days.feature.md) may still wait for its play-test: update the numbers in its `## Play-test` (the bar goes
  from 1 to 5, not from 6 to 20).

## Play-test

`tests/play/food-as-days.txt`: at a region's edge with a road of 7 days (Medvėgalis to Kernavė), 28 meals, no hirelings.

* The bar shows 7 food; right-click: "Food: 7 days".
* Walk over the edge: the prompt says 7 days and 7 food, no warning. Travel: the party arrives, 0 food, nobody weak.
