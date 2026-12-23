# What the skills, spells and conditions do

The audit of 2026-12-24 (queue step 7), read from the tables and the code of commit fed48fc, not from the docs: what each
skill does at each rank, who may reach it, who teaches it, whether the world has a use for it. Compared with Might and Magic
6 and 7 (rules only). A plan that fills a gap updates its row.

Marks: **dead** does nothing; **unreachable** no teacher or no class; **unused** works, but nothing in the world needs it.
Towns: L Laumkiemis, K Kernavė, M Medvėgalis, R Ritterburg, B Belozersk.

## Ranks and classes

N, E, M, G: the highest rank for tier 1, tier 2, tier 3 Light, tier 3 Dark (`skills.tsv`). Grandmaster is a third tier
class's alone, and the third tier waits for plan [path-choice](plan/path-choice.feature.draft.opus.md): nobody reaches it
today. Master takes a second tier class. Master of a magic school is always refused (`rank_trainers.cpp:71`, the path).

| Skill | Fighter | Hunter | Missionary | Sorcerer | Herbalist |
|---|---|---|---|---|---|
| sword | EMGG | EEMM | | | |
| dagger | EEMM | EMMM | NEEE | EMMM | EEMM |
| axe | EMGG | EEMM | | | |
| spear | EMGG | EMMM | | | |
| mace | EMGG | | EMMM | | NEEE |
| staff | EEEE | NEEE | EEMM | EMGG | EMGG |
| bow | NEMM | EMGG | NNNN | NNEE | NNEE |
| crossbow | NEMM | EMGG | NEEE | NNNN | NNNN |
| light armour | EMMM | EMGG | EMMM | EEMM | EMMM |
| medium armour | EMGG | EMMM | EMGG | | |
| heavy armour | EMGG | | | | |
| shield | EMGG | NEEE | EMMM | | NEEE |
| fire | | | | EMGG | |
| air | | NEMM | | EMGG | |
| water | | | | EMGG | NEMM |
| earth | | NEMM | | EMGG | EMGG |
| spirit, mind | --E- | | EMGG | | |
| body | --E- | | EMGG | | EMGG |
| light | --E- | --E- | --G- | --G- | --M- |
| dark | | ---E | ---G | ---G | ---M |
| alchemy | | NNEE | NEMM | NEMM | EMGG |
| identify item | NEEE | EMMM | NEMM | EMGG | EMMM |
| identify monster | NEEE | EMGG | NEEE | EMMM | EMMG |
| repair | EMMM | NEMM | NEEE | NNEE | NEEE |
| merchant | NNEE | NEEE | EMGG | NEEE | NEMM |
| perception | NEMM | EMGG | NEMM | NEEE | NEMM |
| disarm traps | NNEE | EMGG | | | |
| bodybuilding | EMGG | NEMM | NEEE | | |
| meditation | | NNEE | EMGG | EMGG | EMMM |
| learning | NEEE | EEMM | EMMM | EMGG | NEEE |
| armsmaster | EMGG | NEMM | | | |

## What a skill does, and who teaches it

Learning costs `learn_price` (75 to 400 gold), the ranks 500 and 2000. "Ranks" says what expert and above add in code.

