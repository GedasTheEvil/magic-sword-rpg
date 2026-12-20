# Save and load: slots, quick save, the first save format

Status: draft 2026-12-18, size L, needs [main-menu](solved/main-menu.feature.md), [game-state-complete](game-state-complete.tooling.draft.opus.md), [exploration-split](exploration-split.tooling.draft.opus.md) first.

## Idea

Split from main-menu (the user, 2026-12-18): the menu ships with Save and Load greyed out; this plan turns them on.
It brings the game's first save format, so from this plan on old saves must keep loading (AGENTS.md, Save games).

Port what fits from dungeon-crawl (read-only, say which plan): `save-load-safety`, `quick-save`, `autosave`,
`old-saves-load` (all in its `docs/plan/solved/`).

## Plan

* Save and Load in the main menu enabled: Load at the title and in the game, Save in the game only (greyed at the
  title: nothing to save).
* Slots (proposal 10) in the user's data dir (`saves/`, beside `saves/recordings/` from plan scenario-runner), each a
  name (the player's, default map + date), the map, the play time, a small screenshot and the party's portraits.
  Load lists them newest first; Save asks before overwriting a slot. A quick save (F5) and quick load (F9) slot.
* Save format: text, tagged (one tag per thing saved, so a later tag gets a default in old saves; dungeon-crawl's
  rule, plan old-saves-load there), a version line. Saved: the party (characters, stats, skills, items worn and in
  the grid with their identified flag and rolled amounts, gold, awards), the map and position, the facing, the
  movers' state (plan map-movers), opened chests and taken items, the play time. What later plans add (monsters
  alive, NPC state, quests, the clock) gets its own tag in that plan. Written to a temp file and renamed (no torn
  save on a crash; dungeon-crawl's save-load-safety); a broken file shows "can't load" in its slot, never a crash.
* Unsaved progress: the main menu's New game and Exit ask "Lose unsaved progress?" only when there is some (since
  the last save or load); main-menu asks always until this plan.
* AGENTS.md Save games: the first format has shipped (the rule now applies).
* Unit tests: the save round trip (save, load, equal party and world state), an old save missing a tag loads with
  the default, a broken file is refused cleanly, the slot list order, the unsaved-progress flag.

## Play-test

* `bin/game`, New game; walk somewhere, open a chest, Escape: Save into a slot; Exit (no question, just saved).
* `bin/game` again, Load the slot: same place, same party, the chest still open.
* F5, walk away, F9: back at the quick-save spot.
