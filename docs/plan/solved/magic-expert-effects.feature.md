# Magic: the expert spells that bring a new effect

Status: solved 2026-12-26 (play-tested by the user). Was: implemented 2026-12-24, waiting for the user's play-test. Was: draft 2026-12-24, size M, needs [magic-expert](../magic-expert.feature.md) first.

## Idea

The rest of the expert rank ([magic-expert](../magic-expert.feature.md)), each with a new `SpellEffect`
(`src/world/tables.h`). Fire has no expert spell without this plan. May be implemented without the user (2026-12-23:
"drafts AND the implementation"); names and numbers open to change.

Decided by the user (2026-12-22): a ring of fire round the party, as MM6's, the name our own: every monster within the
radius takes fire damage, flyers too, through all walls; the party is not hurt.

## Plan

Cells: expert, master, grandmaster.

| id | Name | School | Mana | Recovery | Target | Effect | Amount | Size | Length |
|---|---|---|---|---|---|---|---|---|---|
| circle_of_flames | Circle of Flames | fire | 8 | 3 | none | ring | 4:1d4 4:1d5 4:1d6 | 6 8 10 (m) | - |
| bursting_flame | Bursting Flame | fire | 9 | 3 2.5 1.5 | monster | burst | 0:1d6 | 3 3 4 (m) | - |
| burning_blade | Burning Blade | fire | 4 | 2 | character | coat | 3:0 5:0 8:0 | - | 0:60 |
| quickening | Quickening | fire | 6 | 2 | party | haste | 10:0 10:0 15:0 | - | 60:1 60:3 60:4 |
| wind_wall | Wind Wall | air | 6 | 2 | party | missile_guard | 50:0 | - | 60:5 60:15 1440:60 |
| icy_breath | Icy Breath | water | 7 | 3 | none | cone | 2:1d3 | 8 10 12 (m) | - |
| held_soul | Held Soul | spirit | 8 | 2 | character, party from master | hold_soul | - | - | 60:5 60:5 60:15 |
| slow_mending | Slow Mending | body | 5 | 2 | character, party from grandmaster | regen | 2:0 3:0 4:0 | - | 0:60 |

* **ring**: `castTremor`'s loop without its flyer exception; share the code.
* **burst**: a bolt; where it hits a monster or a wall, every monster within the size takes the damage, rolled once
  each, if a line from the burst to it is clear. The party is not hurt (MM's is; the smaller choice, as the ring).
* **coat**: the target's worn weapons (main, off hand, ranged) get a fire coat (`Item::coat`, plan weapon-oils), its
  damage the amount. A new coat replaces an oil, as an oil does. No weapon worn: refused, no mana spent.
* **haste**: the amount in speed points off every recovery, spells too (the floor of 30 % holds). When it ends by time
  each one becomes weak, MM's price; a rest or Cure Weakness helps. The info text says it.
* **missile_guard**: percent off what a monster's missile does (arrows; a spell too once monsters cast), before the
  resistance; with a grandmaster's shield (plan weapon-armour-ranks) the larger counts, not both.
* **cone**: every monster in sight within the size and 30 degrees of the look; blocked by walls.
* **hold_soul**: `updateHealthConditions` does not set dead: health stops at minus endurance + 1.
* **regen**: the amount of health every 10 game minutes while not dead or stoned, never past the maximum; an unconscious
  one can wake. Counted in `world_update` as `drainConditions` counts, over a rest and a journey too. Plan
  [alchemy-grey](alchemy-grey.feature.md) uses it; `SpellEffect::Regen`, the buff's amount the health.
* Buffs are saved as they are (`Buff`): check an old build's save still loads (unknown spell ids skipped).
* Items, prices, pictures as plan magic-expert says. Sold: fire at Ugnė (L, stones) and Gintarė (K, stones and books);
  Wind Wall Audrius, Vėjas; Icy Breath Rusnė; Slow Mending Hedwig (book); all books Ambrosius (R); scrolls of Bursting
  Flame and Circle of Flames 2 each at Skaistė.
* Left out of MM's expert list, on purpose: the great leap (a dungeon's way must stay the checker's) and recharging a
  wand (no wands).

## Unit tests

`tests/unit/magic_test.cpp`, `fight_state_test.cpp`: ring hits a bat behind a wall and not the party; burst spares one
behind a pillar; coat on two weapons, ended by the clock; haste's recovery and its weakness; the guard halves an arrow;
cone's edges; Held Soul keeps a character unconscious under a blow that kills; regen's ticks over 8 hours, a save between.

## As built (the implementer's choices, open to change)

* Bursting Flame: + 1 a level from master, ready after 3, 2.5, 0.75 s (as the bolts of plan magic-expert). Icy Breath's die
  grows with the rank as the ring's: 1d3, 1d4, 1d5 a level.
* A burst whose target dies in flight fades, as a bolt does.
* The ring, the breath and the burst are seen: glows flying out for half a second (`FightState::Flare`).
* The weakness after Quickening counts from its end; one that ended eight hours ago or more (on a journey) is slept off.
* Held Soul on the dead and Burning Blade on someone without a whole weapon are refused before the mana is spent.
* The scrivener's 38 books do not fit on one shelf: a shop's wares now go on to a next shelf (Buy again, or the wheel).
* Rune sticks: Burning Blade and Bursting Flame at Ugnė, Wind Wall at Audrius, the others at Skaistė.

## Play-test

* `bin/game --play tests/play/magic-expert-effects.txt`: Eglė an expert of fire, air and water at level 6, Bruno of spirit and
  body, by the wolves in Pagirys' south-east, the spells known.
* Walk on until the pack comes: Z throws Bursting Flame among them; Circle of Flames with them round the party; Icy Breath ahead.
* Burning Blade on Darius: his hits name a fire part. Quickening: everyone is ready sooner; wait 1 hour and 6 minutes (R):
  all four are weak.
* Held Soul on Darius: he falls unconscious, not dead. Slow Mending, then wait an hour: 12 health back.
