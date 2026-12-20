# All mutable game state in GameState, saveable keys, new game vs play split

Status: draft 2026-12-20, size M, needs nothing first.

## Problem

`GameState` (`src/rules/game_state.h`) is the right aggregate, but [save-load](save-load.feature.draft.opus.md) cannot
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
  villagers by their npc id. Rule in [development.md](../development.md): saved data names enums by their names
  (`SKILL_NAMES`, `CONDITION_NAMES`), tables by their ids, never by index.
* Split `PlayGame` into `NewGameState(options)` and `Play(GameState&)`; a `GameEnd::Load` in the step loop so save-load
  only adds the codec and the screen.
* No behaviour change except doors and lifts keeping their state across trips (scenario: open a door, leave, come back).

Unit tests: map state survives leave and re-enter; keys stable when a monster line is added before another.

Benefits: save-load (an L, not an L+), traps-secret-doors, cave-doors, path-hostility, reputation.
