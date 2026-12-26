# Ritterburg: a market, a craftsmen's lane, gardens and a tithe yard

Status: solved 2026-12-26 (play-tested by the user). Was: implemented 2026-12-26, waiting for the user's play-test. Was: draft 2026-12-24, size M, needs [peoples-outbuildings](peoples-outbuildings.feature.md), [town-props](town-props.feature.md), [town-horses](town-horses.feature.md) first.

Found by the town audit of 2026-12-24 (docs/queue.md, step 6).
No decision of the user is needed: the layout by the cord stays, the new things fit the people's own talk.
Coordinates are X Z in metres.

## Idea

The wall, the gates and the castle are complete; it is the best looking of the five. What is unfinished lies inside:

* The first house by the south gate is a Balt's thatched log stable (298.6,294.4); the Order's barn and granary (324,206.5;
  342,207) too.
* The square (272 to 310, 232 to 262) is bare though Gisela says one can hardly cross it on market days.
* The south-east quarter (305 to 350, 272 to 302) and the strip under the east wall (328 to 350, 220 to 252) are grass, a
  cart and a haystack; the gardens are ploughed squares without a fence.
* 33 of 37 houses have a door that does nothing. Nothing marks a shop.
* The women of the village "sell eggs and mushrooms at the east gate" (Trude): nobody sells there.
* The stable has no horse; the castle's yard has none either (Lutz met one there).

## Plan

* Swap by id, same place and turn: stable, barn and granary for the Germanic ones; six houses of the west lane (236,223;
  236,250; 236,286; 252,221; 252,238; 252,287) for cottages; the three at the square's west (266,237; 266,246; 266,255)
  for merchants' houses. The houses with shops keep their model.
* **Square**: five stalls west and south of the well, the main street free; a stone post with the Order's mark as the market
  cross at about 290,240, off the street's line.
* **South-east quarter**: two cottages with their gardens along a short lane from 298,270 east to 330,270, or fruit
  trees (`tree_linden` small) in rows inside a fence: the brothers' garden. Fences round every ploughed garden, with a gap.
* **Under the east wall**: the smiths' and tanners' yards: a woodpile, racks, barrels, a cart (Tilman: "They put us under the
  wall, where the smell stays among friends", so tanners at the west wall, 230,232, smiths east).
* **East gate**, outside at 362,263: two market tables with eggs and mushrooms, Mantė's path ends there.
* **Signs** at the armoury (277,229.9), writing room (303,229.9), Dieter (323,262.3), the Crossed Keys (285.9,274), the stable.
* **Horses**: a coach and two horses by the stable; a tall dark one in the castle's yard by the cart (279,154).
* **Doors** at the doorless houses, as plan [kernave-north-wall](kernave-north-wall.feature.md) does it, one text for
  the town's people and one for the Balts outside.
* **People**: the main street is already 20 % slower with people: at most two more (a child, a tanner), no more than one of
  them on the main street. Measure before and after.
* The Baltic village (398 to 470, 247 to 309) keeps its look: poor, unfenced, its oak felled. Only a closed garden each.

## As built

Choices of the implementer (Opus), all in `region.map`, the tables and `surfaces.png`, so easy to undo:

* Fences: the board and rail fences of plan [belozersk-town-life](belozersk-town-life.feature.md). Boards at the lanes (they block a jump), rails between
  gardens. Eighteen yards and gardens, one way into each. The lanes got ends: one round the south-east quarter, one from the church's lane to the main street.
* Models (`town_props.py`, sheet `town_order`): `market_cross`, `hide_rack`, `market_table_eggs`; there was no stone post, no hides and no table with eggs.
* The market cross at 297,237.6: 290,240 is the middle of the street.
* The stable's place is narrow: the coach stands south of it along the wall, one horse between the rail and the stable's front, so that
  the street keeps its width.
* Doors: 36. Ten tell whose house it is (Volkmar, Tilman, Eckart, a salt and a wine merchant, a shoemaker, a cooper, a nailsmith,
  a weaver, a widow); `order_town_house` and `order_village_house` serve the others.
* People: one new, Veit, the mason's boy, in the south-east lane. A tanner there is already (Tilman, his path now starts in the yard).
  Mantė walks to the tables, Frowin's path keeps out of the new fences.
* Gone for the frame rate and the room: two lindens, a flower bed and two carts of the square. The orchard is four lindens: there is no fruit tree.
* `drawStanding` no longer draws decor beside the view, `CaptureCasters` lets a model under 1.5 m cast a shadow up to 60 m only: a town of fences
  costs draw calls, and this pays for them on every map. The pictures are the same but for a few pixels of far shadow.

Measured on the AMD Radeon (renoir), 1920 x 1080, offscreen, noon, the old game and map against the new, alternating, the median of 3 runs, other lanes
running (load 11 to 14): the single runs differ by a tenth either way, the counts are exact (after the 8 m fence
pieces came in, which the times do not have yet).

| Spot | FPS | GPU ms | draw calls | triangles |
|---|---|---|---|---|
| the main street, walking north | 63 / 62 | 14.1 / 16.4 | 1663 / 1726 | 3.35 M / 3.05 M |
| the square, all round | 78 / 80 | 10.4 / 10.2 | 1637 / 1681 | 3.29 M / 2.93 M |
| the street to the east gate | 68 / 75 | 11.0 / 11.0 | 1455 / 1550 | 2.85 M / 2.57 M |
| the craftsmen's lane | 66 / 66 | 13.3 / 15.8 | 1612 / 1601 | 3.15 M / 2.74 M |

## Play-test

* `bin/game --play tests/play/ritterburg-quarters.txt` (inside the south gate); `.south-east.txt` (the new lane).
* From the south gate to the square: a Germanic town only, no thatch inside the wall.
* The square is a market; the shops can be found by their signs.
* Walk all round inside the wall: no corner is mere grass.
* The frame rate in the main street is not worse than before.
