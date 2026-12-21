# A mail hauberk: one armour item per armour skill

Status: draft 2026-12-13, size S, prio low, needs nothing first.

## Idea

The user, 2026-12-13: for now one item per skill is enough; the full armour, weapon and item refinement comes later.
Every weapon skill has an item (dagger, sword, axe, spear, mace, staff, bow, sling), and light (leather armour), heavy
(plate armour) and shield have one; medium (MM's chain) has none.

## Plan

* armour.tsv: `mail_hauberk`, "Mail hauberk", body, skill `chain` (`medium` once character-skills-page's rename is in,
  whichever lands first), armour between leather's 6 and plate's 16 (10), value between theirs (120).
* Its paper doll layer and inventory picture as the other body armour: a `mail_hauberk` kind in
  `tools/blender/models/paper_doll.py` (riveted rings over the body, knee-long, short sleeves), rendered with
  `tools/paper_doll.py` (doll_offset written by it); `media/textures/inventory/mail_hauberk.png`.
* Placed in the game: one in the default party's items (party_default.tsv, a character with the skill, e.g. the
  Fighter's or Missionary's grid) so it can be tried on.
* Tests: the tables' validator passes; a unit test that every armour skill and weapon skill has at least one item
  (it guards this rule); a scenario `shot` of the doll wearing it.

## Play-test

* `bin/game`: I, the mail hauberk in a grid; worn by a character with the skill, it shows on the doll and the armour
  number rises; a character without the skill is refused.
