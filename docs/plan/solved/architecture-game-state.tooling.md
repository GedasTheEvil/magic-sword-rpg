# Split main and gather the game state before NPCs, menu, turn mode and saves

Status: solved 2026-12-15. Was: draft 2026-12-14, size L, needs nothing first.

Architecture review of 2026-12-14 (src/: about 20k code lines). Do it before village-npcs, main-menu, turn-mode,
time-of-day and save games: each of them would otherwise grow `main()` and spread state further. No gameplay change:
every step below keeps the game the same (unit tests, scenarios and `make shot` pass unchanged).

## Problem

What already fits, and stays as it is:

* The libraries are layered and acyclic (base ← model ← world ← rules ← render ← game; `make layers` keeps it so).
  Nothing in core/, world/ or rules/ includes render/ or game/. rules/ and world/ are GL-free and unit-tested.
* There is no real duplication (`lizard -Eduplicate` finds only table and colour literals). `indoor_view` and
  `terrain_view` share nothing worth merging.

What does not fit the planned features:

1. **`main()` is the god function.** `src/game/main.cpp:1082-1690` is 577 NLOC with cyclomatic complexity 216, and
   the file is 1690 lines. It holds one `if/else` chain of about 25 branches over the event dispatch (`screen`,
   `spellbook`, `links->open()`, `freeLook`, `held`; ~1340-1500), plus map trips (~1512), down and wake, and the HUD
   frame. It checks `indoors/outdoors != nullptr` 21 times. An NPC dialog, a shop, a quest log, a menu or turn mode
   would each add more branches.
2. **Game state is scattered: there is no one thing to save.** It sits in locals of main (`party`, `selected`,
   `mapDir`, `cam` = the party's place, `downFor`, `waking`, `hurtFaces`), in `Indoors::movers`
   (`MapMovers::states_`, `world/movers.h:70`) and in `Fight` (`game/fight.h`). `Fight` mixes state a save needs
   (`monsters_`, `memory_` = dead and looted per map, `missiles_`, `ready_`, `rng_`) with GL and audio (`arrow_`,
   `arrowTexture_`, sounds, `looks_`).
3. **The UI mode is implicit.** `screen`, `page`, `held`, `spellbook`, `awardsScroll`, `links` and `looking` are
   loose locals. Whether the world stands still is worked out ad hoc (~1555). main-menu, the NPC dialog and shops
   need a stack of screens: the top one takes input and can hold the world still.
4. **There is no world time.** `GameClock` (`core/timer.h`) is real (or virtual) ms since start, and `fairDay()` is
   fixed (`main.cpp:394`). time-of-day and turn-mode need a world time that pauses, advances by turns or rest, and is
   saved. It is cheap now and costly once many systems read `GameClock::now()` for game rules.
5. **`Fight` lives in game/ but is mostly rules.** Attack, loot and missile rules sit in a 490-line class next to the
   drawing, and turn-mode will rework exactly this code.

Not worth doing: merging the indoor and terrain views, splitting world/, moving render/gl, tidying the long functions
in `map_check` or the indoor parser (split them only when touched), any DI or ECS framework.

## Plan

Each step lands on its own (one commit, `make check` green). Order: 1 → 2 → 3 → 4 before turn-mode and time-of-day,
5 before main-menu and village-shops, 6 whenever main grows again.

1. **Move code out of main.cpp, without changing behaviour.**
   * `game/world_scene.{h,cpp}`: `Outdoors`, `Indoors`, `World`, `LoadWorld`, `ShowWorld`, `TakeTrip`, `DrawScene`,
     the lighting helpers.
   * `game/options.{h,cpp}`: `Options`, `ParseOptions`, `ApplyScript`.
   * main.cpp drops to about 900 lines.
2. **`struct GameState`**, GL-free (in rules/, or a new library under game if `make layers` needs one; add it to the
   makefile and `check_layers.sh`). It holds `Party`, `selected`, `mapDir`, the party's position and yaw,
   `hurtFaces` and `downFor`. main keeps one; the scenario runner and the HUD frame read it.
3. **Split `Fight`.**
   * `FightState` (rules/ or world/): monsters, `memory_`, missiles, recovery, rng. It is unit-tested and returns
     events ("hit", "died", "coins").
   * `game/fight_view`: looks, the arrow model, sounds. It plays the events.
   * `FightState` and the `MapMovers` states go into `GameState`.
4. **`WorldTime` in `GameState`**: minutes since day 0 and a paused flag, advanced from the frame's seconds.
   `Daylight` reads it instead of `fairDay()`. Nothing visible changes yet; time-of-day builds on it.
5. **A `Screen` interface** (`handle(event)`, `draw(w, h, now)`, `holdsWorld()`) and a screen stack in main. Port
   `LinkScreens` first (already self-contained), then the character screen (with `screen`, `page`, `held`,
   `awardsScroll`), then the spellbook. main-menu, the NPC dialog and shops then become new `Screen`s.
6. **Move the exploration input** (keys, clicks on the view and the bar, `use`, `clickView`) to
   `game/explore_input.cpp`, working on `GameState` and the screen stack. `main()` becomes setup plus a loop: poll →
   top screen or exploration → update → draw.
7. **Later, with save games** (not in this plan): serialize `GameState` as tagged TSV like the tables, with defaults
   for missing tags (the old-saves rule in AGENTS.md). Steps 2-4 make that one module.

Each step: update [docs/where-is-x.md](../../where-is-x.md) rows for what moved, and `docs/development.md` (Libraries) if a
library is added. Glossary rows for `GameState`, `WorldTime`, `Screen` (stack).

## Checks

* `make check` green after each step, `make test` scenarios unchanged, `make shot` the same picture.
* `lizard src/game/main.cpp`: `main` under CCN 60 after step 6.
* New unit tests for `FightState` (from step 3) and `WorldTime` (step 4).

## Done (2026-12-15)

One commit per step, no behaviour change: `make check` green and every scenario, the solved ones too, with the same
result as before each step (compared with `tools/baseline.sh`; the shot differs only by its own run-to-run flicker).

1. `game/world_scene.*` (the map shown, its start, the 3D frame, the trips), `game/party_move.*` (the move and its
   sounds), `game/options.*` (the flags, a script's setup).
2. `GameState` (`rules/game_state.h`): the party, the selected one, the map, `Camera`, the clock (`GameTime`), the hurt
   faces, the fall, the fight. The scenario runner's `View` and the HUD frame read it.
3. `FightState` (`rules/fight_state.*`, GL-free, `tests/unit/fight_state_test.cpp`) returns `FightEvent`s; `Fight`
   (game/) loads the looks, draws, plays the events. The monsters' clip playback stays in the state: it is spawned from
   the fight's random stream, and moving it would change every seeded scenario.
4. Already done by plans time-of-day and calendar: `GameTime` (world/game_time.h) is the world time, held by screens,
   advanced by travel and rest; the daylight reads it. It sits in `GameState`.
5. `Screen` and `ScreenStack` (`game/screen.*`): `LinkScreens`, `RestScreen`, `CharacterScreen` and `SpellbookScreen`
   (`game/party_screens.*`). The stack is a fixed order (the first open one is the top), not a push/pop stack: each
   screen keeps its own open state, opened from anywhere (a door, a click, a key).
6. `game/exploration.*` (`Exploration`, not `explore_input`: it holds the update and the drawing too). `main` CCN 255
   -> 52.

Left out: the `MapMovers` states stay in `Indoors`: an indoor map is loaded anew on each trip, so its doors are not
remembered across trips yet; remembering them (with the save games) is new behaviour, not this refactor.
