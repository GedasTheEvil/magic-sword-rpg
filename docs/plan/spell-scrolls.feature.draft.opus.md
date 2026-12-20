# Spell scrolls: a spell cast once from an item, by anyone

Status: draft 2026-12-20, size M, needs nothing first.

## Idea

The user, 2026-12-20: spell scrolls, one spell per item, used once (MM's). The Sorcerer's dungeons (plan
[sorcerer-proofs](sorcerer-proofs.feature.draft.opus.md)) have puzzles that need a spell; a magic shop in each
dungeon's town sells the scrolls, so a party without the school still gets through.

## Plan

* Items: a `scrolls.tsv` in `content/tables/items/` (or rows in books.tsv): id, name, picture, value, the spell
  (`spells.tsv`), the level and rank it casts at (agent's default: level 5, normal, for the normal spells).
* Use: dropped on a character's portrait, or a right-click in the grid then "Read" (agent's choice, the inventory's
  way): that character casts the spell as if known at the scroll's level and rank, no mana, no skill needed; an aimed
  spell aims as a cast one does; the recovery as a cast. The scroll is gone.
* Who can read it: a scroll needs letters (knowledge, plan [letters-runes](letters-runes.feature.draft.opus.md)) once
  that plan is in; before, anyone. A Baltic form for the Baltic shops: a rune stick (a carved stick, read with rune
  lore, broken on use), the same row with its own picture (agent's default; the user may drop it).
* Shops: the Guild of Fire in Laumkiemis sells Fire Bolt scrolls (or rune sticks), for the fire proving grounds
  (plan [fire-proving-grounds](fire-proving-grounds.feature.draft.opus.md)); the Guild of Air its air ones. Every
  Sorcerer dungeon's town sells the scroll its puzzles need.
* Unit tests: cast at the scroll's level, no mana used, gone after, refused without letters (once letters exist).

## Open questions

* Rune sticks as the Baltic form, or scrolls everywhere?

## Play-test

* A play script with a Fighter holding a Fire Bolt scroll near rats: he reads it, the bolt flies, the scroll is gone.
