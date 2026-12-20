# All mutable game state in GameState, saveable keys, new game vs play split

Status: solved 2026-12-20. Was: draft 2026-12-20, size M, needs nothing first.

## Problem

`GameState` (`src/rules/game_state.h`) is the right aggregate, but [save-load](../save-load.feature.draft.opus.md) cannot
write it as one tree yet:

* Per-map memory is split three ways, partly private: `FightState::memory_` (kills, `provoked`; `fight_state.h`),
  `ForageState::picked_` (`forage.h`, by spot number), `MapMemory::grids` (`explored.h`).
* Doors and lifts (plan map-movers) live in `Indoors::movers` (`src/game/world_scene.h`), mutate the `IndoorMap` in
  place and reset on every trip: nothing to save, and a door opened, left and re-entered is closed again.
* Other state outside it: `TurnMode turn_` (`exploration.h`), `LinkScreens::rng_{7}`.
* Keys that shift when content changes: monster key = placement ordinal (`monsters.cpp`, `m.key = all.size()`),
  villagers `VILLAGER_KEY + walker index` (`fight_state.cpp`), forage picks by spot number; `Character::skills`,
  `conditions` indexed by enum (a new skill such as identify-monster inserted mid-enum remaps them).
* `PlayGame` (`src/game/main.cpp`, ~124 lines) builds the game from `Options` and reseeds `game.fight`: no path starts
  play from a given `GameState`, no in-game load route (only `TakeTrip` swaps the world).

## Plan

* `GameState::maps`: `std::map<std::string, MapState>` by map name, `MapState {kills, provoked, picked, explored,
  movers}` (room for chests, found traps and secret doors later). `FightState`, `ForageState` and the movers read it
  on entering a map and write it on leaving; they keep no per-map memory of their own.
* Mover state (position, open/closed) kept per map; the `IndoorMap` built from the file plus that state on entry.
* Stable keys: monster and forage key = map line id when given, else `row id + ordinal among that id's lines`;
  villagers by their npc id. Rule in [development.md](../../development.md): saved data names enums by their names
  (`SKILL_NAMES`, `CONDITION_NAMES`), tables by their ids, never by index.
* Split `PlayGame` into `NewGameState(options)` and `Play(GameState&)`; a `GameEnd::Load` in the step loop so save-load
  only adds the codec and the screen.
* No behaviour change except doors and lifts keeping their state across trips (scenario: open a door, leave, come back).

Unit tests: map state survives leave and re-enter; keys stable when a monster line is added before another.

Benefits: save-load (an L, not an L+), traps-secret-doors, cave-doors, path-hostility, reputation.

## As built

* `MapState {kills, provoked, picked, explored, movers}` (`src/world/map_state.h`), `GameState::maps` a `MapStates`
  (`std::map` by map name); `MapMemory` gone (`enterExplored`, `exploredGrid(maps, name)`). `FightState::enter` and
  `ForageState::enter` take the map's state, `store(MapState&)` writes it back; `EnterFight` is now `EnterMap`, and
  `StoreMap` (exploration.h) runs before every trip (a save will call it too).
* Movers: `moverKey` (sector and part, `gate:ceil`), `MapMovers::restore` / `store`; `LoadWorld` sets them from the
  map's state before the mesh is built and the arrival placed (`TakeTrip` gets `game.maps`). A mover on its way when
  the party left moves on from there on its return; a saved height is kept between its ends.
* Keys: `lineKey` / `groupKey` (`map_lines.h`): an optional `id KEY` on `monster` and `forage` lines (lower-case,
  digits, `_`; once per map and kind, a load error otherwise), else `row:N` (N counts every line of the row, those
  with an `id` too), `#i` the group's member (`rat:2#0`). `Monster::key` and `ForageSpot::key` are strings; the forage
  picks are a set of keys. Villagers: not by npc id alone (Pagirys has two `walker villager` lines) but by their walker
  line, `walker:villager:2` (`FightState::VILLAGER_KEY`). The rule: development.md, Saved data.
* `TurnMode` and the talk's pool `Rng` (seed 7) moved into `GameState` (`turn`, `talkRng`; `LinkScreens::setParty`
  takes it).
* `newGameState` (`src/rules/new_game.h`, GL-free, from a `NewGameStart`) and main's `NewGameState(session, party,
  start)`; `Play(session, game, world, status, loaded)` loads `game.mapDir` (with its movers) when no world is given;
  `GameEnd::Load` from `Exploration::load(state)` / `takeLoaded()`: main plays the loaded state next (nothing calls
  `load` until save-load).
* Tests: `tests/unit/game_state_test.cpp` (map state across leave and re-enter for kills, picks and a door; keys
  stable with a line added before; the `id` option's errors; `newGameState`); fight, forage, monsters and map-screen
  tests moved onto `MapState`. Scenario `tests/scenarios/solved/game-state-complete.txt`: the test dungeon's secret
  wall opened, out to test-region and back in, walked through (fails without the restore).
* Not done: `Character::skills` and `conditions` stay arrays by enum (only the save codec names them, by
  `SKILL_NAMES` / `CONDITION_NAMES`: the rule is written down). `Exploration::roundSeen_` (a turn round's start seen)
  stays in the exploration: a loaded turn-mode game makes every character ready again at its first frame.
