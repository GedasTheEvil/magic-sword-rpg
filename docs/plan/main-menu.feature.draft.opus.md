# Main menu: new game, options, exit

Status: draft 2026-12-14, size M, needs nothing first.

## Idea

The game starts on a main menu instead of the party-creation screen, MM's way: New game, Load, Save, Options,
Credits, Exit. Escape in the game (with no screen open) opens it over the paused world instead of quitting.

Split (the user, 2026-12-18): Save and Load ship greyed out, turned on by plan
[save-load](save-load.feature.draft.opus.md) (the first save format); Credits ships greyed out, turned on by plan
[credits](credits.feature.draft.sonet.md).

Port what fits from dungeon-crawl (read-only, say which plan): `keyboard-menus`, `settings-ini` (both in its
`docs/plan/solved/`).

## Plan

* Menu screen: full screen in the shared look (`ui_draw.h`, [ui.md](../ui.md): granite buttons, the game's name as a
  title over a still of the village); mouse and keyboard (arrows, Enter, Escape back). Started from the title: New
  game, Load, Save, Options, Credits, Exit. Opened in the game by Escape: Resume first; the world paused
  (time-of-day's clock stops too, once it exists).
* Load, Save and Credits: shown greyed out (not selectable, skipped by the arrows) until their plans; the menu's
  items carry an enabled flag so those plans only flip it.
* New game: the party-creation screen (plan party-create), then the start map; in the game, asks first ("Lose
  unsaved progress?"; always, until save-load tracks unsaved progress).
* Options: written to `settings.ini` in the user's config dir (dungeon-crawl's settings-ini): sound and music
  volume, mouse sensitivity, invert mouse, window or full screen, resolution, brightness (`src/render/brightness.h`,
  already there), UI scale; Apply / Back. Command-line flags still win over the file.
* Exit: at the title quits; in the game asks first (as New game), then quits.
* Play flags that skip the menu (scenario runner, `--play`, `--shot`) keep starting straight in the game.
* Unit tests: the settings file's parse and defaults, the menu's item list in each state (title vs in game, the
  greyed items skipped by the arrows).

## Play-test

* `bin/game`: the main menu shows, Load, Save and Credits greyed; New game goes to party creation, then the village.
* In the game, Escape: the menu over the paused game; Resume goes back; Exit asks, then quits.
* Options: change the volume and brightness, restart: they stay.
