# Alchemy: master potions (attack, damage, armour) and hardening an item

Status: draft 2026-12-22, size M, needs [alchemy-elements](solved/alchemy-elements.feature.md) first.

## Idea

Split from [alchemy-elements](solved/alchemy-elements.feature.md) (2026-12-22). The user, 2026-12-22: master potions
give resistances, an attack bonus or a damage bonus, as spells such as bless, heroism and shield do. A permanent potion
at expert or master hardens an item: 80 % protection from being broken compared with one not hardened.

## Plan

* **Buff potions**, rank master, 30 game minutes per power, on `Buff` as alchemy-elements' resistances: attack, damage,
  armour class, and one that gives two resistances. The mixes (each from two element essences or finished potions) and
  the amounts: the implementer's choice, amounts near the Bless spell's at the same power. Our own names. The same
  effect from a spell and a potion: the stronger counts.
* **Hardening**, rank master (the agent's choice of the two): dropped on a weapon, armour, ring or amulet as an oil is, used up,
  permanent. When a monster's hit would break the item, a hardened one stays whole 80 % of the time (a constant). A
  broken or already hardened item refuses, nothing lost. The info box says "Hardened"; saved, not hardened in old saves.
* design.md Alchemy and Broken items; unit tests: each row, the 80 % by the roll, the refusals, the save round trip.

## Play-test

* A play script with a master alchemist: brew and drink an attack potion: the bonus on the Stats page, gone after its time.
* Drop the hardening potion on a sword: its info box says "Hardened"; the ooze breaks it far less often.

## Waiting for it

* Plan [promotion-quests](promotion-quests.feature.md): the Herbalist's last lot, two different master potions,
  counts the `master` rows of `alchemy.tsv`: with two or more the quest can be finished. Take the sentence "nobody in
  this land teaches that hand today" out of Milda's offer (`quests.tsv`) then, and the test's check in
  `promotion_quests_test.cpp`.
