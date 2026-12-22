# Magic: the expert-rank spells

Status: draft 2026-12-15, size L, prio high, needs first: [magic-normal-spells](solved/magic-normal-spells.feature.md). On hold: unrefined: the expert spell list is incomplete.

Unrefined, incomplete: only a few spells are decided; the rest of the expert list, per school, is still to be refined
with the user, school by school as in magic-normal-spells. Do not implement before that.

## Idea

The expert-rank spells of the elemental and self schools (learned with the school's skill at expert rank, from
books and rune stones: design.md open question 1). Casting, mana, recovery, `spells.tsv` and the per-rank numbers come
from magic-normal-spells. Light and Dark: later, not here.

## Plan

* Decided so far (the user, 2026-12-15):
  * **Water Walk** (water): the party walks over deep water. It answers design.md's water walking "if ever": yes.
    Cost, length and rank effects: to refine.
  * **Air Resistance** (air): as Fire Resistance (magic-normal-spells), for air: 2 mana, the whole party, per air
    skill level 2 at expert, 3 at master, 5 at grandmaster (no normal rank); lasts 1 game hour per level. Cost and
    numbers: to confirm.
  * **Earth Resistance** (earth): as Air Resistance, for earth.
  * **Cure Poison** (body): cures poisoned. Rune stones teach it too (design.md open question 1). Cost and rank
    effects: to refine.
  * **A ring of fire round the party** (fire; the user, 2026-12-22; as MM6's Ring of Fire, the name to be our own):
    every monster within the spell's radius takes fire damage, flyers too, through all walls (design.md Magic,
    Walls); the party is not hurt. As Tremor's code (`castTremor`), without its flyer exception. Name, cost, radius
    and damage per rank: to refine.
* To refine: the rest of the expert spells of fire, air, water, earth, spirit, mind and body.

## Play-test

* To write once the spell list is refined.
