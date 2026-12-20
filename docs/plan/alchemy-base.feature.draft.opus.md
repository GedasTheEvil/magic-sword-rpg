# Alchemy: the empty bottle, four base colours, potion power, explosions

Status: draft 2026-12-20, size M, needs nothing first.

## Idea

The Alchemy skill does nothing yet; foraged reagents only sell. The user, 2026-12-20: colours, but not MM7's. Four
base colours (after printer ink): **sky-blue** (cyan), **rose** (magenta), **yellow**, **dark grey**. A mixing table
of four columns: reagent 1, reagent 2, result, the alchemy rank it needs. Example: bilberries + an empty bottle → a
sky-blue potion (+5 mana, +1 per 2 potion power). The mixes of colours: plan
[alchemy-mixes](alchemy-mixes.feature.draft.opus.md).

## Plan

* **Empty bottle**: a new item (potions or misc table) and a new glass bottle model, MM7-like (Blender 5,
  docs/modeling.md), with its inventory picture. Sold only by shops (the herb woman first; the user: shop only).
  Drinking a potion: a drinker with Alchemy at expert or above keeps the empty bottle (in the grid, where the potion
  was; the user, 2026-12-20: an alchemist is careful with potions, the others are not); anyone else breaks it.
* **Mixing** (flask + drop): hold a reagent (or a potion) and click it onto an empty bottle (or a potion) in a
  character's grid: that character brews. Both inputs go, the result takes the target's cell.
* **The table** `content/tables/alchemy.tsv`: `input1 input2 result rank` (input order does not matter; an input
  is an item id or `empty_bottle`; rank normal ... grandmaster). This plan's rows, the normal rank (reagent + empty
  bottle); a default, the user may move reagents between colours:
  * sky-blue (mana): bilberry, linden_blossom;
  * rose (health): lingonberry, st_johns_wort;
  * yellow (cures Weak, a little health): chanterelle;
  * dark grey (cures poison: today's antidote): wormwood, fly_agaric.
* **The four base potions** (rows in potions.tsv, colour in the name: "Sky-blue potion" ...; textures per colour):
  sky-blue +5 mana, +1 per 2 power; rose +5 health, +1 per 2 power; yellow cures Weak and +2 health, +1 per 4 power;
  dark grey cures poison. Today's Healing potion and Antidote become rose and dark grey (rows renamed or replaced;
  their ids in shops, start items and saves keep loading: map old ids). The Potion of might stays as it is until
  plan alchemy-mixes.
* **Potion power** (the user): the brewer's Alchemy level times its rank's factor, normal 1, expert 2, master 3,
  grandmaster 5 (the same factor as plan [passive-skills](passive-skills.feature.draft.sonet.md); share the
  function). A potion carries its power (`Item`); a bought or found one has a fixed power (a potions.tsv column,
  default 0). The item info box shows "Power N".
* **Failure: MM's explosion**. A combination not in the table, or a brewer below the row's rank, or with no Alchemy:
  both inputs are lost and the brewer takes damage by the higher input's tier (base potion or reagent small, a mix
  more, master's big, a grandmaster's can kill; numbers in a table or constants, in design.md). The message line:
  "The mixture explodes! Darius takes 7 damage". A sound if one fits.
* **Save**: a potion's power is new saved data: a new tag, default 0 (or the row's fixed power) for old saves; the
  fixture in `tests/saves/`.
* design.md Alchemy: replace "The mixing rules: to decide" with the rules above; skills.tsv's alchemy text. Unit
  tests: each table row, input order, rank too low, unknown combo explodes, power per rank, the drink effects with
  power, the bottle kept by an expert drinker and lost by a normal one, an old save.

## Play-test

* `bin/game --play tests/play/alchemy-base.txt` (a herbalist with Alchemy 3 at normal and a second at expert, empty bottles and one of
  each reagent in the grid): drop each reagent on a bottle: the four colours, "Power 3" in their info; drink the
  sky-blue: +6 mana, the bottle gone (normal rank); the expert drinks one: the bottle stays; drop two reagents on each other: it explodes, both gone, the brewer hurt.
