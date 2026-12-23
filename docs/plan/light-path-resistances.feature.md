# Flat resistances of the Light path

Status: implemented 2026-12-24, waiting for the user's play-test. Was: draft 2026-12-13, size S, prio low, needs [character-stats-page](solved/character-stats-page.feature.md), [fight-damage-paths](solved/fight-damage-paths.tooling.md) first.

## Idea

From the character-stats-page refine (user, 2026-12-13): characters have six resistances (fire, air, water, earth,
poison, body); mind, spirit and dark have no resistance number. A character who takes the Christian orders' path (the
Light third tier, design.md Party) gets flat percentage resistances instead: 50% to mind, 20% to spirit, 15% to dark.

## Plan

* The class row of each Light tier 3 class carries the percentages (classes.tsv columns or a rule; implementer's
  choice); a hit of that school is cut by them (with the combat plan's damage rule).
* The Stats page shows them under the six resistances, only for a character who has them.

## Done

* The path choice is not in the game yet, and nothing here needs it: the percentages are the Light tier 3 rows' columns
  `resist_mind`, `resist_spirit` and `resist_dark` in classes.tsv, so whoever gets such a class has them. Until then only
  a script's `class` command makes one.
* Not saved: they follow the class at each load, so old saves need nothing.
* Gear and spells add nothing. They also lower the chance to catch a condition of the type (afraid, insane, paralysed:
  mind; cursed: spirit), as the six resistances do: the same function answers both.
* The Stats page is full: the three share one line under the six, and its lines are a little closer for such a character.
* No monster deals mind, spirit or dark damage yet ([monster-spells](monster-spells.feature.draft.opus.md)): that part
  is only unit-tested.

## Play-test

* `bin/game --play tests/play/light-path-resistances.txt`: Darius the Paladin's screen, Stats: under Body, Mind 50%,
  Spirit 20%, Dark 15%; the right button on one explains it. 4 (Eglė, a Magus): the same.
* 3 (Bruno, a Vaidila, the Dark path): only the six.
