# Map content that follows the story: plots, scaffolds, buildings that burn

Status: solved 2026-12-27 (play-tested by the user). Was: implemented 2026-12-27, waiting for the user's play-test. Was: draft 2026-12-26, size L, needs nothing first.

## Idea

The user, 2026-12-26 (the grill on Vilkakalnis; the whole arc: [game-lore.md](../../game-lore.md#vilkakalnis)): the party builds a village and a fort on plots, a building takes 5 to 30 days, the raid can burn it. No map content appears or
disappears with a quest or the time today. This plan is the system alone, shown on a test map.

## Plan

* `plot ID X Z yaw DEG [fixed BUILDING]` in region.map: one common footprint (about 12 x 12 m, the agent's), one front to the path. Free plots take
  any building that is not fixed.
* A plot's states: `ruin`, `scaffold`, `built`, `burnt`; each building has a model a state (one scaffold and one ruin shared by all). Built: its door, its
  keeper, its picture as any building's (`buildings.tsv`).
* Ordered on a day, ready after its days on the game clock (`GameClock`): it changes when the party arrives or rests, never before its eyes.
* Other lines (`monster`, `decor`, `door`, walkers) may carry `from QUEST` / `until QUEST`: there once, or as long as, the quest is not done.
* Collision, the walk grid and the monsters' ways are built anew at a change.
* `bin/mapcheck`: every free plot with every building that fits it, each state; nothing walled in.
* Save: a new tag a plot (building, craftsman, state, the day it is ready), a default for old saves; a fixture in `tests/saves/`.
* Tests: the states by the day, a save on the way, old saves. Docs: design.md (Maps), glossary.md.

## Play-test

* A play script on the test region with four plots, one a state; rest until the scaffold is a building and go in.

## As built

* The plot is 13 x 13 m, not 12: the tavern is 12.5 m wide.
* No way to order a building in the game yet: `orderBuilding`, `burnPlot` and the craftsman wait for the steward's plan. A script's `plot` line sets them.
* `mapcheck` does not try every building on every plot: the table's check holds each building's boxes to the plot and its door's way free, and the map is
  checked with every plot as one solid block and its front in reach, which covers them all.
* `plot_buildings.tsv` has three rows for the test region (smithy, tavern, the herb woman's house); the fort's own come with its plan.
* The four plots stand in a row in the test region's south-west; a cart, a haystack and two rats there show `from` and `until`.

