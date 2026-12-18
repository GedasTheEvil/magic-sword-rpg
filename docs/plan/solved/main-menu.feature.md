# Main menu: new game, options, exit

Status: solved 2026-12-18 (play-tested by the user). Was: implemented 2026-12-18, waiting for the user's play-test. Was: draft 2026-12-14, size M, needs nothing first.

## Idea

The game starts on a main menu instead of the party-creation screen, MM's way: New game, Load, Save, Options,
Credits, Exit. Escape in the game (with no screen open) opens it over the paused world instead of quitting.

Split (the user, 2026-12-18): Save and Load ship greyed out, turned on by plan
[save-load](../save-load.feature.draft.opus.md) (the first save format); Credits ships greyed out, turned on by plan
[credits](../credits.feature.draft.sonet.md).

Port what fits from dungeon-crawl (read-only, say which plan): `keyboard-menus`, `settings-ini` (both in its
`docs/plan/solved/`).

## Plan

* Menu screen: full screen in the shared look (`ui_draw.h`, [ui.md](../../ui.md): granite buttons, the game's name as a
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

## Implemented

* Settings: `src/core/settings_ini.*` (dungeon-crawl's settings-ini, cut to this game's keys), the file
  `$XDG_CONFIG_HOME/magic-sword-rpg/settings.ini` (else `~/.config/...`); `--size` and `--no-sound` win; a scenario run
  and a shot neither read nor write it. Music volume is kept and passed to the mixer, though no music plays yet.
* Menu rules: `src/rules/main_menu.*` (the items with their enabled flags `LOAD_ENABLED`, `SAVE_ENABLED`,
  `CREDITS_ENABLED`; focus, pages, layout, keys, clicks); view, in-game screen, title loop: `src/game/main_menu_view.*`.
  Keys: arrows (or WASD), Enter (or Space), Escape (or Backspace) back. Apply keeps the Options page open (the change
  seen at once), Back drops what was not applied.
* The still: `media/textures/ui/title.png`, shot by `tools/textures/title.sh`.
* `main.cpp`: title, creation, game in a loop; the in-game New game ends the game and starts the creation again (the
  first region's start, the start flags dropped); Escape on the creation screen returns to the menu.
* `--menu` (a shot of the title menu: `bin/game --menu --shot FILE.png`), scenario setup `party menu`, screens `title`
  and `menu`. Brightness (`render/brightness.h`) is now applied every frame.
* Left out: the UI scale, its own plan [ui-scale](../ui-scale.feature.draft.opus.md) (every UI part sizes itself to the
  window's height; a scale touches all of them).
* Tests: `tests/unit/settings_ini_test.cpp`, `tests/unit/main_menu_test.cpp`; scenarios `main-menu`,
  `main-menu-new-game`.

## Play-test

* `bin/game`: the main menu over the village's still, Load, Save and Credits greyed (the arrows skip them); New game goes
  to party creation (Escape there: the menu again), then the village.
* In the game, Escape: the menu over the paused, darkened game, no party bar; Resume goes back; New game and Exit ask
  (No focused), Yes on Exit quits.
* Options: change the volume, brightness and mouse sensitivity, Apply (seen at once), restart: they stay
  (`~/.config/magic-sword-rpg/settings.ini`). Resolution and full screen change the window.
