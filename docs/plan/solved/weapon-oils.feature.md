# Weapon oils: a dark mix on a weapon, extra damage of its element for a while

Status: solved 2026-12-22 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-20, size M, prio high, needs [alchemy-base](alchemy-base.feature.md) first.

## Idea

The user, 2026-12-20: an essence mixed with a dark potion gives something to put on weapons. The first: yellow (the
Essence of poison, a basic colour from fly agaric) + dark = Poison oil: for a few minutes the weapon also deals poison damage.

## Plan

* **Poison oil**: a potions.tsv row (not drinkable: drunk, it poisons as the Essence of poison does) and its
  `alchemy.tsv` row: yellow + dark, rank normal.
* **Applying**: hold the oil and click it onto a weapon (in the grid or worn on the doll): the oil is used up, the
  weapon is coated. A weapon that cannot be oiled (none yet; the fist has no weapon) refuses. A new coat replaces the
  old one.
* **The coat**: element (`DamageType`), extra damage (a base + a share of the oil's power, the implementer's
  numbers in the table), time left. Each hit with it adds that damage of that type, cut by the monster's resistance
  (`resistedDamage`, combat.h); the message line says it ("Darius hits Giant rat for 5 + 3 poison"). Bows and
  slings: the coat is on the weapon, every arrow or stone carries it.
* **Time**: a few minutes, MM-like (game time once plan time-of-day exists, play time till then; the
  implementer's number from the oil's power); the weapon's info box and a mark on its picture show the coat and the
  time left; it runs out with a message line.
* **Timed effects**: the timer this plan builds is the one plans [alchemy-elements](../alchemy-elements.feature.draft.opus.md) and [alchemy-grey](../alchemy-grey.feature.draft.opus.md)
  reuse for resistances, buffs and regeneration (or reuse a spell plan's, if one made it first).
* **Save**: a weapon's coat is new saved data: a new tag, none for old saves; the fixture in `tests/saves/`.
* design.md Alchemy and Combat: the rule. Unit tests: applying, replacing, the extra damage resisted and immune,
  the timer running out, the save round trip, an old save.

Built as: `src/rules/weapon_oils.*`; the coat is new fields at the end of the item lines (development.md, Save games), no
new tag. The time is the game clock's, as the buffs' (`Buff::until`): alchemy-elements and alchemy-grey can use `Buff`
for a character's timed effect. The message is the damage enchantments' form.

## Play-test

* `bin/game --play tests/play/weapon-oils.txt`: Darius's screen. Drop a Poison oil on the sword in his hand: "Darius
  coats the Sword with the Poison oil", a green drop on it; the right-click shows the damage and the time left.
* The other on the bow in the grid: the same. Beside the weapon, on the body: drunk, poisoned.
* Escape, hit the clay figure in front: "Darius hits Clay figure for 9: 5 physical (50 % resisted), 4 poison" (a blow that
  kills says the death alone). The ooze to the north: immune to both.
* Wait or rest (about 3 real minutes): "The poison on Darius's Sword wears off".
* 2 (Rūta): the Essence of poison dropped on the Dark potion brews a Poison oil.
