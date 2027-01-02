# Map items: apples from the trees, a fisherman's fish, lucky horseshoes by the coach

Status: solved 2027-01-02 (play-tested by the user). Was: implemented 2027-01-02, waiting for the user's play-test. Was: draft 2026-12-28, size M, needs [region-monster-reset](region-monster-reset.feature.md) first.

## Idea

The user, 2026-12-28: items found on the map. They go into the inventory and give a bonus when used.

* **Apple**: used, +1 day of food, no upper limit. Picked from apple trees: up to 6 from a tree, one a day, the count starts over next year. Only at the
  end of summer and in autumn.
* **Lucky horseshoe**: lies near the coach. Used, +2 skill points to the party member that used it.
* **Fish** (added the same day): a fisherman sells dried, smoked and salted fish. Used, +1 day of food, as the apple. Dearer than the food at an inn.

## Rule (what is not above: the agent's, open to change)

* **Using** is dropping the item on a member's paper doll, as a potion is drunk; the item is gone. Who may: as for a potion.
* **Apple**: "Egle eats the Apple: 6 days of food". The food goes to the party's one store, past a tavern's fill too; the tavern then says "You have food
  enough", as now (`daysMissing` never goes below 0). Value 1 gold. Each takes one cell, no stacking.
* **Fish**: three items, `dried_fish`, `smoked_fish`, `salted_fish`, all the same +1 day, no upper limit, one cell each. Sold all year:

  | Seller | Wares, anew each First Day |
  |---|---|
  | Gaudrimas, fisherman in Laumkiemis | dried fish 4, smoked fish 4 |
  | Nezhdana, who sells her husband Gostomysl's catch in Belozersk | salted fish 6, dried fish 4 |

* **The fish's price** (the user, 2026-12-28): worth 3 gold in the inventory, but the fishermen have debts to pay: base 25, a grandmaster of Merchant pays 15,
  some Merchant skill and a good reputation something in between. The rest is the agent's: lowest 15, base 25, highest 30, the same for all three fish,
  by the formula of plan [lesson-prices](lesson-prices.feature.md) (its `s`, no region tax, rounded down), not the shops' `askingPrice`:

  | Buyer and reputation | Price |
  |---|---|
  | Grandmaster, any reputation, any tongue | 15 |
  | Haggle 6, reputation 15 | 20 |
  | No Merchant, reputation 25 | 20 |
  | No Merchant, reputation 0 | 25 |
  | No Merchant, Hated (-25) | 30 |

  Without a shared tongue 30 % more (`FOREIGN_MARKUP`), never above 30.
  An inn's day costs 0.7 to 1 coin. A fish sold on to
  a merchant goes by its value of 3. They sell only, and buy nothing.
* **One fish at a time** (the user, 2026-12-28): a purchase is one fish at the price of one, into the pack; no bundle and no fill as at the tavern.
* **The apple season**: 15 August to 30 November. Out of it the tree gives nothing and shows no hint.
* **Picking**: Space, F or a click on the tree within reach, one apple a pick. Anyone can, no foraging knowledge needed. Hints: "Apple tree: Space to pick an
  apple"; already picked today "Apple tree: come back tomorrow"; six picked "Apple tree: no apples left this year". No room: "No room for the Apple", and it
  does not count as picked.
* **A day** is the clock's day (from midnight), **a year** the calendar's (from 1 January). Every tree counts for itself.
* **Where**: 2 to 4 trees a region, by yards and farmsteads in Pagirys, Kernavė, Medvėgalis, Ritterburg and Belozersk; one wild tree in Vilkakalnis.
* **Horseshoe**: one at each of the five stables' coaches (Laumkiemis, Kernavė, Medvėgalis, Ritterburg, Belozersk), on the ground. Taken, it
  comes back with the region's reset, every 2 years (the user, 2026-12-28; plan
  [region-monster-reset](region-monster-reset.feature.md)): 10 skill points a round. "Darius feels lucky: 2 skill points". Not sold in shops, not in loot; value 25 gold.

## Plan

