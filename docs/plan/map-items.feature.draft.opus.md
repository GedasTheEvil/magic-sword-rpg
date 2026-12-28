# Map items: apples from the trees, lucky horseshoes by the coach

Status: draft 2026-12-28, size M, needs [region-monster-reset](region-monster-reset.feature.draft.opus.md) first.

## Idea

The user, 2026-12-28: items found on the map. They go into the inventory and give a bonus when used.

* **Apple**: used, +1 day of food, no upper limit. Picked from apple trees: up to 6 from a tree, one a day, the count starts over next year. Only at the
  end of summer and in autumn.
* **Lucky horseshoe**: lies near the coach. Used, +2 skill points to the party member that used it.

## Rule (what is not above: the agent's, open to change)

* **Using** is dropping the item on a member's paper doll, as a potion is drunk; the item is gone. Who may: as for a potion.
* **Apple**: "Egle eats the Apple: 6 days of food". The food goes to the party's one store, past a tavern's fill too; the tavern then says "You have food
  enough", as now (`daysMissing` never goes below 0). Value 1 gold. Each takes one cell, no stacking.
* **The apple season**: 15 August to 30 November. Out of it the tree gives nothing and shows no hint.
* **Picking**: Space, F or a click on the tree within reach, one apple a pick. Anyone can, no foraging knowledge needed. Hints: "Apple tree: Space to pick an
  apple"; already picked today "Apple tree: come back tomorrow"; six picked "Apple tree: no apples left this year". No room: "No room for the Apple", and it
  does not count as picked.
* **A day** is the clock's day (from midnight), **a year** the calendar's (from 1 January). Every tree counts for itself.
* **Where**: 2 to 4 trees a region, by yards and farmsteads in Pagirys, Kernavė, Medvėgalis, Ritterburg and Belozersk; one wild tree in Vilkakalnis.
* **Horseshoe**: one at each of the five stables' coaches (Laumkiemis, Kernavė, Medvėgalis, Ritterburg, Belozersk), on the ground. Taken, it
  comes back with the region's reset, every 2 years (the user, 2026-12-28; plan
  [region-monster-reset](region-monster-reset.feature.draft.opus.md)): 10 skill points a round. "Darius feels lucky: 2 skill points". Not sold in shops, not in loot; value 25 gold.

## Plan

* **Items**: `apple` and `lucky_horseshoe` in `content/tables/items/misc.tsv`, with a new column `use`: `food N` or `skill_points N`, checked on load. Two
  inventory pictures, 1 x 1 cell.
* **Using**: `drop` in `src/rules/character_screen.cpp`, beside `drink`: a pure rule `useItem` (`src/rules/character.*`) that takes the party and the member. An
  action sound each (`ActionEvent`; the drinking and the put-down sounds will do at first). The info box says what the use does.
* **Horseshoes** need no new system: an `item lucky_horseshoe X Z yaw D id coach_horseshoe` line by each `decor coach` line (`lyingSpots`,
  `src/rules/forage.*`) that ends in a new word `returns`: the region's reset drops its key from `MapState::picked`. Quest items' lines do not have it. And a `lies` decor row with a small model. Off the coach's box and the horse's, within reach on foot.
* **Apple trees**: a new model `tree_apple` (`tools/blender/models/trees.py`), low and broad; the apples a second model or part, drawn only while the tree has
  some left this year in the season.
* A new region line `fruit_tree DECOR ITEM X Z [yaw D] id KEY`: draws the tree with its trunk's box, and is a spot to pick from. The reach counts from the
  trunk's edge, not its middle. Kept apart from `forage`, whose spots are picked once and vanish.
* **State**: `MapState` gets the trees by key: the year, how many were picked in it, the day of the last pick. The rule is a pure function of that and
  the clock's day (`dateOf`, `src/world/calendar.h`). Saved under a new tag; an old save has none, so every tree is full.
* `bin/mapcheck`: every fruit tree and horseshoe can be reached; ids once per map.
* **Tests** (unit): a reset brings a taken horseshoe back, not a quest's lying item nor a plant; the season's first and last day; one a day; the sixth and the seventh; the next year; two trees apart; no room; food above a tavern's
  fill; the skill points go to the user of it alone; save, load and an old save. A scenario with a shot of a tree in and out of season.
* Docs: design.md (Items, Time: the open question on food beyond the tavern, Maps), glossary.md, where-is-x.md, development.md (the line).

## Play-test

* `tests/play/map-items.txt`: Laumkiemis, 1 September, by an apple tree and the coach. Pick an apple, try again (tomorrow), rest, pick another.
* Drop an apple on a doll: food goes up by 1, above the tavern's 7 too.
* Take the horseshoe by the coach, drop it on one member: 2 skill points more for that member only.
* `tests/play/map-items.june.txt`: the same tree in June: no apples, no hint.
