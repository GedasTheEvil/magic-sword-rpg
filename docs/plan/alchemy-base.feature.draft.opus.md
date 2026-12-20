# Alchemy: the empty bottle, five basic colours, potion power, explosions

Status: draft 2026-12-20, size M, needs nothing first.

## Idea

The Alchemy skill does nothing yet; foraged reagents only sell. The user, 2026-12-20: colours, but not MM7's. Five
basic colours, each from a reagent in an empty bottle, by anyone, no skill; none is a mix:

* **sky-blue**, the **Essence of magic**, **rose**, the **Essence of health**, **yellow**, the **Essence of poison**
  (an element, no use as it is; more
  elements, fire, cold, ..., come later as new reagents and essences);
* **white** and **dark**, the polarity: an essence mixed with white turns to what protects or cures, with dark to
  what harms or arms. Yellow + white: a cure for poison; yellow + dark: a poison to put on weapons
  (plan [weapon-oils](weapon-oils.feature.draft.opus.md)). Light and dark match the paths (design.md Party).

A table of four columns says every mix: input 1, input 2, result, the alchemy rank it needs. Mixing a reagent with
an empty bottle needs no skill; mixing two potions needs Alchemy, so a normal alchemist already brews potions with
effects. Higher ranks and more mixes: plans [alchemy-elements](alchemy-elements.feature.draft.opus.md),
[alchemy-grey](alchemy-grey.feature.draft.opus.md), [alchemy-grandmaster](alchemy-grandmaster.feature.draft.opus.md).

## Plan

* **Empty bottle**: a new item (potions or misc table) and a new glass bottle model, MM7-like (Blender 5,
  docs/modeling.md), with its inventory picture. Sold only by shops (the herb woman first; the user: shop only).
  Drinking a potion: a drinker with Alchemy at expert or above keeps the empty bottle (in the grid, where the potion
  was; the user, 2026-12-20: an alchemist is careful with potions, the others are not); anyone else breaks it.
* **Mixing** (flask + drop): hold a reagent (or a potion) and click it onto an empty bottle (or a potion) in a
  character's grid: that character brews. Both inputs go, the result takes the target's cell.
* **The table** `content/tables/alchemy.tsv`: `input1 input2 result rank` (input order does not matter; an input
  is an item id or `empty_bottle`; rank `none` for reagent + bottle, else normal ... grandmaster). This plan's rows;
  the reagents per colour are a default, the user may move them:
  * reagent + empty bottle (rank none): sky-blue from bilberry, linden_blossom; rose from lingonberry,
    st_johns_wort, chanterelle; yellow from fly_agaric, wormwood; white and dark from their reagents (below);
  * yellow + white (normal): Antidote (cures poison; today's row);
  * rose + white, sky-blue + white (normal): the Healing and Mana potions (below);
  * yellow + dark (normal): Poison oil, its row added by plan weapon-oils (until then, not in the table).
* **The essences** (rows in potions.tsv; a texture per colour), drinkable: the Essence of magic restores 3 mana,
  the Essence of health 3 health, whatever the power (the user, 2026-12-20: a raw essence is weak, the mixes are
  the real potions); the Essence of poison poisons the drinker (Poisoned).
* **Healing and mana potions** (the default, the user may change it): Essence of health + white: the Healing
  potion (today's row; +5 health, +1 per 2 power); Essence of magic + white: a Mana potion (+5 mana, +1 per 2
  power); both rank normal. Today's Healing potion keeps its id (shops, start items, saves). The Potion of might stays as it is until plan alchemy-elements.
* **White and dark potions**: basic colours as the others, each from a reagent in a bottle. Which reagents (open,
  the default): two new reagents with a forage spot each in Pagirys, a pale one for white (e.g. birch sap, or
  snowdrop) and a dark one for dark (e.g. black henbane, or nightshade); new reagents.tsv rows, plants, models.
  Drunk alone: nothing but a message ("It tastes of nothing" / "It burns your throat";
  the implementer's words).
* **Potion power** (the user): the brewer's Alchemy level times its rank's factor, normal 1, expert 2, master 3,
  grandmaster 5 (the same factor as plan [passive-skills](passive-skills.feature.draft.sonet.md); share the
  function); 0 with no Alchemy. A potion carries its power (`Item`); a bought or found one has a fixed power (a
  potions.tsv column, default 0). The item info box shows "Power N".
* **Failure: MM's explosion**. Two inputs whose pair is not in the table, a brewer below the row's rank, or two
  potions mixed with no Alchemy: both inputs are lost and the brewer takes damage by the higher input's tier (a
  reagent or a colour small, a normal mix more, master's big, a grandmaster's can kill; numbers in a table or
  constants, in design.md). White + dark below master explodes (at master it makes grey: plan alchemy-grey; its row comes there). The message line: "The mixture explodes! Darius takes 7
  damage". A sound if one fits.
* **Save**: a potion's power is new saved data: a new tag, default 0 (or the row's fixed power) for old saves; the
  fixture in `tests/saves/`.
* design.md Alchemy: the rules above; skills.tsv's alchemy text. Unit tests: each table row, input order, reagent +
  bottle with no skill, two potions with no skill explode, rank too low, white + dark below master, power per rank, the drink
  effects with power (and the essences' flat 3), yellow poisons, the bottle kept by an expert drinker and lost by a normal one, an old save.

## Open questions

* The white and dark potions' reagents (which plants, where they grow).

## Play-test

* `bin/game --play tests/play/alchemy-base.txt` (a fighter with no Alchemy, a herbalist with Alchemy 3 at normal,
  a second at expert; empty bottles, one of each reagent, a white and a dark reagent in the grids): the fighter drops
  bilberries on a bottle: an Essence of magic, power 0; the herbalist makes the Essence of health ("Power 3") and yellow; yellow on
  white: an Antidote; drink the Essence of magic: +3 mana (power 3 or not), the bottle gone; the herbalist mixes
  the Essence of health with white: a Healing potion, +6 health; the expert drinks one: the bottle stays; the
  fighter drops yellow on white: it explodes.
