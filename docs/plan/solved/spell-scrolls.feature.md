# Spell scrolls: a spell cast once from an item, by anyone

Status: solved 2026-12-22 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-20, size M, needs nothing first.

## Idea

The user, 2026-12-20: spell scrolls, one spell per item, used once (MM's). The Sorcerer's dungeons (plan
[sorcerer-proofs](../sorcerer-proofs.feature.draft.opus.md)) have puzzles that need a spell; a magic shop in each
dungeon's town sells the scrolls, so a party without the school still gets through.

## Plan

* Items: a `scrolls.tsv` in `content/tables/items/` (or rows in books.tsv): id, name, picture, value, the spell
  (`spells.tsv`), the level and rank it casts at (agent's default: level 5, normal, for the normal spells).
* Use: dropped on a character's portrait, or a right-click in the grid then "Read" (agent's choice, the inventory's
  way): that character casts the spell as if known at the scroll's level and rank, no mana, no skill needed; an aimed
  spell aims as a cast one does; the recovery as a cast. The scroll is gone.
* Who can read it: a scroll needs letters (knowledge, plan [letters-runes](letters-runes.feature.md)) once
  that plan is in; before, anyone. The Baltic form (the user, 2026-12-20): a rune stick, sold by the Baltic shops,
  read with rune lore, broken on use. It works as a scroll, only its look differs: a scroll 2 x 1 cells in the grid
  (2 wide, 1 tall, rolled), a stick 1 x 2 (1 wide, 2 tall, carved signs, [Runes](../../game-lore.md#runes)). Rows
  `scroll_<spell>` and `rune_stick_<spell>`, the same columns.
* Shops: the Guild of Fire in Laumkiemis sells Fire Bolt scrolls (or rune sticks), for the fire proving grounds
  (plan [fire-proving-grounds](../fire-proving-grounds.feature.draft.opus.md)); the Guild of Air its air ones. Every
  Sorcerer dungeon's town sells the scroll its puzzles need.
* Unit tests: cast at the scroll's level, no mana used, gone after, refused without letters (once letters exist).

## As built

* `items/scrolls.tsv`: a scroll and a rune stick for each of the 20 normal spells, level 5, normal rank. Rules in
  `src/rules/scrolls.*`, the cast in `FightState::cast`. The choices: [design.md](../../design.md#magic), Spell scrolls.
* Cast by a drop on the reader's own paper doll, not on a portrait (that hands the item over, as before) and with no
  "Read" in a right-click.
* Laumkiemis' guilds sell the sticks to members only; Kernavė's guilds sell none yet.
* Left for their own plans: the shops of the other Sorcerer dungeons' towns.

## Play-test

* `bin/game --play tests/play/spell-scrolls.txt`: rats ahead. I on Darius (1), a Fighter: drop the Fire Bolt rune
  stick on the figure, click a rat: the bolt flies, the stick is gone. The scroll: Darius cannot read it.
* Bruno (3) reads the scrolls: Fire Bolt, and First Aid on a portrait. Escape while aiming keeps the scroll.