* **Items**: `apple`, `dried_fish`, `smoked_fish`, `salted_fish` and `lucky_horseshoe` in `content/tables/items/misc.tsv`, with a new column `use`: `food N` or `skill_points N`, checked on load. Five
  inventory pictures, 1 x 1 cell.
* **Using**: `drop` in `src/rules/character_screen.cpp`, beside `drink`: a pure rule `useItem` (`src/rules/character.*`) that takes the party and the member. An
  action sound each (`ActionEvent`; the drinking and the put-down sounds will do at first). The info box says what the use does.
* **Fish shops**: two rows in `content/tables/shops.tsv` (keepers `gaudrimas`, `nezhdana`), no `fill_price`, `buys` empty (allow that if `checkShops` does not). A new
  column `asks` (`ITEM LOWEST BASE HIGHEST`, several apart by `;`, empty: the item's value and `askingPrice`); `buyPrice` and `warePrice` both go by it. The formula is one
  function shared with lesson-prices: whichever plan comes first writes it, neither waits for the other. A
  line in their talk files about the fish. The talk files give the reason for the price: debts. Nezhdana speaks only Slavic: she
  trades without it too, dearer (above).
* **Horseshoes** need no new system: an `item lucky_horseshoe X Z yaw D id coach_horseshoe` line by each `decor coach` line (`lyingSpots`,
  `src/rules/forage.*`) that ends in a new word `returns`: the region's reset drops its key from `MapState::picked`. Quest items' lines do not have it. And a `lies` decor row with a small model. Off the coach's box and the horse's, within reach on foot.
* **Apple trees**: a new model `tree_apple` (`tools/blender/models/trees.py`), low and broad; the apples a second model or part, drawn only while the tree has
  some left this year in the season.
* A new region line `fruit_tree DECOR ITEM X Z [yaw D] id KEY`: draws the tree with its trunk's box, and is a spot to pick from. The reach counts from the
  trunk's edge, not its middle. Kept apart from `forage`, whose spots are picked once and vanish.
* **State**: `MapState` gets the trees by key: the year, how many were picked in it, the day of the last pick. The rule is a pure function of that and
  the clock's day (`dateOf`, `src/world/calendar.h`). Saved under a new tag; an old save has none, so every tree is full.
* `bin/mapcheck`: every fruit tree and horseshoe can be reached; ids once per map.
* **Tests** (unit): each fish +1 day; the price table above, on the shelf and at the purchase alike, and the foreign tongue's cap; a fish sold on brings no more than its value; a reset brings a taken horseshoe back, not a quest's lying item; the season's first and last day; one a day; the sixth and the seventh; the next year; two trees apart; no room; food above a tavern's
  fill; the skill points go to the user of it alone; save, load and an old save. A scenario with a shot of a tree in and out of season.
* Docs: design.md (Items, Time: the open question on food beyond the tavern, Maps), glossary.md, where-is-x.md, development.md (the line).

## Built

2027-01-02.

* Gaudrimas sells at home, not in a shop of his own (the one keeper in a `home_` interior); Nezhdana sells in the street.
* Four horseshoes a map round the stable, not one by the coach (the user, 2027-01-02, play-testing): 40 skill points a round of the five regions, as intended (the user).
* The horseshoe is half larger than life, to be seen in the grass. Eating sounds as drinking, luck as putting down.
* `decor.py scatter --kind tree` leaves fruit trees out: a `fruit_tree` line places them.

## Play-test

* `tests/play/map-items.txt`: Laumkiemis, 1 September, by an apple tree and the coach. Pick an apple, try again (tomorrow), rest, pick another.
* Drop an apple on a doll: food goes up by 1, above the tavern's 7 too.
* Buy a smoked fish from Gaudrimas by the pier, drop it on a doll: 1 day of food more. Compare its price with Rimgailė's.
* Find the four horseshoes round the stable, one by the coach. Take one, drop it on one member: 2 skill points more for that member only.
* `tests/play/map-items.june.txt`: the same tree in June: no apples, no hint.
