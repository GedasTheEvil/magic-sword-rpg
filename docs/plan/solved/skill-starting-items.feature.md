# Starting items by the skills picked at creation

Status: solved 2026-12-16 (play-tested by the user). Was: implemented 2026-12-16, waiting for the user's play-test. Was: draft 2026-12-13, size M, needs nothing first.

## Idea

From the user (2026-12-13): a character's starting items follow the skills chosen at creation, MM7's way. Pick the
staff skill: start with a staff. Pick shield: start with a shield. Today a place's starting items (party_default.tsv's
`items`) stay with it whatever class and skills are made there ([design.md](../../design.md#party), plan party-create),
so a Warrior remade as a Seer still carries a sword and plate.

## Plan

* A table of a skill's starting item: `skill` → `item` (an id from `content/tables/items/`), e.g. a column in
  `skills.tsv` or a small `starting_items.tsv`. Weapon skills: dagger → dagger, sword → sword, axe → axe, spear →
  spear, mace → mace, staff → staff, bow → bow, sling → sling. Armour: leather → leather_armour, shield →
  round_shield, chain → the mail item once plan [mail-armour-item](../mail-armour-item.feature.draft.opus.md) adds it
  (until then none). Skills with no row give nothing (misc; magic until it exists, see Decisions).
* Rule (GL-free, `rules/character.*` next to `giveStartingItems`): a made character gets the item of each of its four
  starting skills (the two fixed by the class and the two picked), one each, placed in its grid like today's items.
  The table's loader checks every item id exists (an error, like party_default.tsv's).
* Equipped or in the grid: put each on the doll when its slot is free and the character may wear it (the equip rule
  of the inventory screen), else in the grid. Implementer's choice if equipping turns out hard; say which.
* party_default.tsv: drop from its `items` what the skill rule now gives (Darius's shield-skill shield, Egle's staff,
  ...); keep the extras that are not skill items (potions, reagents, the crypt key, the magic ring and amulet, the
  knight's plate). Those extras stay with the place, as now.
* The creation screen: the items follow the skills at Accept (no preview needed on the screen).
* Unit tests: a pick of staff gives a staff, a pick of shield a round shield, a skill with no row nothing, a fixed
  skill's item too, an unknown item id in the table is an error.
* design.md Party: replace "A place's starting items stay with it, whatever class is made there" with the new rule.

## Decisions (user, 2026-12-13)

* The two fixed class skills give their items too, like the two picked.
* Spell skills give a starter item too, once magic exists (the book or rune stone of the school's cheapest spell, plan magic-normal-spells, which adds the school's rows to this table). Until then they give nothing.

Open point (implementer's choice, warn when reporting): after plan character-skills-page's rename
(leather/chain/plate → light/medium/heavy) the table's skill ids follow it.

## Play-test

* `bin/game --play tests/play/skill-starting-items.txt`: make Ruta a Warrior, pick shield and spear, Accept; open her
  character screen (I): a sword, leather armour, a round shield and a spear in the grid, nothing worn (the user
  2026-12-16: the starting items in the inventory, not worn).
* Make a character who picks alchemy: a Healing potion in its grid.
* Accept the default party instead: only the skills' items (round 1: the extras gone): Darius a sword, leather armour
  and a round shield; Egle (dagger, fire, air, identify item) a dagger and her first spells' books, no staff, ring or
  potion.

## Implementation notes

* A `start_item` column in skills.tsv (optional); medium_armour and the schools have none yet.
* Alchemy: a healing potion (round 2, MM's red potion). The other choice, an empty bottle and a red reagent, waits
  for the mixing rules (design.md, open question 4): no bottle item and no mixing yet.
* In the grid, never worn (the user 2026-12-16, after the first version equipped them). party_default.tsv's `items`
  are all empty (round 1): the plate, the keys, the potions, the ring and Egle's staff are gone.
* The item id check is in `giveSkillItems` (an error `skills.tsv:LINE: start_item: ...`, run by bin/tablecheck and the
  game start), not the table loader, which has no item table. The schools' starter books already exist (plan
  magic-normal-spells); not in this table.

## Play-test feedback

### Round 1 (2026-12-16)

- [x] the party_default.tsv items unrelated to the skills are still added, remove them

### Round 2 (2026-12-16)

- [x] alchemy gives nothing: it should give a red potion, or an empty potion and a red reagent to mix
