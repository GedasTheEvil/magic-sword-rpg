# Monster spells, against the party's resistances

Status: solved 2026-12-24. Was: implemented 2026-12-24, waiting for the user's play-test. Was: draft 2026-12-15, size M, prio high, needs nothing first.

## Idea

Every hit on the party is physical. So the six resistances, five resistance spells, six resistance potions, the wards'
enchantments and the Light path's flat resistances cut nothing but a chance to fall ill. Refined 2026-12-24 by the skill
audit ([skills-audit.md](../../skills-audit.md)). May be implemented without the user (2026-12-23: "drafts AND the
implementation"); numbers open to change.

Kept from the user: spells may break gear (2026-12-20), a chance per spell, plan
[repair-skill](repair-skill.feature.md)'s rule.

## Plan

* **The rule**: a resistance point is one percent off the damage, always, no roll, 100 and up none: what
  `damageCharacter` does already. MM rolls instead; ours stays without hidden luck. design.md's "provisional" goes.
* **monsters.tsv**: beside `shot` and `shot_range` four columns: `shot_type` (a damage type; empty physical, an arrow as
  now), `shot_name` ("Cold breath"), `shot_inflicts` (`CONDITION PERCENT%`), `shot_break` (percent). A typed shot is a
  spell: it always hits, armour class does not count, the resistance does. `Missile::type` and `landOnCharacter` exist;
  the landing uses the shot's own condition and break, not the bite's.
* It flies as a glowing ball of the type's colour with its light (the party's bolts' drawing), `spellColour` and a
  colour for poison. Walls stop it. Message: "Bog ghost's Cold breath hits Eglė for 7".
* **Who casts** (hp, xp and the rest unchanged):

| Monster | shot_name | shot_type | shot | shot_range | shot_inflicts | shot_break |
|---|---|---|---|---|---|---|
| drowned_walker | Lump of peat | earth | 2d4 | 9 | | |
| drowned_ghost | Cold breath | water | 3d4 | 12 | paralysed 10% | |
| withered_keeper | Handful of embers | fire | 3d4 | 12 | cursed 15% | |
| bat_vampire | Shriek | air | 2d6 | 10 | | |
| ooze | Spittle | body | 1d8 | 6 | | 10 |
| plant (thorn bush) | Volley of thorns | poison | 1d8 | 8 | poisoned 25% | |

* The ooze and the thorn bush see 6 and 3 m and are territorial: they would never come to cast. Both become hostile, sight 9.
* A shot needs a clip only when the model has `att_ranged`; the others play their bite's clip. Look at each in a shot.
  A rising monster casts once it stands. A thorn bush is rooted (speed 0): it only casts.
* **Placed**: vampire bats, oozes and thorn bushes stand on no shipped map. Medvėgalis' bog south-west: 3 thorn bushes, 2
  oozes and 2 vampire bats, at least 30 m from the track, the bathhouse, walkers and forage. Pagirys' forest by the bog: 2
  thorn bushes, away from the road. Not in the bat cave or the bog cave (their kill quests stay as they are).
* **Paralysis wears off**: `conditions.tsv` gets a column `wears` (game minutes; paralysed 120, the others empty), counted
  with the drains; a rest cures it too. So one ghost cannot end a party without a temple.
* The info screen's "Spell" row shows name, type and dice from expert (Identify monster), today always "None".
* Mind, spirit, light and dark damage come with the devils (game-lore.md); no monster of today fits.
* design.md Combat (Monsters that shoot), Party (Conditions, Resistances), Monsters.

## As built (the implementer's choices, open to change)

* The ball follows the party when it walks on; a wall, a tree, a closed door stops it ("Something stops Bog ghost's Cold
  breath"). Its line tells the resistance: "(13 % resisted)".
* A grandmaster's shield (plan weapon-armour-ranks) halves arrows, not spells: only the resistance counts.
* "Volley of thorns", not "Thorns": the line needs a singular. The bush bites in reach as before; from afar it only casts.
* The spell gives its condition and breaks gear also when the resistance takes all its damage: those have their own chances.
* `wears` needs nothing new in a save: when a condition set in was saved from the first format on, so an old save's
  paralysis ends too. The game's hint is the portrait alone, no line.
* The info box has two rows, "Spell" (the name) and "Spell damage" ("3d4 water"): one is too wide.
* The thorn bush was a blue lotus in a painted Egyptian jar, seen from behind: now a red bloom among brambles on a peat
  hummock (`plant.py`), facing 180.
* Free Limbs' book is sold at Ambrosius', its scroll at Skaistė's (plan magic-expert waited for this).

Balance, a passive party of the play-test (level 9: Darius 118 health, Rūta 43, Bruno 45, Eglė 32). Attacks a character
survives on average, bites with their misses / spells: ghost Darius 21 / 16, Rūta 6 / 6, Eglė 4 / 5; keeper 31 / 16, 8 / 6,
5 / 5; walker 32 / 24, 8 / 9, 5 / 7; bat 33 / 17, 9 / 7, 5 / 5. The plate wearer loses most: armour does not help. The
party's loss in the root chamber, before / after: 15 / 20 in 5 s, 56 / 54 in 10, 164 / 166 in 30 (a cast takes a bite's
time); in the fire nook 0 / 8, 11 / 19, 49 / 50. No spell's best roll fells a healthy character of level 9 (unit test).

## Unit tests

`tests/unit/fight_state_test.cpp`: a typed shot always lands and is cut by the resistance (0, 50, 100); an arrow still
rolls and stays physical; the condition's chance less its resistance; the break; a wall stops it; paralysed ends after
120 minutes and a rest. `monster_info_test`: the row by rank. `tables_test`: each of the six elements' types has a monster on
a shipped map. Maps: `bin/mapcheck` without a word.

## Play-test

* `tests/play/monster-spells.txt`: the bog cave's root chamber, level 9 party, Eglė with Water Resistance.
* The ghost breathes on somebody from afar; with the spell on it hurts less. `monster-spells.fire.txt`: the keeper in
  the fire proving grounds' nook throws embers, a Potion of fire resistance helps.
* The right button on a ghost shows its spell at expert (select Rūta).
* `monster-spells.bog.txt`: Medvėgalis' bog: the thorn bush ahead flings thorns; the ooze and the bats are further south.
