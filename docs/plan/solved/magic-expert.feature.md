# Magic: the expert-rank spells, those on effects the game has

Status: solved 2026-12-26 (play-tested by the user). Was: implemented 2026-12-24, waiting for the user's play-test. Was: draft 2026-12-15, size M, prio high, needs [skill-trainers](skill-trainers.feature.md) first.

## Idea

The expert-rank spells of the elemental and self schools. Refined 2026-12-24 by the skill audit
([skills-audit.md](../../skills-audit.md)) after MM6/7 and split by the work in it: here the rows on effects the code has,
and the items, pictures and shops of the expert rank. The others:
[monster-conditions](monster-conditions.feature.md) (slow, stun, fear, calm),
[magic-expert-effects](magic-expert-effects.feature.md) (the ring of fire, haste, ...) and
[water-walk](water-walk.feature.md). May be implemented without the user (2026-12-23: "drafts AND the
implementation"); names and numbers open to change.

Decided by the user (2026-12-15): Air and Earth Resistance (numbers as Fire Resistance's), Cure Poison, for which rune
stones exist too; rune stones for fire, air, water and earth at expert; spirit, mind and body from expert on only from
the Christian books.

## Plan

### Rows of spells.tsv

Rank expert; the per-rank cells are expert, master, grandmaster (the normal one is `-`; `recovery` needs four numbers:
repeat the expert one).

| id | Name | School | Mana | Recovery | Target | Effect | Amount | Size | Length |
|---|---|---|---|---|---|---|---|---|---|
| air_resistance | Air Resistance | air | 2 | 2 | party | resist | 0:2 0:3 0:5 | - | 0:60 |
| earth_resistance | Earth Resistance | earth | 2 | 2 | party | resist | 0:2 0:3 0:5 | - | 0:60 |
| body_resistance | Body Resistance | body | 2 | 2 | party | resist | 0:2 0:3 0:5 | - | 0:60 |
| thunderbolt | Thunderbolt | air | 10 | 3 2.5 1.5 | monster | bolt | 0:1d8 | - | - |
| flying_stone | Flying Stone | earth | 9 | 3 2.5 1.5 | monster | bolt | 0:1d9 | - | - |
| ice_spear | Ice Spear | water | 8 | 3 2.5 1.5 | monster | bolt | 4:1d6 | - | - |
| blight | Blight | body | 7 | 3 2.5 1.5 | monster | bolt | 6:1d5 | - | - |
| cure_poison | Cure Poison | body | 6 | 2 | character | cure poisoned | - | 60 1440 - | - |
| lift_curse | Lift Curse | spirit | 6 | 2 | character | cure cursed | - | 60 1440 - | - |
| free_limbs | Free Limbs | mind | 8 | 2 | character | cure paralysed | - | 60 1440 - | - |
| battle_song | Battle Song | spirit | 8 | 2 | party | damage | 2:1 | - | 60:5 60:15 1440:60 |

* The effect `damage` exists (a potion's): Battle Song's is the first spell with it; the stronger of the two counts.
* An expert does not get back the choice between ranks: a spell is cast at the caster's own rank, as now.
* Body Resistance stands in MM7 at normal; here at expert beside the other two, since potions already give it early.

### Items

* Books for all eleven (`books.tsv`, letters and Latin), rune stones for air, earth and water rows and Cure Poison
  (`runes.tsv`, signs round the school's), a scroll each and a rune stick for those with a stone (`scrolls.tsv`, level 5,
  rank **expert**). Price: a book 40 x mana, at least 160; a stone 15 % less; a scroll or stick a third of the book.
* Pictures by `tools/textures/spells.py --only items` and `icons`: `book_<school>_expert`, `rune_<school>_expert`, an
  icon a spell. Look at each at the grid's size.

### Sold

| Who | What |
|---|---|
| Audrius (L), Vėjas (K) | Air Resistance, Thunderbolt: stones; Vėjas books too |
| Rusnė (K) | Ice Spear: stone, book |
| Visvaldas (M) | Earth Resistance, Flying Stone: stones |
| Hedwig (K) | Cure Poison: stone, book; Body Resistance, Blight: books |
| Ambrosius (R) | every expert book, 1 each: the only place for spirit and mind |
| Skaistė (K) | scrolls of Cure Poison, Lift Curse, Free Limbs, Thunderbolt, 2 each |

Kernavė's Earth, Spirit and Mind guilds stay at normal (the user, design.md, Magic guilds).

* The causes: poisoned and cursed come from drinks and later monsters, paralysed from plan
  [monster-spells](monster-spells.feature.md). Until it is in, Free Limbs has nothing to free: keep the row,
  sell its book and scroll only once monster-spells is implemented (whichever plan is later adds them).
* design.md Magic: an expert table; open question 1.

## Unit tests

`tests/unit/magic_test.cpp`: each row loads and does its number at expert, master, grandmaster; a normal caster cannot
learn one, an expert can; the resistance adds to the right one and the stronger of spell and potion counts; a poison too
old stays; every spell has a teacher item that is sold somewhere (Free Limbs aside until its cause exists).

## As built (the implementer's choices, open to change)

* The bolts, against the table above. The normal bolts are ready four times sooner at grandmaster and grow by a die + 1 a
  level from master, so with the draft's numbers they would have beaten the new ones there. Now each new bolt gets + 1 a
  level from master, and recovers 3, 2.5, 0.75 s (Thunderbolt 2.5, 2, 0.625: lightning is quick, else Flying Stone beats it
  in everything).
* An expert bolt does more a second than the normal one at every rank and less a point of mana (a unit test holds it).
* Rune sticks are sold too: air at Audrius, earth at Visvaldas, Ice Spear and Cure Poison at Skaistė.
* A scroll below its spell's rank is an error of the table. The info box says "Normal: -" for an expert spell.
* Pictures: an expert book has a gilt line and corners, an expert stone is darker with a ring of silver.
* Free Limbs: its row, book and scroll exist; no shop sells them until plan monster-spells is in.

## Play-test

* `bin/game --play tests/play/magic-expert.txt`: Eglė an expert of air, water and earth, Bruno of spirit and body, all with
  the books in their packs and the reading; east of the bog's edge, wolves 45 m ahead.
* I: drop the books and the stone on the figure; C: the pages show the new spells, a right-click their numbers.
* Throw Thunderbolt, Flying Stone and Ice Spear at the wolves; Battle Song: Darius hits harder.
* Rūta drinks an Essence of poison (a green P on her portrait), Bruno casts Cure Poison on her: it goes.
