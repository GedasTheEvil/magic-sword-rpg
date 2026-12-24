# A mail hauberk: one armour item per armour skill

Status: solved 2026-12-24. Was: implemented 2026-12-24, waiting for the user's play-test. Was: draft 2026-12-13, size S, prio low, needs nothing first.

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

## Done

* `mail_hauberk` (armour 10, 120 gold, `medium_armour`, 4 x 5 cells), its builder in `paper_doll.py`: darker rings than
  the Leitis's mail, a linen edge at the neck, sleeves and hem, a belt. The hem ends just above the knee, so that the
  picture is five cells tall, not six.
* Not in party_default.tsv: its items are empty since 2026-12-16 (the user). It is medium armour's `start_item`
  instead, as leather and the shield are theirs: a new character who picks the skill has one.
* Sold (the agent's choice) by Reinhold in Ritterburg (2) and Kuzma in Belozersk (1). No one taught medium armour:
  Kuzma does now, in place of axe (Kęstas in Kernavė teaches that), so that Trade stays on his first page. For the same
  reason Reinhold's lessons are now written out (crossbow, heavy armour, shield, as before), without medium armour.

## Play-test

* `bin/game --play tests/play/mail-armour-item.txt`: 3, I: Bruno drags the mail hauberk onto his figure, it shows
  there and his armour class rises (Stats). 4: Eglė is refused ("has no Medium armour skill").
* Space: Kuzma sells a hauberk and teaches Medium armour for 200.
