# Exploration by topic: the fort's plots, magic and turn mode out of it, the talk screens wired in one place

Status: solved 2026-12-31. Was: draft 2026-12-30, size M, prio high, needs nothing first.

From the architecture review of 2026-12-30 (the code and the 51 drafts). The architecture holds: `make layers` rules, no include cycle between the
libraries, no item, quest or monster id wired into the code but a handful of constants. Most drafts are content (rows, maps, models) and need no
refactor. Two places in `src/game/` grow with nearly every new system.

## Problem

1. **`src/game/exploration.cpp`** (1829 lines, 90 methods, 2026-12-30): 20 of the 33 commits since 2026-12-27 that touched `src/` changed it; the next, `scenario.cpp`,
   12. Its functions are short (the longest 65 lines). The trouble is that one class holds every topic, with the members of all of them:

   | Topic | Methods | Lines |
   |---|---|---|
   | the pointer: clicks, looks, info boxes | 15 | 227 |
   | magic: pick, aim, cast, quick spell, light | 8 | 157 |
   | drawing | 5 | 142 |
   | saves, trips, staging | 8 | 120 |
   | chests, traps, plants | 8 | 114 |
   | turn mode, the party's move | 5 | 108 |
   | the fort: camp, building site, desk, followers | 9 | 102 |

   No unit test reaches a decision made there: plan [release-run-speed](release-run-speed.tooling.md) had to move five out, and the solved scenarios
   that covered the rest are mostly deleted.
2. **`LinkScreens`** (`src/game/link_screens.h`) is filled by ten setters, five in `main.cpp`, five in `Exploration`'s constructor. Each system a talk
   reaches added its own (coach, land, map, craftsman, bounty, fort). It is made in one place only, after the game state, yet it checks
   its pointers and callbacks for null throughout.

Who gains: [fort-raid](../fort-raid.feature.draft.opus.md), [fort-masters](../fort-masters.feature.draft.opus.md), [fort-temple](../fort-temple.feature.draft.opus.md) (steps 1, 2), the raid's
turn mode (step 4), the schools of magic on hold (step 3). None of them has to wait for this.

## Plan

Each step is a commit of its own, `make check` green; stopping after any of them is fine. Best value first.

1. **The talk screens made whole.** `LinkScreens`' constructor takes the tables, the party tables, the talk files and the `GameState&` (party, selected, clock,
   faction, tax, map, `talkRng` are all in it), so the five setters in `main.cpp` go. What only the exploration can do is one struct, `LinkScreens::Host`, set once by
   `Exploration`: select, pass time, the bounty's place, the craftsman, the fort's desk, a plot changed, open the storage. The null checks of what is now always
   there go, `ready()` with them.
2. **The fort's plots**: `src/game/plot_works.{h,cpp}`, a class with `campHere`, `putUpCamp`, `buildingSite`, `beginBuilding`, `finishBuildings`, `fortDesk`,
   `plotChanged`, the craftsman lookup and `raised_`. It takes the tables, the `GameState&` and the world, and returns what to say and whether the map must be staged;
   `Exploration` says it and sets `timePassed_`. The lookup "this map's works, or none", now written three times (twice here, once in `fort.cpp`), becomes one
   function beside `PlotWorks` or `MapStates`.
3. **Magic**: `src/game/casting.{h,cpp}`: `aim_`, `pickSpell`, `readScroll`, `startSpell`, `askHome`, `aimAt`, `quickSpell`, `castSpell`. Way Home's trip goes back through a
   callback. Who casts the quick spell (the selected one if ready, else the next ready one in party order) becomes a function in `src/rules/magic.*` with a unit test.
4. **Turn mode**: `turnBanner`'s text and `turnAllowsAction`'s decision go to `src/rules/turn_mode.*` with unit tests. `turnSeconds` stays: it is the wiring of the
   fight, the turn and the party.

`reach.cpp` calls the new classes in its rows. The glossary, `docs/where-is-x.md` (rows that name `Exploration::...`) and development.md follow.

## Left alone on purpose

* The pointer, the drawing, the trips and the update loop: they are what `Exploration` is for. Chests and traps: their rules are in `src/rules/` already.
* `src/world/tables.cpp` (1644 lines): one parser a table, easy to find (decided in [party-tables-split](party-tables-split.tooling.md)).
* `src/rules/quests.cpp`: eight goal kinds, a few `if`s each. One draft adds a kind (fort-temple). A handler per kind pays off only if several more come.
* `activeEnchantment` to a list: three callers; [relic-weapons](../relic-weapons.feature.draft.opus.md) does it as part of itself.
* No event bus, no entity-component system, no new library.

## Must not change

What the player sees and hears, every text, the save format, which thing wins when two are in reach.

## Check

* `make check` after each step, no new `make tidy` warning.
* These scenarios give the same `result.txt` before (`tools/baseline.sh`) and after. Step 1: `talk-tiles-fit`, `village-shops`, `hirelings`, `lesson-prices-hated`, `order-town-coach`.
  Step 2: `fort-buildings`, `fort-steward-land`, `fort-steward-rest`, `map-stages`. Step 3: `magic-normal-spells`, `magic-master-home`, `spell-scrolls`. Step 4: `turn-mode`.
* No kept scenario raises a building by its craftsmen: write one for `beginBuilding` before step 2, on the old code.
* Write the lines and members of `exploration.*` before and after here.

## Fixed when

`main.cpp` calls no setter of `LinkScreens`; `exploration.*` holds no plot or spell aiming code; the two rules of steps 3 and 4 have unit tests.

## Built

Four commits, one a step, each with `make check` green and the 13 scenarios of Check plus `plot-works-begin` (new, written on the old code: Space on the
church plot with Eckart and Dailius) giving the same `result.txt` as before.

1. `LinkScreens(tables, partyTables, talk, game)` and `setHost(Host)` (select, passTime, bountyPlace, craftsman, fortDesk, plotChanged,
   openStorage); the ten setters, `ready()` and the null checks are gone.
2. `FortPlots` in `src/game/fort_plots.{h,cpp}`: not `PlotWorks`, the name of the map of works (`map_stages.h`). Its uses return `Done` (message,
   restage); `Exploration::plotsDid` says it. `plotWorks(maps, map)` in `world/map_state.*`, used by it and `fort.cpp`.
3. `SpellCasting` in `src/game/spell_casting.{h,cpp}`: not `Casting`, an enum of `party_names.h`. Its `Hooks`: the fight's party, the turn mode's
   say, a trip. `quickCaster` in `rules/magic.*` (unit test in `magic_test.cpp`).
4. `TurnMode::tryAction` and `TurnMode::banner` (unit tests in `turn_mode_test.cpp`).

`exploration.cpp`: 1829 lines, 89 methods defined before; 1625 lines, 76 after. `exploration.h`: 282 lines, 40 data members before; 251, 40 after
(`aim_`, `raised_` out, `plots_`, `casting_` in).
