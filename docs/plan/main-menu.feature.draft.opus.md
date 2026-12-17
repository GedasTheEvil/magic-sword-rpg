# Main menu: new game, load, save, credits, options, exit

Status: draft 2026-12-14, size L, needs nothing first.

## Idea

The game starts on a main menu instead of the party-creation screen, MM's way: New game, Load, Save, Options,
Credits, Exit. Escape in the game (with no screen open) opens it over the paused world instead of quitting. It brings
the game's first save format, so from this plan on old saves must keep loading (AGENTS.md, Save games).

Port what fits from dungeon-crawl (read-only, say which plan): `keyboard-menus`, `settings-ini`, `save-load-safety`,
`quick-save`, `autosave`, `credits-second-section` (all in its `docs/plan/solved/`).

## Plan

* Menu screen: full screen in the shared look (`ui_draw.h`, [ui.md](../ui.md): granite buttons, the game's name as a
  title over a still of the village); mouse and keyboard (arrows, Enter, Escape back). Started from the title: New
  game, Load, Options, Credits, Exit (Save greyed out: nothing to save). Opened in the game by Escape: Resume first,
  Save enabled; the world paused (time-of-day's clock stops too, once it exists).
* New game: the party-creation screen (plan party-create), then the start map; in the game, asks first ("Lose
  unsaved progress?").
* Save and Load: slots (proposal 10) in the user's data dir (`saves/`, beside `saves/recordings/` from plan
  scenario-runner), each a name (the player's, default map + date), the map, the play time, a small screenshot and
  the party's portraits. Load lists them newest first; Save asks before overwriting a slot. A quick save (F5) and
  quick load (F9) slot.
* Save format: text, tagged (one tag per thing saved, so a later tag gets a default in old saves; dungeon-crawl's
  rule, plan old-saves-load there), a version line. Saved: the party (characters, stats, skills, items worn and in
  the grid with their identified flag and rolled amounts, gold, awards), the map and position, the facing, the
  movers' state (plan map-movers), opened chests and taken items, the play time. What later plans add (monsters
  alive, NPC state, quests, the clock) gets its own tag in that plan. Written to a temp file and renamed (no torn
  save on a crash; dungeon-crawl's save-load-safety); a broken file shows "can't load" in its slot, never a crash.
* Options: written to `settings.ini` in the user's config dir (dungeon-crawl's settings-ini): sound and music
  volume, mouse sensitivity, invert mouse, window or full screen, resolution, brightness (`src/render/brightness.h`,
  already there), UI scale; Apply / Back. Command-line flags still win over the file.
* Credits: a scrolling page: the team, "inspired by Might and Magic" (design.md's Pillars, the only mention), the
  tools and their licences (MPFB2 and the MakeHuman CC0 asset packs, Blender, SDL, fonts, sounds), read from a text
  file (`content/credits.txt`) so the plans that add assets add their lines. It ends with the notice (the user,
  2026-12-17; game-lore.md): all names and the story are fictional, any likeness to real people or events a
  coincidence.
* Exit: asks when in the game with unsaved progress, then quits.
* Play flags that skip the menu (scenario runner, `--play`, `--shot`) keep starting straight in the game.
* Unit tests: the save round trip (save, load, equal party and world state), an old save missing a tag loads with
  the default, a broken file is refused cleanly, the settings file's parse and defaults, the menu's item list in
  each state (title vs in game).

## Play-test

* `bin/game`: the main menu shows; New game goes to party creation, then the village.
* Walk somewhere, open a chest, Escape: the menu over the paused game; Save into a slot; quit by Exit (no question,
  just saved).
* `bin/game` again, Load the slot: same place, same party, the chest still open.
* Options: change the volume and brightness, restart: they stay. Credits scroll and go back.
