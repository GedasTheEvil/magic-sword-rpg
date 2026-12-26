# Magic: the master-rank spells of fire, air, water and earth

Status: solved 2026-12-26 (play-tested by the user). Was: implemented 2026-12-26, waiting for the user's play-test. Was: draft 2026-12-15, size M, prio low, needs [magic-expert-effects](../magic-expert-effects.feature.md), [monster-conditions](../monster-conditions.feature.md) first.

## Idea

Spells come by rank, each its own plan (the user, 2026-12-15). Master is taught only on a path, never before the choice
(design.md, The path), so no character can learn one of these yet: until then they are cast from scrolls and rune sticks,
which anyone who reads them can (plan [spell-scrolls](spell-scrolls.feature.md)). The teachers and the books wait:
[magic-master-teachers](../magic-master-teachers.feature.draft.opus.md). Spirit, mind and body:
[magic-master-self](../magic-master-self.feature.md). Refined 2026-12-24 by the skill audit after MM6/7; may be
implemented without the user (2026-12-23: "drafts AND the implementation"), numbers open to change.

## Plan

Cells: master, grandmaster (`-` at normal and expert).

| id | Name | School | Mana | Recovery | Target | Effect | Amount | Size | Length |
|---|---|---|---|---|---|---|---|---|---|
| falling_fire | Falling Fire | fire | 20 | 3 2.5 | monster | rain | 8:1 | 12 16 (balls) | - |
| sea_of_flames | Sea of Flames | fire | 25 | 3 2 | none | sight | 12:1 | - | - |
| burning_cloak | Burning Cloak | fire | 15 | 3 | party | cloak | 4:1 | 3 (m) | 0:1 0:10 |
| crushing_air | Crushing Air | air | 20 | 3 2 | monster | strike | 12:1d10 | - | - |
| unseen | Unseen | air | 15 | 3 | party | unseen | - | - | 0:10 0:60 |
| ice_burst | Ice Burst | water | 22 | 3 2 | monster | burst | 12:1d4 | 5 6 (m) | - |
| way_home | Way Home | water | 20 | 3 | party | way_home | - | - | - |
| stone_rain | Stone Rain | earth | 25 | 3 2 | monster | burst | 20:1 20:2 | 5 6 (m) | - |
| soften_stone | Soften Stone | earth | 10 | 3 | character | cure stoned | - | 1440 - | - |

* **rain**: outdoors only ("Falling Fire needs the open sky"); the balls fall within 5 seconds round the target within 8 m;
  each hurts every monster within 2 m of where it falls. The party is not hurt.
* **sight**: every monster in sight within 30 m, indoors only.
* **cloak**: every 3 real seconds each monster within the size takes the damage; in turn mode in the party's attack phase.
* **strike**: a bolt that lands at once on a target in sight, nothing flies.
* **unseen**: no monster notices the party, until it strikes, shoots, casts at a monster or opens a chest. Refused while a
  hostile one chases ("They have seen you"). Villagers do not care.
* **way_home**: a list of the towns the party has been to (the travel dialog's look); arrives at the town's coach stop,
  no days pass, no food. Refused with a hostile monster near (the rest's rule) and from nowhere else. The coach keeps its
  use: this costs a 270 gold scroll.
* **ice_burst** slows for 5 seconds (monster-conditions).
* Soften Stone: nobody turns a character to stone yet; keep the row, sell its scroll only once something does.
* Left out, on purpose: flight (the maps have no lid and the checker walks), enchanting an item and moving things from
  afar (each a system of its own), water's weapon spells beyond these.
* **Items**: a scroll (Latin) and a rune stick for each, level 7, rank master, price 13 x mana; pictures: the school's
  scroll with the master's mark. Sold 1 each: scrolls of Way Home, Sea of Flames, Crushing Air at Skaistė (K); Stone Rain
  stick Visvaldas (M); the rest found (treasure levels by value). Books and stones: with the teachers' plan.
* Icons by `tools/textures/spells.py`; the spellbook's slots hold (at most 11 a school).
* design.md Magic: a master table.

## Unit tests

`tests/unit/magic_test.cpp`, `fight_state_test.cpp`: each effect's numbers and refusals; the scroll casts at master level 7;
Unseen ends at a blow; Way Home only to a visited town; no spell above 11 slots; saves with each buff on.

## As built (the implementer's choices, open to change)

* Burning Cloak lasts 3 minutes a level at master, not 1: 21 s of play from a scroll, eight burns of 11. It burns enemies
  alone: no guard, villager or beast that means no harm, no calmed one.
* Falling Fire: the balls lie denser towards the target, about 4 or 5 of the 12 strike it if it stands still, one that comes walks out of them. A roof takes a ball.
* Sea of Flames: ahead only, 60 degrees to each side of the look, as Turn Undead.
* Ice Burst's slow is a `condition` cell. Crushing Air reaches 30 m or as far as a bow, in line of sight; no trees stop it.
* Unseen: also one after the party (a map entered while it lasts) forgets it. A chest's lid ends it, a corpse's loot not.
* Way Home offers the regions the party has been to, not only those whose town it saw; the one it is in too.
* Prices: Crushing Air and Stone Rain 20 x mana (400, 500; sticks 340, 425), the others 13 x: at 13 a hoard of five Crushing
  Airs would have felled the old bear for about the quest's own reward.
* The Stone Rain stick stands at Skaistė's, not Visvaldas': a guild sells no spell above its rank, his is expert.
* Falling Fire's balls have a tail, or they were white dots before a day's sky.
* Soften Stone: neither sold nor found (`treasure` 0).
* The signs on the sticks are the implementer's.

| Cast | Damage | Every | A second | Mana | Gold a cast (value) |
|---|---|---|---|---|---|
| Thunderbolt, expert 10 | 45 | 2.5 s | 18 | 10 | - |
| Flying Stone, expert 10 | 50 | 3 s | 16.7 | 9 | - |
| Ice Spear, expert 10 | 39 | 3 s | 13 | 8 | - |
| Blight, expert 10 | 36 | 3 s | 12 | 7 | - |
| Bursting Flame, expert 10 | 35, all in 3 m | 3 s | 11.7 | 9 | - |
| Crushing Air, scroll at 7 | 50 | 3 s | 16.8 | - | 400 (stick 340) |
| Stone Rain, scroll at 7 | 27, all in 5 m | 3 s | 9 | - | 500 (stick 425) |
| Ice Burst, scroll at 7 | 29, all in 5 m, slowed | 3 s | 9.8 | - | 285 (stick 245), found only |
| Falling Fire, scroll at 7 | 67 on one that stands still, less on one that comes | 3 s | 22 | - | 260 (stick 220), found only |
| Sea of Flames, scroll at 7 | 19, all in sight | 3 s | 6.3 | - | 325 (stick 275) |
| Burning Cloak, scroll at 7 | 11 a burn, 88 in all, all in 3 m | 3 s | 3.7 | - | 195 (stick 165), found only |
| for comparison: Thunderbolt scroll at 5 | 22 | 2.5 s | 9 | - | 135 |

The pack leader has 64 health, the wolves 26, the old bear 260: one bought scroll fells no leader (50, at most 82), a Stone Rain
fells the plain wolves within 5 m of where it hits.

## Play-test

* `tests/play/magic-master.txt`: all nine scrolls and sticks in the packs, letters, Latin and rune lore known, wolves near.
* Falling Fire on the pack, Burning Cloak in their middle, Unseen past them, Way Home to Kernavė.
