# Alchemy: the element essences, their white and dark mixes, timed resistances

Status: solved 2026-12-22 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-20, size M, prio high, needs [alchemy-base](alchemy-base.feature.md) and [weapon-oils](weapon-oils.feature.md) first.

## Idea

The user, 2026-12-20: on top of plan alchemy-base. Its five basic colours (sky-blue the Essence of magic, rose the
Essence of health, yellow the Essence of poison, white, dark; a raw essence drunk restores only 3) come from a
reagent in a bottle, no skill; an essence mixed with **white** protects or cures, with **dark** harms or arms
(yellow + white: Antidote; yellow + dark: Poison oil, plan weapon-oils). The table `alchemy.tsv` (input1, input2,
result, rank) says every mix; a failed one explodes by the higher input's tier. This plan: more essences, the
expert rows; the master rows: [alchemy-master](../alchemy-master.feature.draft.opus.md). Split from the former alchemy-mixes, with [alchemy-grey](../alchemy-grey.feature.draft.opus.md)
and [alchemy-grandmaster](../alchemy-grandmaster.feature.draft.opus.md).

## Decided (the user, 2026-12-22)

* Five elements now: fire, air, water, earth, body. The sixth resistance (poison) later.
* Colours mix as printer ink: sky-blue + yellow = green, rose + sky-blue = violet, green + yellow = yellow-green, and
  so on. Only the grandmaster's potions are all black or a glowing black (the look still open, not important).
* Every reagent has a power of its own; the basic ones 1. It adds to the brewer's Alchemy power when brewed in a
  bottle; two potions mixed: the formula under Plan, Power. Stronger reagents come
  with later regions: flavour, not a big system.
* Dark is damage. An essence of health or magic with dark is a sort of poison, a negative regeneration: it adds nothing
  to the weapon's hit, the hit monster keeps losing health for a while.
* A timed potion lasts 30 game minutes per power (tuned later).

## Plan

* **The element essences are mixes of the three inks**, so no new reagents (the agent's mapping, open to change), each
  an `alchemy.tsv` row, its bottle in that colour:

  | Essence | Colour | Mix | Rank |
  |---|---|---|---|
  | fire | orange | rose + yellow | normal |
  | earth | green | sky-blue + yellow | normal |
  | body | violet | rose + sky-blue | normal |
  | water | turquoise | green + sky-blue | expert |
  | air | indigo | violet + sky-blue | expert |

  Yellow-green (green + yellow) is kept for the poison resistance, later: no row yet, it explodes.
* **With white**: a potion of that element's resistance, rank expert. **With dark**: that element's weapon oil, rank
  expert (plan weapon-oils' rule: extra damage a hit, a potions.tsv row each).
* **Rose + dark**: a wasting oil, rank expert. It coats a weapon; a hit adds no damage but starts a drain on the monster:
  health lost every few seconds for a while, by the oil's power. A new hit renews it, it does not stack. Needs a drain
  on a monster (amount, end), saved with it; it does not wait for plan monster-conditions. The Poison oil stays as
  play-tested (extra damage a hit).
* **Sky-blue + dark** (a mana drain): no row until monsters have mana (plan monster-spells).
* **Power**: a `power` column in reagents.tsv (all of today's: 1). Reagent + bottle: the brewer's Alchemy power + the
  reagent's. Potion + potion (the user, 2026-12-22): `MAX(Alchemy power, (potion1 power + potion2 power) / 2)`, rounded
  down (the agent's choice). A potion's one power, already saved, is all it carries: no new saved data for it.
* **Timed effects**: on `Buff` (character.h, game minutes); its icon on the portrait, saved. The same resistance from a
  spell and a potion: the stronger counts. The Potion of might gets its effect here too.
* **The path**: no gate here (the agent's proposal, the user did not object); it is plan alchemy-grandmaster's.
* design.md Alchemy: the rows, the power rules; unit tests per row, for both power rules, for the drain (ticks, renewal, end, a kill) and saves.

Built as: design.md, Alchemy, The elements (rows, numbers). `Buff` carries a potion's id in the place of the spell's; the
drain is a `MonsterCondition` (Wasting), its damage type poison, `potions.tsv`'s `coat_drain`. Saved: a potion's `buff`
line, the coat's drain field, a map's `wasting` lines (a living monster's wounds are not saved, only its drain).

## Play-test

* `bin/game --play tests/play/alchemy-elements.txt`: Rūta's screen (expert). Rose on yellow: an orange Essence of fire;
  it on white: a Potion of fire resistance, "Power: 10", "+10 for 5 h". Drink it and the Potion of might: two bottles
  on her portrait, Fire and Might green on the Stats page, gone after 5 real minutes (or a rest).
* Sky-blue on yellow: green; rose on sky-blue: violet. Lingonberries on the empty bottle: "Power: 11" (her 10 + 1).
* The other Essence of fire on dark: a Fire oil; rose on dark: a Wasting oil. Drag both onto Darius's portrait, press 1.
* The Wasting oil on his sword, Escape, 3 and Z (Bruno's See Life), 1 and Q: "Darius hits Mummy for 11; it wastes away",
  no stronger a hit; it flashes red and loses 2 health every 3 seconds (right-click it: "Wasting"), and can die of it.
* The Fire oil on the sword: each hit names its fire part.
