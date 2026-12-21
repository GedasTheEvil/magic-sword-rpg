# Flat resistances of the Light path

Status: draft 2026-12-13, size S, prio low, needs [character-stats-page](solved/character-stats-page.feature.md), [fight-damage-paths](solved/fight-damage-paths.tooling.md) first.

## Idea

From the character-stats-page refine (user, 2026-12-13): characters have six resistances (fire, air, water, earth,
poison, body); mind, spirit and dark have no resistance number. A character who takes the Christian orders' path (the
Light third tier, design.md Party) gets flat percentage resistances instead: 50% to mind, 20% to spirit, 15% to dark.

## Plan

* The class row of each Light tier 3 class carries the percentages (classes.tsv columns or a rule; implementer's
  choice); a hit of that school is cut by them (with the combat plan's damage rule).
* The Stats page shows them under the six resistances, only for a character who has them.

## Play-test

* A Light tier 3 character's Stats page shows Mind 50%, Spirit 20%, Dark 15%; a Dark one shows none.
