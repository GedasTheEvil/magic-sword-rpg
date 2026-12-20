# Exploration split: key action table, world update systems, HUD frame

Status: solved 2026-12-20. Was: draft 2026-12-20, size M, needs nothing first.

## Problem

`src/game/exploration.cpp` (979 lines, ~37 methods) is the file most drafts touch. It mixes input (`handle`, ~105
lines, CCN 80, a hard-coded key if/else chain), spell aiming, turn mode, use/look hints (`doorNear_`, `switchNear_`,
`plantNear_`), the per-frame world update (`updateWorld`, 67 lines, grows with each feature: rain, quests, buffs) and
HUD-frame assembly plus the scene (`draw`, 94 lines). `Parts` passes 16 references; `spellbook_` and `character_` are
special-cased 18 times beside `ScreenStack`. F5 is the debug respawn, but [save-load](../save-load.feature.draft.opus.md)
wants F5/F9 for quick save and load.

## Plan

* An `Action` enum plus one key table (key → action); debug keys behind a flag, off F5/F9. Unit test: no two actions
  share a key.
* `updateWorld` split into small systems (weather, quest checks, buff expiry, maxima), each a free function on
  `GameState` where it needs no GL; the sound parts go to [soundscape](../soundscape.tooling.draft.opus.md) if that is
  done first.
* HUD-frame assembly as its own function; spellbook and character screens through `ScreenStack` like the rest.
* Fix the stale `src/game/explore_input.h` reference (`screen.h:5`).
* No behaviour change except the debug respawn's key (say which in the commit and docs/testing.md).

Benefits: save-load (quick keys), free-shot, world-map (its key), reputation, every draft that adds a per-frame rule.

## Done

* Keys: `src/game/key_actions.h` (`Action`, `KEY_BINDINGS`, `actionOf`, `keyOf`); `Exploration::handle` passes a key
  to `act` (and `actMore`), the mouse to `mouse`; the scenario runner's use, attack, kill and respawn take their keys
  from the table. Debug rows (K, H, the respawn) only while `DEBUG_KEYS` (on). The respawn moved from F5 to F6.
  Unit tests (`key_actions_test.cpp`): no two actions share a key, none on a walk key, F5 and F9 free.
* `updateWorld`: a list of calls. GL-free systems in `src/rules/world_update.*` (`updateDown`, `questGoalsMet`,
  `endBuffs`, `followMaxima`; unit tests `world_update_test.cpp`); in `Exploration`: `updateObstacles`, `runWorld`,
  `updateWeatherSound` (the rain's loop left as is for soundscape), `fallAndWake`.
* `draw`: `drawView`, `easeGlare`, `followMinimap`, `hudFrame`. The spellbook and the character's screen: "no screen
  open" is `screens_.top() == nullptr` (the other screens take every event), the party bar's info boxes off while a
  screen `ownsInfo()` (the character's, the spellbook, the rest screen; was two flags). Left on the members: opening
  them (C, I, a portrait, the bar's button), the spellbook button's colour, the crosshair (hidden by these two only).
* `screen.h`'s stale `explore_input.h` reference fixed. Cognitive complexity: `handle` 67 and `updateWorld` 27 before,
  no function of the file above 10 after.
* Not done: `Parts`' 16 references stay (the draft named them as a problem, the plan's points ask nothing of them).
