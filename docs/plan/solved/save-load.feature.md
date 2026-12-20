# Save and load: slots, quick save, the first save format

Status: solved 2026-12-20 (play-tested by the user). Was: implemented 2026-12-20, waiting for the user's play-test. Was: draft 2026-12-18, size L, needs [main-menu](main-menu.feature.md), [game-state-complete](game-state-complete.tooling.md), [exploration-split](exploration-split.tooling.md) first.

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

## Done

* Format: `src/rules/save_game.*` (GL-free), text, a tagged line per thing (tab-separated fields), the head first
  (`MAGIC-SWORD-SAVE 1`, name, map, title, times, portraits, `head-end`), `END` last. Saved: the whole party (every
  character's stats, skills by name, conditions with their start, resistances, items worn by doll position and in the
  grid with enchantment, amount and identified flag, awards, spells, quick spell, buffs), purse, food, quests, what the
  shops sold, party buffs, the selected one, the map (by name: found in its group on load), place and look, the clock,
  the play time (new `GameState::played`), every map's state (kills, provoked, forage picks, explored grid as runs,
  movers) and the talk's random stream (`Rng::raw`). Not saved: the living monsters (back at their places, the kills
  kept), missiles, recoveries, turn mode, the fall, the forced sky. No chests exist yet: the "opened chests and taken
  items" are the forage picks and looted corpses; a chest plan adds its own tag.
* Old saves: an unknown tag is skipped (logged), a missing one keeps its default; an item, spell, award or quest the
  tables lack is dropped with a warning; a class unknown, a bad number, a member or the map missing, a cut file
  (no `END`) refuse the save with a reason, never a crash. Fixture `tests/saves/v1.sav` and its loading test; the
  rule in development.md (Save games) and AGENTS.md.
* Slots: `src/rules/save_slots.*`: ten `slotN.sav` and `quicksave.sav` with a `.png` picture beside each in
  `$XDG_DATA_HOME/magic-sword-rpg/saves/` (else `~/.local/share/...`; a scenario run's `tests/out/<name>/saves/`,
  emptied at its start); written through a temp file renamed over the old one. Load lists the used ones newest first
  (a broken one last, "Can't load", not selectable), Save all ten in order.
* Menu: Load enabled at the title and in the game, Save in the game while the party is up. Slots page: rows left;
  the focused slot's picture (the view when saved, grabbed before the menu or bar is drawn), name, map with game day
  and clock, play time and date, the party's portraits right. Save asks a name (default "<map title> <date time>", or
  the slot's old name; typed, up to 30 letters) and asks before overwriting; after saving the main page again, nothing
  unsaved. New game, Exit and Load ask "Unsaved progress is lost" only with more than 3 s of play since the last save
  or load (`unsavedProgress`). A load that fails stays on the Load page saying why.
* F5 quick saves (not while the party is down: "Can't save now"), F9 quick loads with no question ("No quick save"
  without one); fixed keys, also in a release.
* Tests: `save_game_test.cpp` (round trip writes the same file again, head, old save missing tags, newer tags skipped,
  unknown rows dropped, broken files refused, the fixture, slot order and names, safe write, unsaved rule),
  `main_menu_test.cpp` (Load and Save pages, name typing, overwrite and unsaved questions, layout), scenario
  `tests/scenarios/solved/save-load.txt` (F5 / F9, the menu's Save then Load, the title's Load after a New game).

## Play-test

* `bin/game --play tests/play/save-load.txt`: pick a plant (or kill and loot a monster), Escape, Save, slot 1, type a
  name, Enter: back on the menu; Exit: no question.
* `bin/game`, Load: slot 1 first, its picture and the party's faces; Enter: same place, same party, the plant still
  picked.
* F5, walk away, F9: back at the quick-save spot. Escape, New game right away: no question; walk a while first: it
  asks.
