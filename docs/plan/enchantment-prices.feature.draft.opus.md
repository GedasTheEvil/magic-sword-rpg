# Enchantment prices: gold added by the bonus, regeneration and magic-school enchantments

Status: draft 2026-12-29, size M, needs nothing first.

## Idea

The user, 2026-12-29: enchantments add very little to the price now (`price_factor`, mostly 1.5 times the item's value: +15 gold on a 30 gold ring,
whatever the bonus). MM7's rule instead: an enchantment adds gold, by what it gives.

## Decided (the user)

* Each point of an attribute, hit points, armour or spell points adds 100 gold: +10 hit points add 1000.
* The best elemental enchantments add 2000.
* Regeneration of health or of mana adds 3000.
* "of <school> Magic" adds 4000. It raises the skill in that school by half its points, rounded down.

## The prices

| Enchantment | Adds | Today's amounts, so |
|---|---|---|
| attributes, small (1d5) | 100 a point | 100 to 500 |
| attributes, great (2d5+5) | 100 a point | 700 to 1500 |
| hit points, spell points (2d5) | 100 a point | 200 to 1000 |
| armour (1d4+1; Stone Walls 2d4+5) | 100 a point | 200 to 500; 700 to 1300 |
| resistances (2d5+5) | 100 a point (the agent's: not named by the user) | 700 to 1500 |
| elemental damage, three tiers (the agent's below the best) | 500, 1000, 2000 | today only 1d6: 500 |
| regeneration of health, of mana (new) | 3000 | |
| of <school> Magic (new) | 4000 | |

## Plan

* **The rule**: in `enchantments.tsv` `price_factor` goes; two columns come, `price` (flat gold) and `price_per_point` (times the rolled amount), exactly one
  of them set, checked by the table reader. `itemValue` (item.cpp) becomes the row's value plus that. Everything else reads `itemValue`: shop prices, sales, the info box.
* **Elemental tiers**: today each of fire, water, air and earth has one row, 1d6. Add two each: 2d6 at levels 4 to 6, 3d6 at 5 to 6, with names of their own.
* **Regeneration**: effects `regen` and `regen_mana`, one row each, worn, levels 5 to 6: 1 point every 10 game minutes (`REGEN_MINUTES`), as the
  regeneration potions. `regenerate` (afflictions.h) takes the strongest of several buffs; a worn item counts as one more, so two items or an item and a potion do not add up.
* **Magic schools**: an effect per school, worn, levels 5 to 6: fire, air, water, earth, spirit, mind, body. Light and dark come with plan
  [magic-light-dark](magic-light-dark.feature.draft.opus.md). The bonus is floor(level / 2) of the skill's own level (7 gives +3), nothing for one who lacks the skill.
  `Character::skill()` already adds `skillBonus` (the class's, plan tier3-perks): the worn one goes in beside it, computed from the bare level, not saved. Two
  items of one school do not add up. Teachers, rank requirements and the skill points' cost go by the bare level: check their readers.
* **Repair**: the difficulty is `itemValue` over 30, so +10 hit points would add 34 and a school 134: nobody but a grandmaster could mend an enchanted
  item. Take the base row's value alone (the agent's choice): the enchantment then no longer matters. Mending in a shop stays a share of the full value.
* **Unidentified** items sell by the base value, halved: unchanged, and identifying first now pays far more.
* **Magic shop**: its six enchanted pieces roll any enchantment that starts at level 3 or below, the great attributes among them, so pieces cost up to
  1500 more. The new rows start above it and never show there.
* **Relics** (plan [relic-weapons](relic-weapons.feature.draft.opus.md)) have a fixed price; this rule does not touch them.
* **Saves**: the rolled amount is saved already, prices are not: nothing to add. Old items get the new prices.
* **Tests**: +10 hit points add exactly 1000, on a cheap and a dear item alike; every row's price by the table above; the school bonus at levels 0, 1, 7 and 10,
  and two items; regeneration ticks and stops when taken off, broken or unidentified; repair of an enchanted item as of the plain one. `item_test.cpp`,
  `tables_test.cpp`, `chests_test.cpp`, `loot_test.cpp`, `reputation_test.cpp` hold old numbers or the old column.
* **Docs**: design/items.md (Enchantments, Broken items, Unidentified items), magic.md's magic shop, the table's head comment, glossary.

## Balance

A shop pays 30 % of the value before haggling. A level 1 find with hit points (+6 on average) sells for about 180 gold more than the plain item;
until now the enchantment added a few gold. Enchanted finds become the main income: compare a full early dungeon's gold with lesson and gear prices, before and after.
If it is too much, lower the drop chance, not the user's prices.

## Open questions

* 3d6 beats the relics' baked-in 2d6 of fire or air. Raise the relics', or make the best tier 2d6.
* Resistances at 100 a point: right, or cheaper?

## Play-test

* `tests/play/enchantment-prices.txt`: rich, at the magic shop, with a ring of Health +10, a sword of each fire tier, a ring of regeneration and one of Fire Magic. The
  info box's Value: the plain item's plus 1000; 500, 1000, 2000; 3000; 4000.
* Put on the ring of Fire Magic with Fire 7: the Skills page shows 10. Take it off: 7.
* Hurt, wearing the regeneration ring: wait an hour, 6 health back.
* Break an enchanted item: its Repair need is the plain one's.
