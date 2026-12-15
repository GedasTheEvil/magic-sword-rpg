# Monster info screen: right-click any monster

Status: solved 2026-12-15 (play-tested by the user). Was: implemented 2026-12-15, waiting for the user's play-test. Was: draft 2026-12-14, size M, needs [monster-resistances](../monster-resistances.feature.md) first.

## Idea

The user, 2026-12-14: right-clicking (holding) any monster in the view shows its info screen, as Might and Magic 8
does (reference: `docs/plan/references/mm8-monster-info.jpeg`, not in git). Villagers are monsters too (design rule:
whatever walks outside can be killed), so a walker shows it as well; it replaces the walker's right-click tooltip
(removed in plan village-walkers' play-test round 1).

The reference: a framed panel over the view while the button is held. The monster's name on top with its health bar
under it; on the left a picture of the monster on a dark square, "Effects" under it (its conditions: slowed, asleep,
...); on the right its numbers: Hit Points, Armor Class, Attack, Damage, Spell, then Resistances (Fire, Air, Water,
Earth, Mind, Spirit, Body, Light, Dark, Physical). Unknown values show "?". The status line under the view names it.

## Plan

* Right button held on a monster (the pick the click already uses, `Fight`'s and `Villagers::pick`): the screen shows
  until the button is let go, the game does not pause (MM's way: it does in MM8's turn mode only). Any monster: the
  placed ones, villagers, a corpse (its name, "dead").
* The panel in the game's one look (`src/render/ui_draw.h`, [ui.md](../../ui.md)): title, a health bar (current over
  max, its colour by share as the party's), the picture, Effects, the numbers in two columns as the reference.
* The picture: the monster's model drawn live in the panel, its idle (or move) clip, lit as the model viewer does it
  (the journal's photo draws a model the same way: `AnimatedModel::Show` with a style), turning slowly or facing the
  viewer. No pre-rendered portraits.
* The numbers from its `monsters.tsv` row (hp, armour, attack, damage dice, the resistances by element; this game's
  elements, not MM8's list) and its live state (health, conditions).
* What the party knows: MM shows "?" until the party's Identify Monster skill (MM6-8: a misc skill, by rank: name and
  hp; armour and attack; damage and spells; resistances) is good enough. Open question for the user: add such a skill
  (`party_tables`, design.md Party), or show everything always for now.
* Unit tests: the panel's layout (rects inside the canvas, the columns fit the longest label), the shown values by
  knowledge (with the skill, if added), a pick on a walker and on a corpse opens it.

## Done

* The user's answer to the open question (2026-12-15): show every value now; the skill is its own draft,
  [identify-monster](../identify-monster.feature.draft.opus.md).
* `src/rules/monster_info.*`: the values (hit points now / max, armour class, attack, damage, spell "None" until
  plan monster-spells; the resistances in MM8's order, this game's eleven types, "Immune" at 100 %); effects "Dead"
  and "Afraid" (fleeing) until plan monster-conditions brings more.
* `ui::monsterInfoLayout` (src/core/dialog_layout.*): MM8's parts, two columns right (numbers; resistances).
* `src/game/monster_info_view.*`: the box, the model drawn live in its own viewport (the model viewer's light),
  turning 30 degrees a second; `Fight::showPortrait`, `Villagers::showPortrait`.
* `Exploration::holdMonsterInfo`: a right press on the view picks a monster or a corpse (`FightState::pick`), else a
  walker (`Villagers::pick`); none: the right button looks around as before. Let go: it closes. The scenario field
  `screen` reads `monster` while it shows.
* Tests: `tests/unit/monster_info_test.cpp` (values, a villager's name, a corpse, the layout), the scenarios
  `monster-info` (the ooze, then its corpse) and `monster-info-villager`.

## Play-test

* `bin/game --play tests/play/monster-info.txt`: hold the right button on the ooze: the box with its name, health
  bar, the turning model and its numbers ("Immune" to physical and poison); let go: it closes. Walk to the clay
  figure or the rats (east) and do the same; kill one (Q, or K) and hold it on the corpse: "Dead".
* `bin/game --play tests/play/monster-info.villager.txt`: the same on old Butrimas: his name, the villager's numbers.
* The right button elsewhere on the view still looks around.
