# Party creation screen

Status: solved 2026-12-13 (play-tested by the user). Was: implemented 2026-12-11, waiting for the user's play-test. Was: draft 2026-12-11, size M, needs [party-ui](party-ui.feature.md) first.

## Idea

From the party-stats grill (2026-12-11): the four characters are made at the start, MM7's way
([design.md](../../design.md#party)). party-stats ships the rules and a default party; this is the screen.

## Plan

* A screen before the game (the shared look of `ui_draw`): per character a portrait (any of the 8, plan portraits), a name, a class; the
  class's base attributes and the bonus point pool to spread (party-stats' creation rule); the two fixed starting
  skills and two picked from the class's list.
* Preset with the default party: "accept" starts at once.
* Unit tests for the screen's state (points left, a pick allowed or not) through the party-stats rules.

## Decisions (implementer, 2026-12-11)

* `bin/game` with no play flag starts on the screen; any flag that starts somewhere in the game (`--map`, `--at`,
  `--entrance`, `--yaw`, `--pitch`, `--character`, `--skill`, `--use`, `--shot`, `--party-dump`) or `--quick` skips it
  (the default party), so `make shot` and the other plans' play commands reach their feature as before. `--create`
  shows it even so (with `--shot`: a shot of it).
* `Character::portrait` is a number, 0 to `PORTRAITS - 1` (8), agreed with plan portraits; party_default.tsv's
  `portrait` column is optional (none: the row's place). Until plan portraits paints the faces, eight of the
  class-and-sex placeholders stand for them (`PORTRAIT_PICTURES`, party_hud.h).
* Accept needs what `creationErrors` needs, now also a name; unspent bonus points are allowed. Refused, the first reason
  shows in red, Accept's tooltip lists them all.
* A class change sets the new class's base attributes and keeps the picks on its list (the rest filled from it), so the
  character still follows the rule. Reset brings the shown character's preset back.
* A place's starting items (party_default.tsv) stay with it, whatever class is made there.
* Names: printable ASCII, up to 14 letters (the font has no others yet). Escape on the screen ends the game.

## Play command

`bin/game --size 1280x720` (any window size; no other flag, or the screen is skipped)

## Play-test

* `bin/game`: the creation screen, the default party preset; Enter (or Accept) starts at once with Darius, Ruta,
  Gintaras, Egle as before.
* Click Ruta's card: change her class with the arrows, spread the points with - and +, unpick a skill: Accept is
  refused with the reason in red; pick another, Accept: the party bar shows her new class and portrait (tooltip).
* Click a name's field, type a new name (Backspace erases, Enter ends): the party bar's initial and tooltip show it.
* Step a portrait with its arrows: two members may share one.