| Skill | Effect (level) | Ranks | Learn | Rank teachers | State |
|---|---|---|---|---|---|
| sword, axe | attack + level, `character_stats.cpp:144` | **dead** | Kęstas K | none | plans weapon-armour-ranks, skill-trainers |
| dagger | same | **dead** | Tautvydas L | none | same |
| mace | same | **dead** | Tautvydas L, Gailius M | none | same |
| spear | same | **dead** | Gailius M, Kuzma B | none | same |
| staff | same | **dead** | **nobody** | none | same; only from the start |
| bow | same, `:175` | **dead** | **nobody** | none | same; only from the start |
| crossbow | same, `:175` | **dead** | Reinhold R | none | same |
| light armour | armour class + level, `:119` | **dead** | **nobody** | none | same; only from the start |
| medium armour | same | **dead** (allows Leitis armour, master) | Kuzma B | none | same |
| heavy armour | same | **dead** (allows the knight's plate, expert) | Reinhold R | none | the plate R sells cannot be worn |
| shield | same | **dead** (allows the Leitis shield, master) | Reinhold R | none | same plans |
| fire, air | spells | each spell's cells | Ugnė, Audrius L; Gintarė, Vėjas K | expert: the same four | no expert spell |
| water, body | spells | same | Rusnė, Hedwig K | expert: the same two | no expert spell |
| earth | spells | same | Žygaudas K, Visvaldas M | none | expert **unreachable** |
| spirit, mind | spells | same | Morta, Lubomir K | none | expert **unreachable** |
| light, dark | no spell exists | **dead** | nobody | none | on hold: the path |
| alchemy | `alchemy.cpp:31` | power x 1, 2, 3, 5; the mixes; the kept bottle | Žieda L | expert Žieda, master Milda M | whole but grey (master) and grandmaster |
| identify item | `character.cpp:659` | power x 1, 2, 3, all | 12 people | none | level 5 at normal knows every item: **unused** above |
| identify monster | `monster_info.cpp:85` | the info's rows | Eitvilas L | none | ranks **unreachable** |
| repair | `character.cpp:701` | power x 1, 2, 3, all | Skaistė K | none | **unused**: only the ooze breaks gear, no map has one |
| merchant | `shops.cpp:195`, at most 30 % | percent x 1, 2, 3; the most | 5 churches and temples | none | works |
| perception | none | **dead** | Eitvilas L | none | plan traps-secret-doors |
| disarm traps | none | **dead** | 5 taverns | none | same; no trap, no chest |
| bodybuilding | `character.cpp:46` | x 1, 2, 3, 5 | Hartwig K | none | works |
| meditation | `character.cpp:50` | x 1, 2, 3, 5 | 15 people | none | works |
| learning | `character.cpp:54` | 9 + level x 1, 2, 3, 5 % | 5 churches and temples | none | works |
| armsmaster | `character.cpp:67` | speed, damage, doubled | Hartwig K | none | works |

MM7 beside it: every weapon and armour rank has an effect of its own (speed, damage, off hand, two arrows, stun, a cut in
physical damage). Not taken over: unarmed, dodging, stealing, blaster (no skill of this game, by design.md's list).

## Spells

All 20 are normal rank, taught by a rune stone and a book each, sold in the school's guilds; Ambrosius (R) has every book.
MM7 has 11 a school (4, 3, 3, 1 by rank); the spellbook has 11 places.

| School | Normal | Expert | Master, grandmaster |
|---|---|---|---|
| fire | Torchlight, Fire Resistance (**unused**), Fire Bolt | none | none |
| air | Far Sight, Feather Fall (**dead**: no fall hurts, `party_move.cpp:95`), Sparks | none | none |
| water | Water Resistance (**unused**), Water Jet, Life Water | none | none |
| earth | Stone Skin, Tremor | none | none |
| spirit | See Life, Bless, Turn Undead | none | none |
| mind | Steady Mind, Mind Blast (the undead are immune or nearly), Strong Mind | none | none |
| body | First Aid, Cure Weakness, Heal | none | none |

The master and grandmaster cells of these rows are filled but nobody can reach the rank; for earth, spirit and mind the
expert ones too. The rules lack: an area burst, a speed-up, a missile guard, regeneration (plan magic-expert-effects), any
state on a monster but fleeing and wasting (plan monster-conditions).

## Conditions

| Condition | Caused by | Cured by |
|---|---|---|
| weak | withered keeper 15 %, a hungry road (`travel.cpp:44`) | rest, Cure Weakness, herb woman, bathhouse, temple |
| afraid | bog ghost 25 % | rest, Steady Mind, temple |
| poisoned | two drinks (Essence of poison, Poison oil); its monsters stand on no shipped map | Antidote, herb woman, temple |
| diseased | bog walker 15 % | herb woman, temple |
| cursed | **nothing** (the mummy priest is on no map) | temple |
| insane, paralysed, stoned | **nothing** | temple |
| unconscious, dead | health | healing, rest; temple |

## Damage and resistances

* The party deals fire, air, water, earth, spirit (Turn Undead at master), mind; poison and body by oils and blades. Body has
  no attack spell. Light and dark: nothing deals them.
* The party **takes physical damage alone**: `bite` and `shoot` in `fight_state.cpp`. So fire, air, water and earth
  resistance, their spells, potions and ward do nothing; poison and body only lower the chance of a condition; the Light
  path's mind, spirit and dark only that of fear and curses. Plan monster-spells.
* Attributes: all six have a use. Enchantments: 6 rows for 19 effects; no row for intellect, personality, endurance,
  accuracy, speed, mana, five resistances, air and earth damage (plan repair-identify-in-use).

## Items without a use

* Knight's plate (sold), Leitis armour, shield and spear: their rank cannot be learned.
* Tempering oil: hardens against a break that no placed monster causes. The same for the smiths' mending.
* Potions of fire, air, water, earth resistance and of steam; Fire Resistance and Water Resistance scrolls and sticks.
* Feather Fall's stone, book, scroll and stick.

## The plans, in the order to build

| Plan | Fills |
|---|---|
| [weapon-armour-ranks](plan/weapon-armour-ranks.feature.draft.opus.md) | dead: 12 skills' ranks |
| [skill-trainers](plan/skill-trainers.feature.draft.opus.md) | unreachable: 25 skills above normal, 3 skills to learn |
| [fall-damage](plan/fall-damage.feature.draft.sonet.md) | dead: Feather Fall |
| [repair-identify-in-use](plan/repair-identify-in-use.feature.draft.sonet.md) | unused: Repair, Identify item, 13 effects |
| [magic-expert](plan/magic-expert.feature.draft.opus.md) | 11 expert spells |
| [magic-expert-effects](plan/magic-expert-effects.feature.draft.opus.md) | 8 expert spells, fire's among them |
| [monster-conditions](plan/monster-conditions.feature.draft.opus.md) | 4 expert spells, mace and staff at master |
| [water-walk](plan/water-walk.feature.draft.opus.md) | 1 expert spell |
| [monster-spells](plan/monster-spells.feature.draft.opus.md) | unused: resistances; poisoned, cursed, paralysed |
| [dungeon-chests](plan/dungeon-chests.feature.draft.opus.md) | nothing to find, nothing to trap |
| [traps-secret-doors](plan/traps-secret-doors.feature.draft.opus.md) | dead: perception, disarm traps |
| [alchemy-grey](plan/alchemy-grey.feature.draft.opus.md) | the rest of alchemy at master |
| [magic-master](plan/magic-master.feature.draft.opus.md), [magic-master-self](plan/magic-master-self.feature.draft.opus.md) | 18 master spells, from scrolls until the path |

On hold, tied to the path or the third tier: [magic-master-teachers](plan/magic-master-teachers.feature.draft.opus.md),
[magic-grandmaster](plan/magic-grandmaster.feature.draft.opus.md),
[magic-light-dark](plan/magic-light-dark.feature.draft.opus.md),
[alchemy-grandmaster](plan/alchemy-grandmaster.feature.draft.opus.md).
